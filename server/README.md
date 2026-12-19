# WaveCue Python server

Servidor UDP independente para capturar o áudio reproduzido no PC e enviá-lo a clientes inscritos. Ele não implementa nem depende de SoundWire. Os arquivos aqui definem o contrato WaveCue compartilhado com o cliente iOS.

## Requisitos e execução

Python 3.10+ e Windows com dispositivo de reprodução acessível pelo backend WASAPI do PortAudio. Instale as dependências no ambiente Python:

```powershell
py -m pip install -r requirements.txt
py server.py --list-devices
py server.py --device 3 --name "Meu PC"
```

Use o índice retornado por `--list-devices`; `--device` é opcional e, quando omitido, o primeiro dispositivo de saída encontrado é selecionado. `--channels N` permite limitar os canais capturados antes do downmix. O servidor usa `sounddevice` com `WasapiSettings(loopback=True)`, reduz os canais a mono, converte para 44.100 Hz e PCM signed 16-bit little-endian, e emite blocos de 441 frames (882 bytes). Não há fallback com áudio sintético. Firewalls devem permitir UDP de entrada nas portas 49770 e 49771; descoberta usa multicast IPv4 e a resposta é unicast.

`--subscriber-timeout` configura expiração (padrão: 30 s). O cliente deve enviar periodicamente o pacote Subscribe para manter o endpoint ativo. Encerre com Ctrl+C para fechar sockets e o stream de captura.

## Contrato de rede

- Descoberta: query ASCII exata `WAVECUE_DISCOVER_V1`, multicast `239.255.74.73:49770`; resposta unicast `WAVECUE_SERVER_V1|49771|<server_name>` em UTF-8.
- Subscribe: `!4sBBH` com `WVC1`, versão 1, tipo 1, flags 0; o endpoint de origem é registrado.
- Áudio: header `!4sBBHII` de 16 bytes, com `WVC1`, versão 1, tipo 2, flags 0, sequence e sample_clock uint32 big-endian; payload mono PCM s16le de 44,1 kHz, 441 frames. O servidor envia unicast a cada subscriber ativo.

## Testes

Execute na pasta `server`:

```sh
python -m unittest discover -s . -p 'test_*.py' -v
```

Os testes verificam bytes do protocolo, serialização e registro/expiração de endpoints. São testes unitários e **não iniciam loopback WASAPI, não necessitam de dispositivo e não validam captura ou qualidade de áudio real**.
