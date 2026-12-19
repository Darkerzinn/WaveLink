# WaveLink

<p align="center">
  <img src="docs/assets/wavelink_wavefield.png" alt="WaveLink — ondas de áudio abstratas em gradiente violeta" width="100%">
</p>

<p align="center">
  <a href="https://darkerzinn.github.io/WaveLink/">Site / Website</a> ·
  <a href="https://darkerzinn.github.io/WaveLink/repo/">Fonte Cydia / Cydia source</a> ·
  <a href="cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/">Adicionar no Cydia / Add to Cydia</a>
</p>

<p align="center"><strong>BETA · 0.1.0-3+debug · iPod touch 5 / ARMv7 · binário iOS 9.0+ · pacote Cydia iOS 9.3+</strong></p>

> **Aviso de beta:** o pacote foi compilado e o binário ARMv7 foi verificado, mas a instalação e a reprodução ainda não foram testadas em um iPod físico. Use como versão experimental.

[Português](#português) · [English](#english)

## Português

### O que é

WaveLink é um protótipo independente de áudio em rede local: um servidor Python para Windows captura o áudio do PC e um cliente nativo Objective-C/UIKit/Core Audio o reproduz no iPod touch. A descoberta do servidor é automática pela rede local. **WaveLink usa um protocolo próprio; não é compatível com o SoundWire Server.**

### Instalar pelo Cydia

1. No iPod desbloqueado com Cydia, abra [Adicionar fonte no Cydia](cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/).
2. Se preferir, adicione manualmente esta fonte: <https://darkerzinn.github.io/WaveLink/repo/>.
3. Atualize as fontes, procure **WaveLink** e instale a versão beta.

O site do projeto é <https://darkerzinn.github.io/WaveLink/>. O feed é um repositório APT plano (`./`) com `Packages`, `Packages.gz`, `Packages.bz2` e o pacote ARMv7.

### Compatibilidade e estado

- **Alvo:** iPod touch 5, ARMv7, iOS 9.3.5. O binário declara mínimo iOS 9.0; o pacote Debian exige `firmware (>= 9.3)`.
- **Servidor:** Python no Windows, com captura WASAPI loopback; veja [`server/README.md`](server/README.md).
- **Cliente:** Objective-C/UIKit e reprodução Core Audio; descoberta multicast e fluxo PCM mono 44,1 kHz por UDP.
- **Testes já feitos:** compilação/link para ARMv7, inspeção do load command `LC_VERSION_MIN_IPHONEOS` e verificação de pacote, plist e feed.
- **Ainda pendente:** instalação no iPod físico, captura WASAPI real e teste audível de ponta a ponta.

### Servidor Windows

No PowerShell, na pasta `server`:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
py server.py --list-devices
py server.py --device 3 --name "WaveLink PC"
```

Use o índice WASAPI exibido por `--list-devices`; o firewall deve permitir UDP nas portas `49770` e `49771`.

### Desenvolvimento e protocolo

- [Contrato de rede WaveLink v1](docs/PROTOCOL.md)
- [Estado do projeto](docs/STATUS.md)
- [Matriz de testes](docs/TEST_MATRIX.md)
- Testes do servidor: `cd server && python3 -m unittest discover -s . -p 'test_*.py' -v`
- O alvo de dispositivo do Theos é `iphone:clang:16.5:9.0`, `armv7`; a configuração e o pacote beta estão em [`ios/Makefile`](ios/Makefile) e [`ios/packages/`](ios/packages/).

### Política de versões

Toda atualização continuará identificada e distribuída como **beta** até que Carlos autorize explicitamente uma release estável. Nenhum build deve ser marcado como estável antes dessa autorização.

## English

### About

WaveLink is an independent local-network audio prototype: a Python server captures Windows PC audio and a native Objective-C/UIKit/Core Audio client plays it on an iPod touch. The server is discovered automatically on the LAN. **WaveLink uses its own protocol and is not compatible with SoundWire Server.**

### Install from Cydia

1. On a jailbroken iPod with Cydia, open [Add WaveLink to Cydia](cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/).
2. Or add this source manually: <https://darkerzinn.github.io/WaveLink/repo/>.
3. Refresh sources, search for **WaveLink**, and install the beta.

The project website is <https://darkerzinn.github.io/WaveLink/>. Its flat APT feed (`./`) includes `Packages`, `Packages.gz`, `Packages.bz2`, and the ARMv7 package.

### Compatibility and status

- **Target:** iPod touch 5, ARMv7, iOS 9.3.5. The binary declares iOS 9.0 minimum; the Debian package requires `firmware (>= 9.3)`.
- **Server:** Python on Windows with WASAPI loopback capture; see [`server/README.md`](server/README.md).
- **Client:** Objective-C/UIKit and Core Audio playback; multicast discovery and mono 44.1 kHz PCM over UDP.
- **Verified so far:** ARMv7 device build/link, `LC_VERSION_MIN_IPHONEOS` load command, package metadata, app plist, and repository indexes.
- **Still to test:** installation on a physical iPod, real WASAPI capture, and end-to-end audible playback.

### Release policy

All updates remain **beta** until Carlos explicitly authorizes a stable release. Do not label any build stable before that authorization.
