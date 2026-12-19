# WaveLink Python server

Servidor UDP independente que captura o áudio reproduzido no PC e o envia a clientes inscritos. Não implementa nem depende de SoundWire. Este diretório contém o servidor e o contrato WaveLink compartilhado com o cliente iOS.

## Português

### Requisitos e execução

Python 3.10+ e Windows com um dispositivo de saída WASAPI. A captura usa **PyAudioWPatch 0.2.12.9**, que expõe o dispositivo WASAPI loopback como entrada de áudio. Instale as dependências:

```powershell
py -m pip install -r requirements.txt
```

No Windows, executar `py server.py` sem argumentos abre a interface Tkinter nativa. Selecione uma saída WASAPI, defina o nome do PC e use **Start capture**/**Stop capture**. A janela mostra o estado e logs, o IP LAN (com botão para copiar) e a instrução para inserir esse IP no WaveLink do iPod quando solicitado.

A enumeração de dispositivos e a inicialização/parada do servidor acontecem fora da thread da interface; portanto, operações lentas não devem congelar a janela. Se nenhum dispositivo aparecer, use **Refresh devices**.

A CLI continua disponível:

```powershell
py server.py --list-devices
py server.py --device 3 --name "Meu PC"
py server.py --channels 2 --subscriber-timeout 30
```

`--list-devices` lista índices e dados das saídas WASAPI. `--device` aceita um índice listado; sem a opção, usa a saída WASAPI padrão. `--channels N` limita os canais antes do downmix mono. `--name` define o nome anunciado (padrão `WaveCue PC`); `--subscriber-timeout` expira clientes inativos (padrão 30 s). Ctrl+C encerra a CLI. Firewalls devem permitir UDP de entrada nas portas 49770 e 49771; descoberta usa multicast IPv4 e resposta unicast.

O servidor converte PCM signed 16-bit little-endian para 44.100 Hz e envia blocos de 441 frames (882 bytes). Não há fallback de áudio sintético. O IP mostrado é o endereço LAN detectado; computador e iPod devem estar na rede local apropriada.

### Contrato de rede

- Descoberta: query ASCII exata `WAVECUE_DISCOVER_V1`, multicast `239.255.74.73:49770`; resposta unicast `WAVECUE_SERVER_V1|49771|<server_name>` em UTF-8.
- Subscribe: `!4sBBH` com `WVC1`, versão 1, tipo 1, flags 0; o endpoint de origem é registrado.
- Áudio: header `!4sBBHII` de 16 bytes, com `WVC1`, versão 1, tipo 2, flags 0, sequence e sample_clock uint32 big-endian; payload mono PCM s16le de 44,1 kHz, 441 frames. O servidor envia unicast a cada subscriber ativo.

### Testes e validação

Na pasta `server`:

```sh
python -m unittest discover -s . -p 'test_*.py' -v
```

Os testes cobrem protocolo, registro, conversão de dispositivos estruturados e utilitários da GUI sem abrir Tkinter. **Eles não validam captura física no Windows**; essa validação exige dispositivo WASAPI real e reprodução de áudio.

## English

### Requirements and usage

Python 3.10+ and Windows with a WASAPI output device. Capture uses **PyAudioWPatch 0.2.12.9**, which exposes WASAPI loopback devices as audio inputs. Install dependencies:

```powershell
py -m pip install -r requirements.txt
```

On Windows, run `py server.py` with no arguments to open the native Tkinter interface. Select a WASAPI output, set the PC name, and use **Start capture**/**Stop capture**. The window shows status and logs, the detected LAN IP (with a copy button), and instructions to enter that IP in WaveLink on the iPod when prompted.

Device enumeration and server start/stop run outside the UI thread so slow operations should not freeze the window. If no devices are listed, use **Refresh devices**.

The existing CLI remains available:

```powershell
py server.py --list-devices
py server.py --device 3 --name "My PC"
py server.py --channels 2 --subscriber-timeout 30
```

`--list-devices` prints WASAPI output indices and details. `--device` accepts one of those indices; when omitted, the default WASAPI output is used. `--channels N` limits channels before mono downmix. `--name` sets the advertised name (default `WaveCue PC`); `--subscriber-timeout` expires idle clients (default 30 s). Use Ctrl+C to stop the CLI. Allow inbound UDP on ports 49770 and 49771; discovery uses IPv4 multicast and the response is unicast.

The server converts signed 16-bit little-endian PCM to 44,100 Hz and sends 441-frame (882-byte) blocks. There is no synthetic-audio fallback. The displayed IP is the detected LAN address; the PC and iPod must be on the appropriate local network.

### Network contract

- Discovery: exact ASCII query `WAVECUE_DISCOVER_V1`, multicast `239.255.74.73:49770`; unicast UTF-8 response `WAVECUE_SERVER_V1|49771|<server_name>`.
- Subscribe: `!4sBBH` with `WVC1`, version 1, type 1, flags 0; the source endpoint is registered.
- Audio: 16-byte `!4sBBHII` header with `WVC1`, version 1, type 2, flags 0, sequence and sample_clock uint32 big-endian; mono 44.1 kHz s16le PCM payload, 441 frames. Audio is sent by unicast to each active subscriber.

### Tests and validation

From the `server` directory:

```sh
python -m unittest discover -s . -p 'test_*.py' -v
```

Tests cover the protocol, registry, structured device mapping, and GUI utilities without opening Tkinter. **They do not validate physical Windows capture**; that requires a real WASAPI device and audio playback.
