# Compilação · Building from source

## Português

A instalação comum usa [addon/gamatronic](addon/gamatronic) já compilado. Para auditar ou alterar o driver, use uma cópia descartável do repositório em Debian 12 x86-64. A compilação substitui o executável dessa cópia. O script usa o NUT incluído, verifica o SHA-256 do arquivo e do código de origem e compara o resultado gerado com [adapted/gamatronic.c](adapted/gamatronic.c). A comparação impede compilar uma versão diferente por engano. O binário pode variar conforme caminho, versão do compilador e ambiente.

## English

Normal installation uses the prebuilt [addon/gamatronic](addon/gamatronic). To audit or modify the driver, use a disposable checkout on Debian 12 x86-64. Building replaces the executable in that checkout. The script uses the bundled NUT distribution, checks the archive and original source SHA-256 hashes, then compares generated code against [adapted/gamatronic.c](adapted/gamatronic.c). This prevents unintended source drift. Binary output can vary with paths, compiler and environment.

## Debian 12 amd64

```sh
sha256sum -c SHA256SUMS
sudo apt-get update
sudo apt-get install --no-install-recommends gcc g++ gcc-aarch64-linux-gnu g++-aarch64-linux-gnu libc6-dev libc6-dev-arm64-cross make python3 file
sh build.sh
file addon/gamatronic
aarch64-linux-gnu-readelf -d addon/gamatronic | grep NEEDED
sh test.sh
docker build --platform linux/arm64 -t nhs-ha:local addon
```

**PT** — Docker é necessário para as duas últimas etapas. O teste roda em amd64 com QEMU. A imagem final é ARM64. O [Dockerfile](addon/Dockerfile) mantém a base do aplicativo comunitário, inclusive o servidor NUT, e troca apenas o driver serial. As opções de compilação aparecem em [build.sh](build.sh). Para inspecionar a alteração, use o comando abaixo. A saída 1 de diff é esperada quando existem diferenças.

**EN** — Docker is required for the final two steps. Tests run on amd64 using QEMU. The resulting image targets ARM64. The [Dockerfile](addon/Dockerfile) retains the community app base, including its NUT server, and replaces only the serial driver. [build.sh](build.sh) lists the build options. Inspect the modification with the command below. A diff exit code of 1 is expected when files differ.

```sh
diff -u upstream/gamatronic.c adapted/gamatronic.c
```
