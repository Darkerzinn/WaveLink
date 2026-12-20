# WaveLink Android — beta 1.1.0-beta.1

Cliente Android nativo em Java para o protocolo WaveLink v1. Esta beta declara suporte a Android 4.0/API 14 até Android 16/API 36. O código mantém APIs antigas para Android 4.x e verifica chamadas de plataforma introduzidas em versões recentes. O cliente não é compatível com SoundWire Server.

A interface usa widgets nativos do Android, tema Holo Light para manter suporte a API 14 e cores neutras nas versões que oferecem `colorAccent`. O ícone do app e a marca usam a arte já existente no projeto.

## Instalação beta

Baixe `WaveLink-Android-1.1.0-beta.1.apk` nos assets do [prerelease do GitHub](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.1.0-beta.1). O APK beta usa um certificado de assinatura novo, separado da versão estável 1.0.0; o Android não permite atualizar a instalação estável com essa chave. Desinstale a 1.0.0 antes de instalar a beta. A desinstalação remove os dados locais do app.

SHA-256 do certificado beta: `ffce87361a2b0bf7fe12fdd3e951b3e25daec8bc9eab5d1468d4cddf679f84df`. A chave privada fica fora do repositório e não é distribuída com a APK; use a mesma chave em futuras betas.

## Permissões de rede

A descoberta e o áudio usam UDP na rede local. A partir do Android 13/API 33, o app solicita `NEARBY_WIFI_DEVICES` antes de iniciar a conexão; nas versões anteriores não há solicitação dessa permissão em tempo de execução. As [notas oficiais do Android 16](https://developer.android.com/about/versions/16/behavior-changes-16) descrevem as proteções de rede local como opt-in nesta fase e indicam a permissão de dispositivos próximos como caminho de teste. A permissão declarada não muda o protocolo WaveLink.

## Compilação local

O ambiente usado para preparar esta beta tem Android SDK Platform 23 e Build Tools 29.0.3 instalados. Compile o Java contra a API 23 disponível, gere DEX com API mínima 14 e empacote o manifesto que declara target 36:

```sh
python3 android/tests/protocol_check.py
BUILD_DIR=artifacts/work/android-1.1.0-beta.1
OUTPUT_DIR=artifacts/beta/1.1.0-beta.1
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR/classes" "$BUILD_DIR/dex" "$OUTPUT_DIR"
javac -source 7 -target 7 -classpath /usr/lib/android-sdk/platforms/android-23/android.jar -d "$BUILD_DIR/classes" android/src/org/wavelink/client/MainActivity.java
java -cp build/tools/r8-9.6.3.jar com.android.tools.r8.D8 --lib /usr/lib/android-sdk/platforms/android-23/android.jar --min-api 14 --output "$BUILD_DIR/dex" $(find "$BUILD_DIR/classes" -name '*.class')
aapt package -f -M android/AndroidManifest.xml -S android/res -I /usr/lib/android-sdk/platforms/android-23/android.jar -F "$BUILD_DIR/base.apk"
(cd "$BUILD_DIR/dex" && zip -q -0 ../base.apk classes.dex)
zipalign -f 4 "$BUILD_DIR/base.apk" "$OUTPUT_DIR/WaveLink-Android-1.1.0-beta.1-unsigned.apk"
```

Assine o APK alinhado apenas com a chave privada beta correspondente, mantida fora do repositório. Não use uma chave diferente em versões futuras, pois isso impedirá atualizações entre betas.

## Protocolo e validação

Descoberta multicast: `239.255.74.73:49770`; inscrição e áudio: UDP/49771. Áudio PCM mono, signed 16-bit little-endian, 44,1 kHz. Os testes estáticos verificam framing e limites de SDK; eles não substituem a instalação em aparelhos reais. Esta beta foi compilada usando a plataforma Android SDK 23 disponível e tem DEX com API mínima 14; o manifesto declara target 36. Não foi executada em dispositivos físicos ou em emuladores API 14/36, e a reprodução de áudio ponta a ponta segue sem validação.