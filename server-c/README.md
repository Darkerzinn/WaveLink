# WaveLink PC — servidor nativo em C 1.0.0

Aplicativo Win32 x64 para transmitir o áudio de uma saída do Windows aos clientes WaveLink para iOS legado e Android. A captura usa WASAPI loopback em modo compartilhado; o áudio é convertido para mono PCM assinado de 16 bits, 44.100 Hz, e enviado por UDP usando o protocolo WaveLink v1.

> **Validação:** o executável é um PE Windows x64 e o módulo de protocolo passou testes automatizados. A captura em um PC Windows físico e a interoperabilidade/reprodução audível em iPod ou Android ainda não foram verificadas nesses equipamentos.

## Uso

1. Abra `WaveLinkServerC-x64.exe` em um PC Windows x64.
2. Selecione **Padrão do Windows** ou uma saída ativa, informe o nome que aparecerá nos clientes e clique em **Iniciar transmissão**.
3. O app responde às consultas de descoberta e envia áudio aos clientes inscritos na mesma rede local. O dispositivo de saída precisa estar ativo e, para ouvir conteúdo, reproduzindo áudio.
4. **Minimizar para bandeja** ou minimizar a janela oculta a interface sem parar a captura. Clique duas vezes no ícone para restaurar; clique com o botão direito para escolher **Abrir WaveLink** ou **Sair**. Fechar a janela também a oculta na bandeja.

A descoberta usa multicast IPv4 `239.255.74.73:49770`; controle/inscrição e áudio usam UDP/49771. O firewall do Windows pode pedir autorização para tráfego em rede privada. O app não altera regras do firewall. O PC e o cliente precisam estar na mesma LAN, e a rede deve permitir multicast.

## Build e testes

O script `build.sh` requer `x86_64-w64-mingw32-gcc` e `x86_64-w64-mingw32-objdump`. Por padrão, gera o executável em `dist/WaveLinkServerC-x64.exe` e um self-test de protocolo em `build/test_protocol.exe`. Para construir:

```sh
./build.sh
```

O teste portável também pode ser compilado e executado com GCC nativo:

```sh
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc \
  src/wavelink_protocol.c tests/test_protocol.c -o build/test_protocol
./build/test_protocol
```

O build inclui o runtime C do MinGW estaticamente; as APIs de áudio, rede, janela e Shell são fornecidas pelo próprio Windows. Não há runtime Python.

## Compatibilidade e limites

O formato do endpoint WASAPI é lido com `GetMixFormat`. São aceitos PCM inteiro e IEEE float em formatos comuns; os canais são reduzidos a mono e reamostrados por interpolação linear para 44,1 kHz. A captura real depende de dispositivo de renderização ativo e de permissões/regras de rede adequadas.

A versão mantém os campos do protocolo WaveLink v1 descritos em [`../docs/PROTOCOL.md`](../docs/PROTOCOL.md). Os testes verificam consulta, resposta de descoberta, inscrição e bytes do pacote de áudio; não substituem o teste de áudio ao vivo entre um PC Windows e o iPod/Android.

Fontes oficiais Microsoft usadas para a implementação: [`IMPLEMENTATION_REFERENCES.md`](IMPLEMENTATION_REFERENCES.md).
