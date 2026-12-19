# WaveLink

<p align="center">
  <img src="docs/assets/wavelink_wavefield.png" alt="WaveLink — ondas de áudio abstratas em gradiente violeta" width="100%">
</p>

<p align="center">
  <a href="https://darkerzinn.github.io/WaveLink/">Site / Website</a> ·
  <a href="https://darkerzinn.github.io/WaveLink/repo/">Fonte Cydia / Cydia source</a> ·
  <a href="cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/">Adicionar no Cydia / Add to Cydia</a>
</p>

<p align="center"><strong>BETA · 0.1.0-4+debug · iPod touch 5 / ARMv7 · binário iOS 9.0+ · pacote Cydia iOS 9.3+</strong></p>

> **Aviso de beta:** o pacote ARMv7 ainda não foi instalado/testado em um iPod físico. A captura WASAPI real no Windows também não foi testada; a reprodução de ponta a ponta continua pendente.

[Português](#português) · [English](#english)

## Português

### O que é

WaveLink é um protótipo independente de áudio em rede local: um servidor Python para Windows captura o áudio do PC e um cliente nativo Objective-C/UIKit/Core Audio o reproduz no iPod touch. O cliente tenta descobrir o servidor automaticamente e permite configurar IPv4 e porta UDP na aba **Ajustes**; com a descoberta habilitada, usa o IP manual como fallback quando o multicast não funciona na rede. **WaveLink usa um protocolo próprio; não é compatível com o SoundWire Server.**

### Notas da beta 0.1.0-4+debug

- Ajustes no layout nativo para a tela de 4 polegadas do iPod touch, com abas **Reproduzir/Ajustes**.
- A aba Ajustes permite informar IPv4 e porta manualmente; a descoberta automática continua disponível e pode recorrer ao endereço salvo.
- **Validação pendente:** ainda não foi testado em iPod físico nem com captura WASAPI real no Windows. A reprodução de ponta a ponta também precisa ser testada.

### Instalar pelo Cydia

1. No iPod desbloqueado com Cydia, abra [Adicionar fonte no Cydia](cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/).
2. Se preferir, adicione manualmente esta fonte: <https://darkerzinn.github.io/WaveLink/repo/>.
3. Atualize as fontes, procure **WaveLink** e instale a versão beta **0.1.0-4+debug**.

O site do projeto é <https://darkerzinn.github.io/WaveLink/>. O feed é um repositório APT plano (`./`) com `Packages`, `Packages.gz`, `Packages.bz2` e os pacotes beta ARMv7 anteriores e atuais.

### Compatibilidade e estado

- **Alvo:** iPod touch 5, ARMv7, iOS 9.3.5. O binário declara mínimo iOS 9.0; o pacote Debian exige `firmware (>= 9.3)`.
- **Servidor:** Python no Windows, com captura WASAPI loopback; veja [`server/README.md`](server/README.md).
- **Cliente:** Objective-C/UIKit, abas nativas **Reproduzir/Ajustes**, IPv4/porta persistentes, descoberta multicast com fallback manual e reprodução Core Audio; fluxo PCM mono 44,1 kHz por UDP.
- **Validado nesta atualização:** compilação e link do cliente ARMv7; testes do servidor e verificações estáticas.
- **Ainda pendente:** instalação no iPod físico, captura WASAPI real e teste audível de ponta a ponta.

### Servidor Windows

No Windows, executar `server.py` sem argumentos abre a interface Tkinter nativa. Ela permite escolher a saída WASAPI, iniciar/parar a captura e copiar o IPv4 local para informar na aba Ajustes do iPod. No PowerShell, a CLI continua disponível:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
py server.py
py server.py --list-devices
py server.py --device 3 --name "WaveLink PC"
```

Use o índice WASAPI exibido por `--list-devices`; o firewall deve permitir UDP nas portas `49770` e `49771`. A captura física ainda precisa ser validada em Windows real.

### Desenvolvimento e protocolo

- [Contrato de rede WaveLink v1](docs/PROTOCOL.md)
- [Estado do projeto](docs/STATUS.md)
- [Matriz de testes](docs/TEST_MATRIX.md)
- Testes do servidor: `cd server && python3 -m unittest discover -s . -p 'test_*.py' -v`
- O alvo de dispositivo do Theos é `iphone:clang:16.5:9.0`, `armv7`; os pacotes beta estão em [`ios/packages/`](ios/packages/) e no feed [`docs/repo/`](docs/repo/).

### Política de versões

Toda atualização continuará identificada e distribuída como **beta** até que Carlos autorize explicitamente uma release estável. Nenhum build deve ser marcado como estável antes dessa autorização.

## English

### About

WaveLink is an independent local-network audio prototype: a Python server captures Windows PC audio and a native Objective-C/UIKit/Core Audio client plays it on an iPod touch. The client first discovers the server automatically and also provides manual IPv4 and UDP-port fields in the native **Settings** tab; when discovery is enabled, it falls back to the saved manual address if multicast is blocked. **WaveLink uses its own protocol and is not compatible with SoundWire Server.**

### Beta 0.1.0-4+debug release notes

- Native layout updates for the iPod touch's 4-inch display, with **Play/Settings** tabs.
- Settings accepts a manual IPv4 address and port; automatic discovery remains available and can fall back to the saved address.
- **Testing still pending:** it has not been tested on a physical iPod or with real WASAPI capture on Windows. End-to-end playback still needs validation.

### Install from Cydia

1. On a jailbroken iPod with Cydia, open [Add WaveLink to Cydia](cydia://url/https://cydia.saurik.com/api/share#?source=https://darkerzinn.github.io/WaveLink/repo/).
2. Or add this source manually: <https://darkerzinn.github.io/WaveLink/repo/>.
3. Refresh sources, search for **WaveLink**, and install beta **0.1.0-4+debug**.

The project website is <https://darkerzinn.github.io/WaveLink/>. Its flat APT feed (`./`) includes `Packages`, `Packages.gz`, `Packages.bz2`, and previous/current ARMv7 beta packages.

### Compatibility and status

- **Target:** iPod touch 5, ARMv7, iOS 9.3.5. The binary declares iOS 9.0 minimum; the Debian package requires `firmware (>= 9.3)`.
- **Server:** Python on Windows with WASAPI loopback capture and a native Tkinter control panel; see [`server/README.md`](server/README.md).
- **Client:** Objective-C/UIKit with native **Play/Settings** tabs, saved manual IPv4/port, multicast discovery with manual fallback, and Core Audio playback; mono 44.1 kHz PCM over UDP.
- **Verified in this update:** ARMv7 client compilation/link, server tests, and static checks.
- **Still to test:** installation on a physical iPod, real WASAPI capture, and end-to-end audible playback.

### Windows server

On Windows, running `server.py` without arguments opens the native Tkinter interface. It lets you select the WASAPI output, start/stop capture, and copy the local IPv4 address for the iPod Settings tab. The CLI remains available in PowerShell:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
py server.py
py server.py --list-devices
py server.py --device 3 --name "WaveLink PC"
```

Use the WASAPI index shown by `--list-devices`; allow UDP ports `49770` and `49771` through the firewall. Real Windows capture still needs testing.

### Development and protocol

- [WaveLink v1 network contract](docs/PROTOCOL.md)
- [Project status](docs/STATUS.md)
- [Test matrix](docs/TEST_MATRIX.md)
- Server tests: `cd server && python3 -m unittest discover -s . -p 'test_*.py' -v`
- The Theos device target is `iphone:clang:16.5:9.0`, `armv7`; beta packages are archived in [`ios/packages/`](ios/packages/) and served from [`docs/repo/`](docs/repo/).

### Release policy

All updates remain **beta** until Carlos explicitly authorizes a stable release. Do not label any build stable before that authorization.
