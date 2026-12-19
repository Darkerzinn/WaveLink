# Protocolo WaveLink v1

WaveLink é um transmissor/receptor de áudio independente para LAN. Não fala com SoundWire Server nem reutiliza o formato dos pacotes SoundWire.

## Rede

- Descoberta multicast IPv4: `239.255.74.73`, UDP/49770.
- Porta UDP de controle e áudio do servidor: 49771.
- O iPod envia por um socket UDP com porta local dinâmica e o mantém aberto para a resposta unicast e o fluxo de áudio.

## Descoberta

O cliente envia os bytes ASCII exatos `WAVECUE_DISCOVER_V1`, sem NUL final, para `239.255.74.73:49770`. O servidor responde em unicast ao endereço e à porta de origem da query, com UTF-8:

```text
WAVECUE_SERVER_V1|49771|<nome_do_servidor>
```

O cliente obtém o endereço IPv4 a partir da origem da resposta e valida a porta anunciada. O nome do servidor não pode conter `|`, CR ou LF.

## Inscrição

O cliente envia um datagrama de 8 bytes para o IP anunciado e UDP/49771. Inteiros em network byte order:

| Offset | Largura | Valor |
|---:|---:|---|
| 0 | 4 | ASCII `WVC1` |
| 4 | 1 | versão `1` |
| 5 | 1 | tipo `1` (subscribe) |
| 6 | 2 | flags `0` |

O servidor registra o endpoint IPv4/UDP de origem e expira inscrições inativas. O cliente reenvia subscribe enquanto a reprodução estiver ativa.

## Áudio

Cada datagrama de áudio tem cabeçalho de 16 bytes seguido de PCM. Inteiros do cabeçalho em network byte order:

| Offset | Largura | Valor |
|---:|---:|---|
| 0 | 4 | ASCII `WVC1` |
| 4 | 1 | versão `1` |
| 5 | 1 | tipo `2` (áudio) |
| 6 | 2 | flags `0` |
| 8 | 4 | sequência uint32 crescente, com wrap em 2³² |
| 12 | 4 | relógio do primeiro sample, uint32 em contagem de samples, com wrap em 2³² |
| 16… | 882 | 441 samples mono PCM signed 16-bit little-endian, 44.100 Hz |

O datagrama normal tem 898 bytes, abaixo dos limites comuns de MTU IPv4. UDP pode perder, duplicar ou reordenar dados; a sequência permite descartar duplicatas e quadros antigos. V1 não implementa retransmissão, criptografia, autenticação ou negociação de jitter buffer.

## Limites operacionais

A descoberta pressupõe multicast permitido na LAN; roteadores e pontos de acesso podem filtrá-lo. A captura WASAPI depende de Windows, PortAudio/sounddevice e saída compatível. O cliente iOS exige iPod touch 5 com jailbreak e iOS 9.3.5, além de build ARMv7 válido. Testes de protocolo no PC não substituem teste de loopback, multicast na LAN, reprodução ou background nos dispositivos alvo.
