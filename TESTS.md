# Validação · Validation

**0.09-nhs2** — Foram adicionados dois cenários de prévia, CR/LF, resposta parcial, bytes binários, sufixo inválido, resposta fragmentada e limite de captura. A tabela abaixo resume os cinco casos originais. A tentativa física com 0.09-nhs1 ficou sem confirmação.

**0.09-nhs2** — Additional cases cover two preview configurations, CR/LF, partial data, binary bytes, invalid suffix, fragmented replies and capture limit. The table below covers the five original cases. The earlier physical 0.09-nhs1 attempt was unconfirmed.

**PT** — Em Linux amd64 com Docker, rode `sh test.sh`. O teste usa um terminal virtual recém-criado e um socket Unix privado. O contêiner roda sem rede, com sistema de arquivos somente leitura e sem passar dispositivos USB. O driver ARM64 real roda no QEMU. Não execute o simulador contra dispositivos físicos.

**EN** — Run `sh test.sh` on Linux amd64 with Docker. The test uses a freshly allocated pseudoterminal and private Unix socket. The container runs without networking, with a read-only root filesystem and no USB passthrough. QEMU runs the actual ARM64 driver. Never point the simulator at physical equipment.

| Cenário / Scenario | Resultado / Result | Escritas RWD simuladas / Simulated RWD writes |
|---|---|---|
| Desabilitado / Disabled | PASS | 0 |
| Aceitação / Acknowledgement | PASS | 1 |
| Recusa / Rejection | PASS | 1 |
| Sem resposta / Timeout | PASS | 1 |
| Sem terminador CR / No CR terminator | PASS | 1 |

**PT** — As verificações adicionais incluem confirmação ausente ou incorreta, AP2 sem ID 80, SDA indevido, bateria abaixo de 100%, alarme, alimentação por bateria e tentativas repetidas. Veja [bench.py](bench.py). Na instalação local do HA foram confirmados sensores em atualização, reconexão de clientes Linux e Windows e ausência do comando privado no perfil padrão. Não houve ensaio físico de RWD com a versão 0.09-nhs2. Ainda não se sabe se a saída retornará após 15 segundos com a rede presente.

**EN** — Additional checks cover missing or incorrect confirmation, AP2 without ID 80, unexpected SDA, battery below 100%, alarms, battery operation and repeated attempts. See [bench.py](bench.py). A local HA installation confirmed sensor updates, Linux and Windows client reconnection and absence of the private command in the default profile. No physical RWD test was performed with 0.09-nhs2. Whether output resumes after 15 seconds while utility power remains available is unknown.
