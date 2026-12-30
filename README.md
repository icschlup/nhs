# Home Assistant • NHS Premium 1500 VA

**Português** · [English](README.en.md) · [Pacote completo](https://github.com/icschlup/nhs/releases/latest) · [Autores e licenças](NOTICE.md)

Complemento para **Home Assistant OS em ARM64** que monitora o nobreak NHS Premium 1500 VA pelo Network UPS Tools (NUT). A adaptação acrescenta ao driver `gamatronic` suporte experimental ao comando SEC `RWD`, que solicita uma interrupção temporizada da saída.

> **Monitoramento verificado em equipamento real. RWD desabilitado por padrão.** O ensaio físico na versão anterior não obteve confirmação do nobreak. A versão 0.09-nhs2 foi testada com respostas simuladas. O corte pode ser imediato e o retorno após 15 segundos não é garantido.

## Diagnóstico sem corte

Acrescente `nhs_rwd_diagnostic` à lista `config` do dispositivo e reinicie apenas o aplicativo. Preserve as opções existentes. Esse modo bloqueia o comando privado, inclusive se `nhs_rwd_enable` estiver presente. A linha `PREVIEW_NO_WRITE` mostra os bytes previstos, sem escrever RWD na serial. As leituras de monitoramento continuam. Mantenha `instcmds` e `actions` vazios. [Como interpretar os registros](DIAGNOSTICS.md).

[Adicionar repositório ao Home Assistant](https://my.home-assistant.io/redirect/supervisor_addon_repository/?repository_url=https%3A%2F%2Fgithub.com%2Ficschlup%2Fnhs)

## O que você pode fazer

- Acompanhar tensão de entrada e saída, carga da bateria, frequência, consumo percentual e estado da rede nas entidades da integração NUT.
- Usar os estados `OL` (rede) e `OB` (bateria) em automações. A integração pode deixar de registrar interrupções menores que seu intervalo de consulta.
- Atender clientes NUT em outros computadores, se você publicar a porta na rede local. Cada cliente precisa de sua própria política de desligamento.
- Comparar o [driver original](upstream/gamatronic.c) e o [driver adaptado](adapted/gamatronic.c), recompilar e testar sem um nobreak conectado.

O pacote não cria agendamentos de desligamento, botões de energia, alertas de Telegram ou automações domésticas. Use o complemento convencional se precisar apenas do monitoramento padrão.

## Compatibilidade verificada

| Componente | Referência |
|---|---|
| Plataforma | Home Assistant OS, Supervisor, Linux AArch64 |
| Nobreak | NHS Sistemas de Energia, `PREMIUM 1500 VA` |
| Firmware | `PDVPR(PWM_KV30_0) V.27` |
| Ligação | USB com porta serial virtual e protocolo SEC |
| Base | Home Assistant Community App NUT 0.18.2, NUT 2.8.5 |
| Driver | `gamatronic` 0.09 → 0.09-nhs2 |

O binário incluído é exclusivo para ARM64. O modelo comercial por si só não identifica o protocolo. Outras revisões, especialmente equipamentos com protocolo binário NHS, podem precisar de outro driver.

## Instalar no Home Assistant

1. Faça um backup das opções atuais e anote o caminho USB, os usuários, a porta e as automações que verificam a execução do complemento. Escolha um período com rede elétrica estável. A troca interrompe temporariamente as leituras.
2. Em **Configurações → Aplicativos → Loja de aplicativos → ⋮ → Repositórios**, adicione `https://github.com/icschlup/nhs`. Em versões anteriores, procure **Complementos**. Este pacote usa o Supervisor e dispensa HACS.
3. Instale **Home Assistant • NHS UPS (NUT + RWD)**. Mantenha o início manual durante a validação. A montagem usa uma imagem ARM64 fixada por digest no [Dockerfile](addon/Dockerfile) e requer acesso ao registro GHCR.
4. Em **Configurações → Sistema → Hardware**, identifique a porta serial do nobreak. Prefira o caminho estável em `/dev/serial/by-id/`. Copie o [exemplo de monitoramento](monitor.example.yaml) para as opções e substitua o caminho e a senha. Preserve os limites que você já validou para sua bateria.
5. Antes de iniciar, pause o watchdog e as rotinas que reiniciam o servidor NUT anterior. Pare o complemento anterior e desligue seu início automático. Apenas um driver pode controlar a serial por vez.
6. Inicie o novo complemento. Aguarde a leitura inicial. Em **Configurações → Dispositivos e serviços**, adicione **Network UPS Tools (NUT)** ou reconfigure a entrada existente. Use o nome de host exibido pelo Supervisor para esta instalação, porta `3493` e o usuário configurado. O prefixo do host depende de como o pacote foi instalado.
7. Confirme no log a versão `0.09-nhs2`. Confira duas atualizações de tensão e compare a bateria e o estado com o painel do nobreak. Confira a reconexão dos clientes. Só então ative o início automático e o watchdog e redirecione as rotinas de recuperação ao novo aplicativo.

**Instalação local alternativa.** Extraia o pacote completo, copie apenas o conteúdo de [addon](addon) para uma pasta própria no compartilhamento de aplicativos locais e atualize a loja. Escolha um único método de instalação. A instalação local foi validada em um HA real.

### Rede e usuários

O exemplo deixa `instcmds` e `actions` vazios e `shutdown_host` falso. A porta externa fica desativada por padrão. Para clientes na LAN, publique TCP 3493 apenas na rede confiável e restrinja o acesso aos hosts necessários. Para um cliente que monitora desligamento, crie um usuário próprio com `upsmon: secondary`. Não publique credenciais no GitHub. O aplicativo acessa dispositivos USB e executa o driver como root dentro do contêiner.

## Por que existe esta adaptação?

O firmware consultado anunciou os IDs **80** (RWD) e **82** (SDA) na resposta AP2. O ID **83** (PSD) estava ausente. A rotina original `shutdown.return` usa PSD e não produziu um ciclo físico confirmado nessa unidade. O driver original define RWD no cabeçalho, mas não o oferece como comando. O [protocolo SEC](https://networkupstools.org/protocols/sec-protocol.html) descreve RWD como ação imediata seguida de retorno após o intervalo indicado.

A extensão [rwd.inc](rwd.inc) mantém o desligamento padrão do NUT separado. O novo comando privado exige ativação explícita por opção do driver, permissão no NUT e confirmação. Exige também a identificação exata do aparelho, a assinatura AP2 observada, estado `OL`, SDA 1, bateria a 100%, ausência de alarmes e saída em rede. Bloqueia uma segunda tentativa no mesmo processo, inclusive após falha de confirmação. Um reinício do driver reinicia essa trava.

**Segurança de bancada.** Não habilite o recurso em uma instalação em uso. O comando não encerra sistemas operacionais antes do corte. Use carga descartável, medição independente, presença física e alimentação separada para o controlador e a rede. Uma aceitação do protocolo não prova o retorno da tensão. Se a resposta se perder, não tente novamente automaticamente.

## Testar e compilar

Em Linux x86-64 com Docker, execute `sh test.sh` na raiz. A montagem baixa dependências. O ensaio roda sem rede, com pseudoterminal, socket Unix privado e o binário ARM64 sob QEMU. Não conecte USB ao contêiner. Veja [resultados e reprodução](TESTS.md).

Para recompilar o binário em Debian 12 x86-64 descartável, siga [BUILD.md](BUILD.md). O pacote inclui os arquivos originais completos em [upstream](upstream), a adaptação e seu código gerador. Verifique os arquivos com `sha256sum -c SHA256SUMS` antes de recompilar.

## Diagnóstico e reversão

| Sintoma | Verificação |
|---|---|
| `WAIT` na inicialização | Aguarde a primeira consulta completa e a atualização da integração. |
| `Driver not connected` persistente | Confira USB, caminho por ID, protocolo e se há outro processo usando a serial. |
| Clientes conectados, sensores indisponíveis | Reconfigure o host da integração. O nome do complemento antigo pode ter deixado de resolver. |
| RWD ausente da lista de comandos | Estado esperado no perfil de monitoramento. |

Para voltar, pause a recuperação, pare o aplicativo adaptado, desative seu início automático e libere a porta. Restaure o anterior com as opções salvas. Reconfigure o host da integração e restaure as referências nas automações, o watchdog e o início automático. Confira as leituras e os clientes antes de remover qualquer pacote.

## Créditos

Adaptação de **Iago Schlup (@icschlup)**. O driver original é de **John Marley, Jules Taplin, Eric Lawson, Arnaud Quette e Nadav Moskovitch**, com manutenção da comunidade NUT. O complemento base é de **Dale Higgs e colaboradores do Home Assistant Community Apps**. Projeto independente, sem vínculo oficial com os fabricantes ou projetos citados. Consulte [autoria, fontes e licenças](NOTICE.md).
