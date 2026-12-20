# WaveLink 1.0.0

Áudio local entre computadores e dispositivos móveis, usando o protocolo WaveLink v1.

**Versão estável publicada:** 1.0.0, sem alterações. A beta `1.1.0-beta.1` está separada na [release beta do GitHub](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.1.0-beta.1) e na [fonte beta do Cydia](https://darkerzinn.github.io/WaveLink/repo/); ela não substitui a versão estável. Veja as [notas da beta](docs/BETA-1.1.0-beta.1.md) antes de instalar.

- [Site / Website](https://darkerzinn.github.io/WaveLink/)
- [Release do GitHub / GitHub release](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.0.0)
- [Fonte Cydia estável / Stable Cydia source](https://darkerzinn.github.io/WaveLink/repo-stable/)
- [Fonte Cydia beta / Beta Cydia source](https://darkerzinn.github.io/WaveLink/repo/)

## Português

### O que está incluído

| Plataforma | Artefato | Requisito declarado | SHA-256 |
|---|---|---|---|
| Windows | `WaveLinkServerC-x64.exe` — servidor nativo C x64 com interface e bandeja do sistema | Windows x64 | `79e2607a559508065448dc615ed5791d3d4fda9dde44fcd4d762750e090082ba` |
| Android | `WaveLink-Android-1.0.0.apk` — cliente nativo Java com descoberta, IP/porta manual, ajustes e áudio | Android 6.0 / API 23+ | `9c3ed668ecb1898dde907d19e3b9ed0c37aa88fb27442dc7d4f1f67864b06fa0` |
| iOS legado | `org.wavelink.legacy_1.0.0_iphoneos-arm.deb` — cliente UIKit em tela cheia, ícone WaveLink e opção de modo escuro | iPod touch 5 / ARMv7; o pacote requer iOS 9.3+ | `e03e53bd21b26a80a7d2910ffd6a2f0cb66ff91049cfa303550b253bbe7bb049` |

O mínimo declarado pelo executável iOS é iOS 9.0; a dependência Debian exige `firmware (>= 9.3)`. A interface iOS aceita retrato e paisagem e oculta a barra de status. O layout se adapta à tela; 1136 × 640 pixels é a resolução de referência solicitada.

### Instalação

- **Windows:** baixe o EXE da seção Assets do release e execute em um PC Windows x64. O firewall pode pedir permissão de rede; PC e cliente precisam estar na mesma LAN.
- **Android:** baixe o APK e instale no aparelho Android 6.0 ou superior. A instalação de um APK fora da loja pode exigir autorização do Android.
- **Beta Android 1.1.0-beta.1:** [baixe o APK beta](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.1.0-beta.1); declara Android 4.0/API 14 até Android 16/API 36. A nova chave exige desinstalar a 1.0.0 antes da beta, o que remove os dados locais do app.
- **Cydia:** em um dispositivo desbloqueado, adicione `https://darkerzinn.github.io/WaveLink/repo-stable/`, atualize as fontes e instale WaveLink 1.0.0. O feed beta existente em `/repo/` permanece separado.

### Protocolo e segurança

Descoberta multicast: `239.255.74.73:49770`; inscrição, controle e áudio: UDP/49771. O áudio é PCM mono, signed 16-bit little-endian, 44.1 kHz. A versão 1 do protocolo não inclui criptografia nem autenticação; use apenas em uma rede local confiável. Veja [`docs/PROTOCOL.md`](docs/PROTOCOL.md).

### Validação

Compilações e verificações de protocolo/assinatura passaram no ambiente de build. Os testes automatizados verificam propriedades delimitadas do binário e do protocolo; **não houve teste em iPod ou Android físico, nem teste de captura WASAPI em um PC Windows real, nem reprodução audível de ponta a ponta**. O teste de protocolo Windows passou com GCC e Wine, o que não valida hardware ou captura de áudio.

## English

### Included

| Platform | Artifact | Declared requirement | SHA-256 |
|---|---|---|---|
| Windows | `WaveLinkServerC-x64.exe` — native C x64 server with a window and system tray | Windows x64 | `79e2607a559508065448dc615ed5791d3d4fda9dde44fcd4d762750e090082ba` |
| Android | `WaveLink-Android-1.0.0.apk` — native Java client with discovery, manual IP/port, settings, and audio | Android 6.0 / API 23+ | `9c3ed668ecb1898dde907d19e3b9ed0c37aa88fb27442dc7d4f1f67864b06fa0` |
| Legacy iOS | `org.wavelink.legacy_1.0.0_iphoneos-arm.deb` — fullscreen UIKit client, WaveLink icon, and dark-mode option | iPod touch 5 / ARMv7; package requires iOS 9.3+ | `e03e53bd21b26a80a7d2910ffd6a2f0cb66ff91049cfa303550b253bbe7bb049` |

The iOS executable declares iOS 9.0 minimum; its Debian dependency requires `firmware (>= 9.3)`. The interface supports portrait and landscape and hides the status bar. Layout adapts to the display; 1136 × 640 pixels is the requested reference resolution.

### Install

- **Windows:** download the EXE from the release Assets and run it on a Windows x64 PC. Windows Firewall may request network access; the PC and client must be on the same LAN.
- **Android:** download and install the APK on Android 6.0 or newer. Android may require permission to install an APK from outside the store.
- **Android beta 1.1.0-beta.1:** [download the beta APK](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.1.0-beta.1); it declares Android 4.0/API 14 through Android 16/API 36. Its new signing key requires uninstalling 1.0.0 first, which removes the app's local data.
- **Cydia:** on a jailbroken device, add `https://darkerzinn.github.io/WaveLink/repo-stable/`, refresh sources, and install WaveLink 1.0.0. The existing beta feed at `/repo/` remains separate.

### Protocol and security

Multicast discovery uses `239.255.74.73:49770`; subscription, control, and audio use UDP/49771. Audio is mono signed 16-bit little-endian PCM at 44.1 kHz. Protocol v1 provides no encryption or authentication; use only on a trusted local network. See [`docs/PROTOCOL.md`](docs/PROTOCOL.md).

### Validation

Builds and protocol/signature checks passed in the build environment. Automated tests verify bounded binary and protocol properties; **the apps have not been tested on a physical iPod or Android device, WASAPI capture has not been tested on a real Windows PC, and audible end-to-end playback has not been validated**. The Windows protocol test passed under GCC and Wine; that does not validate hardware or audio capture.
