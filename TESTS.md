# Validação · Validation

**PT** — Em Linux amd64 com Docker, rode `sh test.sh`. O teste usa um terminal virtual recém-criado e um socket Unix privado. O contêiner roda sem rede, com sistema de arquivos somente leitura e sem passar dispositivos USB. O driver ARM64 real roda no QEMU. Não execute o simulador contra dispositivos físicos.

**EN** — Run `sh test.sh` on Linux amd64 with Docker. The test uses a freshly allocated pseudoterminal and private Unix socket. The container runs without networking, with a read-only root filesystem and no USB passthrough. QEMU runs the actual ARM64 driver. Never point the simulator at physical equipment.

| Cenário / Scenario | Resultado / Result | Escritas RWD simuladas / Simulated RWD writes |
|---|---|---|
| Desabilitado / Disabled | PASS | 0 |
| Aceitação / Acknowledgement | PASS | 1 |
| Recusa / Rejection | PASS | 1 |
| Sem resposta / Timeout | PASS | 1 |
| Sem terminador CR / No CR terminator | PASS | 1 |

**PT** — As verificações adicionais incluem confirmação ausente ou incorreta, AP2 sem ID 80, SDA indevido, bateria abaixo de 100%, alarme, alimentação por bateria e tentativas repetidas. Veja [bench.py](bench.py). Na instalação local do HA foram confirmados sensores em atualização, reconexão de clientes Linux e Windows e ausência do comando privado no perfil padrão. Nenhum ensaio físico de RWD foi realizado. Ainda não se sabe se a saída retornará após 15 segundos com a rede presente.

**EN** — Additional checks cover missing or incorrect confirmation, AP2 without ID 80, unexpected SDA, battery below 100%, alarms, battery operation and repeated attempts. See [bench.py](bench.py). A local HA installation confirmed sensor updates, Linux and Windows client reconnection and absence of the private command in the default profile. No physical RWD test was performed. Whether output resumes after 15 seconds while utility power remains available is unknown.
