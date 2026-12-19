# WaveLink Android 1.0.0

Cliente Android nativo em Java, sem Gradle nem bibliotecas externas. Requer Android 6.0/API 23 ou superior. Oferece descoberta multicast, endereço IP/porta manual, controles de conexão, configurações de aparência e reprodução de PCM mono. O protocolo é o WaveLink v1; não é compatível com SoundWire Server.

## Build local

A partir da raiz do repositório, com Android SDK Build Tools e JDK instalados:

```sh
python3 android/tests/protocol_check.py
mkdir -p android/.build/classes android/.build/dex
javac -source 8 -target 8 \
  -classpath /usr/lib/android-sdk/platforms/android-23/android.jar \
  -d android/.build/classes \
  android/src/org/wavelink/client/MainActivity.java
java -cp build/tools/r8-9.6.3.jar com.android.tools.r8.D8 \
  --lib /usr/lib/android-sdk/platforms/android-23/android.jar \
  --min-api 23 --output android/.build/dex \
  $(find android/.build/classes -name '*.class')
aapt package -f -M android/AndroidManifest.xml -S android/res \
  -I /usr/lib/android-sdk/platforms/android-23/android.jar \
  -F android/.build/base.apk
(cd android/.build/dex && zip -q -0 ../base.apk classes.dex)
zipalign -f 4 android/.build/base.apk android/.build/WaveLink-Android-1.0.0-unsigned.apk
```

A assinatura é uma etapa de release separada. O APK 1.0.0 preparado para distribuição está assinado e foi verificado com `apksigner` (esquemas v1/v2/v3) e `zipalign`. A chave privada não faz parte do repositório nem dos arquivos públicos; para uma build própria, assine com uma chave sob seu controle. A arte do ícone é derivada do `design/CydiaIcon.png` original.

## Limites de validação

Os testes estáticos verificam o contrato do protocolo; não substituem instalação em telefone nem reprodução de áudio em rede. O cliente usa o socket local para descoberta e recepção. Se multicast estiver bloqueado, o IP manual configurado é tentado depois da busca — ou imediatamente quando a descoberta automática está desativada. Não há buffer de jitter, retransmissão, criptografia, autenticação, execução em segundo plano ou reconexão automática.

## Referências oficiais do toolchain

- [Android Developers — D8](https://developer.android.com/tools/d8) — uso do dexer D8.
- [Repositório oficial R8/D8](https://r8.googlesource.com/r8) — código e releases do toolchain.
- [Metadados Maven oficiais do R8](https://dl.google.com/dl/android/maven2/com/android/tools/r8/maven-metadata.xml) — catálogo de versões consultado; esta preparação usou R8/D8 9.6.3.
