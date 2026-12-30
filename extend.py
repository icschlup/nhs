"""Apply only to the verified NUT 2.8.5 release source, never to a live driver."""
from pathlib import Path
import hashlib
import sys

path = Path(sys.argv[1]) / "drivers/gamatronic.c"
if hashlib.sha256(path.read_bytes()).hexdigest() != "5070464e6b1bbd060af58b8c316de1ca1b80c0ad777089939731886babb47223":
    raise SystemExit("Unexpected or already modified source")
src = "/* Modified by Iago Schlup, 2026-12-30: opt-in NHS RWD extension. */\n" + path.read_text()

def insert(marker, addition):
    global src
    if src.count(marker) != 1:
        raise ValueError(marker)
    src = src.replace(marker, addition + "\n" + marker)

insert("static void addquery(", Path(__file__).with_name("rwd.inc").read_text())
insert('\tdstate_addcmd("shutdown.return");', '''
    nhs_preview();
    if (nhs_enabled() && nhs_identity()) {
        dstate_addcmd("nhs.rwd");
    }''')
insert('\tif (!strcasecmp(cmdname, "shutdown.return")) {', '''
    if (!strcasecmp(cmdname, "nhs.rwd")) {
        return nhs_cycle(extra);
    }
''')
insert("\t/* allow '-x xyzzy' */", '''
    addvar(VAR_FLAG, "nhs_rwd_enable", "Opt in to NHS output cycle for bench testing");
    addvar(VAR_FLAG, "nhs_rwd_diagnostic", "Log RWD preview and block RWD writes");''')
path.write_text(src.replace('"0.09"', '"0.09-nhs2"'))
