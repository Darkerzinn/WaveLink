# WaveLink — status do beta

WaveLink é um projeto independente de áudio em rede local, com protocolo próprio descrito em `PROTOCOL.md`. Não é compatível com o SoundWire Server original.

## Pacote beta preparado

- Pacote: `org.wavelink.legacy` versão `0.1.0-3+debug`, arquitetura Debian `iphoneos-arm`.
- O binário incluído é Mach-O ARMv7 para iOS de dispositivo; o `Info.plist` declara mínimo iOS 9.0. O controle Debian exige `firmware (>= 9.3)`, então o Cydia pede iOS 9.3 ou posterior.
- O pacote `.deb` existe em `ios/packages/` e foi copiado sem alterações para `docs/repo/`. SHA-256 do pacote: `93ab4cafc74d7552a94fd6888164e25191caaf4537d2dfd1ca38bc2f5a95d89`.
- O feed plano inclui `Packages`, `Packages.gz`, `Packages.bz2`, `Release`, `CydiaIcon.png` e o mesmo `.deb`; os arquivos comprimidos foram testados e os índices conferidos contra os hashes de `Release`.
- O build está configurado como `iphone:clang:16.5:9.0`, `ARCHS=armv7`; isso indica alvo de dispositivo, não simulador.
- Site estático bilíngue (detecção PT-BR/inglês e troca manual), README bilíngue e arte editável em PSD acompanham o projeto.

## Validações já executadas

Os cinco testes `unittest` do servidor passam. O pacote foi lido por `dpkg-deb`, a cópia no feed foi comparada byte a byte e `file` identifica o executável empacotado como Mach-O ARMv7. A sintaxe JavaScript do site também passa em `node --check`.

## Ainda não validado em equipamento real

O `.deb` ainda não foi instalado no iPod touch físico. Permanecem pendentes a descoberta em uma LAN real, captura WASAPI loopback no Windows, reprodução audível de ponta a ponta, comportamento com tela bloqueada e testes de estabilidade/perda de pacotes. Trate esta versão como beta experimental.

## Canal de versões

Esta versão permanece no canal beta. Todas as atualizações futuras continuam beta até Carlos autorizar explicitamente uma release estável.
