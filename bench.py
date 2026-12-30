"""ARM64 integration bench. Only a newly allocated PTY and a private Unix socket."""
import os, pty, socket, subprocess, tempfile, time, threading
from pathlib import Path

if (not __debug__ or Path('/dev/serial').exists() or
        any(Path('/dev').glob('ttyACM*')) or any(Path('/dev').glob('ttyUSB*')) or
        set(os.listdir('/sys/class/net')) != {'lo'}):
    raise SystemExit('Use the isolated test container with assertions enabled.')
fixture = dict(MAN='NHS Sistemas de Energia', MOD='PREMIUM 1500 VA',
    VER='PDVPR(PWM_KV30_0) V.27', SDA='1', UID='BENCH', STR='0,0', UBR='2400',
    AP1='3,6,7,8,9,10,14,16,18,19,20,21,22,23,24,28,29,33,36,37,38,39,43',
    AP2='47,51,54,55,56,57,58,59,61,62,63,64,65,68,69,72,73,76,77,80,81,82,84,87,88,89',
    NOM='220,600,220,600,01500,00900,0,2,176,264,01012020,00001',
    ST4='0,0,0,0', ST5=','.join(['0']*15), ST1='0,0,0,00000,999,100,0136,0004,,',
    ST2='000,1,600,2102,,,,,,,,,,', ST3='0,600,1,2139,0012,00179,020,,,,,,,,')

def run(root, enabled, ack):
    master, slave = pty.openpty()
    values = fixture.copy()
    writes, errors = [], []
    def emulate():
        buf = b''
        while True:
            try:
                chunk = os.read(master, 128)
            except OSError:
                return
            if not chunk: return
            buf += chunk
            while len(buf) >= 5:
                n = 5 + int(buf[2:5])
                if len(buf) < n: break
                frame, buf = buf[:n], buf[n:]
                if frame.startswith(b'^P'):
                    key = frame[5:].decode()
                    if key not in values: errors.append(key)
                    payload = values.get(key, '0')
                    response = ('^D%03d%s' % (len(payload), payload)).encode()
                    if ack != b'no-cr': response += b'\r'
                else:
                    writes.append(frame)
                    response = b'^1' if ack == b'no-cr' else ack
                os.write(master, response)
    name = os.ttyname(slave)
    assert name.startswith('/dev/pts/')
    (root/'ups.conf').write_text('[SIM]\ndriver = gamatronic\nport = '+name+'\n'+
                                  ('nhs_rwd_enable\n' if enabled else ''))
    env = dict(os.environ, NUT_CONFPATH=str(root), NUT_STATEPATH=str(root), NUT_ALTPIDPATH=str(root))
    p = subprocess.Popen(['qemu-aarch64','-L','/usr/aarch64-linux-gnu','./gamatronic',
        '-F','-u','root','-a','SIM'], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    worker = threading.Thread(target=emulate, daemon=True)
    worker.start()
    try:
        path = root/'gamatronic-SIM'
        for _ in range(100):
            if path.exists() or p.poll() is not None: break
            time.sleep(.5 if ack == b'no-cr' else .05)
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(35)
            s.connect(str(path))
            f = s.makefile('rb')
            s.sendall(b'DUMPALL\n')
            lines = []
            while True:
                line = f.readline()
                assert line
                if line.startswith(b'DUMPDONE'): break
                lines.append(line)
            assert any(b'ups.status "OL"' in x for x in lines), lines
            assert any(b'ADDCMD nhs.rwd' in x for x in lines) == enabled
            assert not writes
            def request(param='confirm-15'):
                s.sendall(('INSTCMD nhs.rwd '+param+' TRACKING bench\n').encode())
                while True:
                    result = f.readline()
                    assert result
                    if result.startswith(b'TRACKING bench '): return int(result.split()[2])
            if not enabled:
                assert request() == 2 and not writes
            else:
                assert request('') == 2 and request('confirm-0') == 2
                for key, bad in ([] if ack == b'no-cr' else [('AP2',fixture['AP2'].replace(',80,',',')),('SDA','2'),
                                 ('ST5', '1,0,0,0,0,0,0,0,0,0,0,0,0,0,0'),
                                 ('ST1','0,0,0,100,100,45,0136'),('ST3','1,600,1')]):
                    values[key] = bad
                    assert request() != 0 and not writes, key
                    values[key] = fixture[key]
                assert request() == (0 if ack in (b'^1',b'no-cr') else 3)
                assert request() == 2
                assert writes == [b'^S005RWD15'], writes
            assert not errors, errors
            print('PASS', 'disabled' if not enabled else repr(ack), len(writes), 'simulated frames')
    except BaseException:
        p.kill()
        print(p.communicate()[0].decode()[-900:])
        raise
    finally:
        if p.poll() is None: p.terminate()
        p.wait(timeout=6)
        os.close(slave)
        worker.join(timeout=1)
        os.close(master)

for enabled, ack in [(False,b'^1'),(True,b'^1'),(True,b'^0'),(True,b''),(True,b'no-cr')]:
    with tempfile.TemporaryDirectory() as folder:
        run(Path(folder), enabled, ack)
