# 0.09-nhs2 • Diagnóstico / Diagnostics

## Português

A prévia é feita na inicialização quando a lista de parâmetros do dispositivo contém `nhs_rwd_diagnostic`. O driver oculta e bloqueia o comando privado. Essa proteção se aplica ao RWD. Preserve as permissões restritas do NUT para os demais comandos. Para uma instalação nova, um trecho válido das opções do dispositivo é:

```yaml
config:
  - nhs_rwd_diagnostic
```

Em uma instalação existente acrescente o item à lista. Não remova limites de bateria. Procure por `NHS2 mode=diagnostic identity=match` e `PREVIEW_NO_WRITE`. A prévia não testa a resposta do equipamento. Para manter RWD desabilitado ao retirar a prévia, remova também a opção `nhs_rwd_enable`.

Em um ensaio físico futuro autorizado, TX indica quantos bytes o sistema operacional aceitou. RX preserva até 64 bytes. A captura aguarda até dois segundos desde a tentativa e encerra após 150 ms de silêncio entre blocos. O ponto substitui bytes não imprimíveis no ASCII. O hexadecimal preserva os valores originais. Não há nova tentativa automática. Se a energia cair, os últimos registros podem não ser gravados. Para comprovar o retorno é necessária medição independente.

## English

Startup preview is enabled by adding `nhs_rwd_diagnostic` to the device configuration list as shown above. The driver hides and blocks the private RWD command. Keep NUT permissions restricted for other commands. Append the flag to existing options without removing battery limits. Look for `NHS2 mode=diagnostic identity=match` and `PREVIEW_NO_WRITE`. Preview cannot test a UPS response. Remove `nhs_rwd_enable` as well when leaving preview to keep RWD disabled.

For a future authorized physical test, TX reports bytes accepted by the OS. RX captures up to 64 bytes. The capture waits up to two seconds from the attempt and stops after 150 ms of silence between chunks. ASCII replaces nonprintable bytes with dots. Hex preserves original values. No automatic retry occurs. Power loss may prevent the last log entries from reaching storage. Independent measurement is necessary to prove power restoration.

| Campo / Field | Português | English |
|---|---|---|
| PREVIEW_NO_WRITE | Prévia sem envio | Preview only |
| first_ms / elapsed_ms | Primeira leitura desde a tentativa (−1 se ausente) / duração total incluindo espera | First read after attempt (−1 if absent) / total duration including wait |
| ACK / NAK | Aceitação / recusa do protocolo | Protocol acceptance / rejection |
| TIMEOUT / PARTIAL | Sem dados / resposta incompleta | No bytes / incomplete reply |
| UNEXPECTED / RX_LIMIT | Dados divergentes / limite atingido | Unexpected bytes / capture limit reached |
| WRITE_ERROR / SHORT_WRITE | Erro de escrita / envio incompleto | Write error / short write |
| READ_ERROR / EOF | Erro de leitura / fim do fluxo | Read error / end of stream |
| PORT_NOT_IDLE / CLOCK_ERROR | Porta ocupada ou falha de consulta / erro no relógio | Port not idle or poll failure / clock error |
| errno | Código do sistema quando aplicável | OS error number where applicable |

[Driver](rwd.inc) · [Testes / Tests](TESTS.md) · [SEC](https://networkupstools.org/protocols/sec-protocol.html)
