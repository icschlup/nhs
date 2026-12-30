# Autoria e licenças · Credits and licensing

## Português

**Adaptação para Home Assistant por Iago Schlup ([@icschlup](https://github.com/icschlup)).** Alterações de 30 de dezembro de 2026 no driver 0.09-nhs2 incluem um comando RWD opcional, checagens de identidade e estado, confirmação e limite de uma tentativa por processo. O complemento usa a imagem ARM64 original com o executável substituído, manifesto próprio e inicialização manual.

Os arquivos de terceiros preservam suas licenças. A [licença Apache 2.0 do repositório](LICENSE) cobre a documentação própria e os utilitários independentes, exceto onde houver indicação diferente. O driver modificado e sua extensão são GPL-2.0-or-later. A licença raiz não relicencia o NUT nem o aplicativo original.

## English

**Home Assistant adaptation by Iago Schlup ([@icschlup](https://github.com/icschlup)).** Changes dated December 30, 2026 in driver 0.09-nhs2 include an optional RWD command, device and state checks, confirmation and one attempt per process. The app uses the original ARM64 image with a replacement executable, a separate manifest and manual startup.

Third-party files retain their own licenses. The repository's [Apache 2.0 license](LICENSE) covers original documentation and independent utilities unless marked otherwise. The modified driver and extension are GPL-2.0-or-later. The root license does not relicense NUT or the original app.

## Fontes originais · Original sources

| Componente / Component | Autoria / Attribution | Código e licença / Source and license |
|---|---|---|
| Gamatronic SEC | John Marley (2001), Jules Taplin (2002), Eric Lawson (2002), Arnaud Quette (2005), Nadav Moskovitch (2005) | [Original C](upstream/gamatronic.c) · [Header](upstream/gamatronic.h) · [GPL v2 or later](LICENSES/GPL-2.0.txt) |
| Network UPS Tools 2.8.5 | Network UPS Tools contributors | [Official release](https://github.com/networkupstools/nut/releases/tag/v2.8.5) · [Complete archive](upstream/nut-2.8.5.tar.gz) · See COPYING and individual source notices |
| Home Assistant Community App NUT 0.18.2 | Copyright © 2018–2026 Dale Higgs and community contributions | [Project](https://github.com/hassio-addons/app-nut/tree/v0.18.2) · [Original archive](upstream/app-nut-0.18.2.tar.gz) · [MIT](LICENSES/LICENSE.md) |
| 0.09-nhs2 | Iago Schlup, based on the authors above | [Modified C](adapted/gamatronic.c) · [Extension](rwd.inc) · [GPL v2 or later](LICENSES/GPL-2.0.txt) |

O código correspondente ao binário distribuído inclui o arquivo original do NUT, o gerador, a extensão e o script de compilação. A imagem base é obtida do registro original durante a montagem. Os nomes dos projetos identificam compatibilidade e autoria.

The corresponding source for the distributed executable includes the upstream NUT archive, generator, extension and build script. The base image is fetched from its original registry during the image build. Project names identify compatibility and authorship.

[SEC specification](https://networkupstools.org/protocols/sec-protocol.html) · [Home Assistant NUT](https://www.home-assistant.io/integrations/nut/) · [Home Assistant app repositories](https://developers.home-assistant.io/docs/apps/repository/)
