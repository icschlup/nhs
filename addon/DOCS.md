# Home Assistant • NHS Premium 1500 VA

**0.09-nhs2** — Adicione `nhs_rwd_diagnostic` à lista `devices[].config` para ver `PREVIEW_NO_WRITE` no início e bloquear RWD. Preserve os demais parâmetros. Mantenha as permissões de comandos vazias.

**0.09-nhs2** — Add `nhs_rwd_diagnostic` to `devices[].config` to log `PREVIEW_NO_WRITE` at startup and block RWD. Preserve other parameters. Keep command permissions empty.

**Português** — [Guia completo](https://github.com/icschlup/nhs/blob/main/README.md) · [Exemplo de configuração](https://github.com/icschlup/nhs/blob/main/monitor.example.yaml)

ARM64, protocolo SEC. Informe a porta USB estável e uma senha exclusiva. Pare qualquer outro driver da mesma porta. Use o nome de host deste aplicativo na integração Network UPS Tools. A função RWD pode interromper a energia imediatamente. Mantenha-a desabilitada. O retorno físico ainda não foi validado.

**English** — [Full guide](https://github.com/icschlup/nhs/blob/main/README.en.md) · [Configuration example](https://github.com/icschlup/nhs/blob/main/monitor.example.yaml)

ARM64, SEC protocol. Enter a stable USB path and unique password. Stop any other driver using the same port. Use this app's hostname in the Network UPS Tools integration. RWD may interrupt power immediately. Leave it disabled. Physical restoration remains unverified.
