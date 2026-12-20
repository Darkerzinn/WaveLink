# WaveLink 1.1.0-beta.1

Esta é uma versão beta separada da release estável 1.0.0. A versão estável permanece inalterada.

## Downloads e instalação

- **Android 4.0–16 (API 14–36):** APK `WaveLink-Android-1.1.0-beta.1.apk` nos assets do [prerelease do GitHub](https://github.com/Darkerzinn/WaveLink/releases/tag/v1.1.0-beta.1).
- **iPod touch 5 / iOS legado:** asset ARMv7 `WaveLink-iOS-1.1.0-beta.1.deb` no prerelease do GitHub; no feed Cydia, o pacote aparece como `org.wavelink.legacy_1.1.0~beta1_iphoneos-arm.deb`, na [fonte beta](https://darkerzinn.github.io/WaveLink/repo/).
- Os arquivos distribuídos estão listados em `SHA256SUMS.txt` nos assets do prerelease.

**Android exige instalação limpa:** esta beta usa um novo certificado de assinatura e não pode atualizar por cima da 1.0.0. Desinstale WaveLink 1.0.0 antes de instalar a beta; desinstalar remove os dados locais do app. O canal estável continua separado.

## O que mudou

- **iPod touch 5 / iOS legado:** interface UIKit branca com tons de cinza; o modo escuro existente continua disponível. Na orientação horizontal de referência, o ícone original aparece ao lado do título. O app permanece em tela cheia e o layout se adapta ao quadro de 568 × 320 pontos do iPod touch 5 (1136 × 640 pixels a 2×).
- **Android:** `minSdkVersion 14` (Android 4.0) e `targetSdkVersion 36` (Android 16). O cliente Java mantém tema Holo nas versões antigas, protege chamadas de API por nível do sistema e solicita `NEARBY_WIFI_DEVICES` no Android 13+ antes do acesso à rede local. As [notas oficiais do Android 16](https://developer.android.com/about/versions/16/behavior-changes-16) descrevem as proteções de rede local como opt-in nesta fase.
- **Identidade e protocolo:** mantém o ícone e a arte existentes. O protocolo WaveLink v1 e o servidor Windows não foram alterados.

## Assinatura Android

A APK beta foi assinada com um novo certificado RSA separado do certificado da 1.0.0. SHA-256 do certificado: `ffce87361a2b0bf7fe12fdd3e951b3e25daec8bc9eab5d1468d4cddf679f84df`. A chave privada é mantida fora do repositório público e não acompanha nenhum download; ela deve ser reutilizada nas próximas betas Android.

## Validação e limites

O cliente Android compilou contra a plataforma Android SDK 23 disponível, com DEX para API mínima 14 e manifesto configurado para target 36. A APK passou em `zipalign` e a verificação das assinaturas v1, v2 e v3. Os 11 testes estáticos de protocolo/metadados passaram. O pacote iOS ARMv7 declara versão `1.1.0-beta.1`, build `101` e dependência `firmware (>= 9.3)`.

Não havia aparelho físico nem emulador Android API 14/36 conectado; portanto, instalação, execução em Android 4.0/16 e áudio LAN ponta a ponta ainda precisam de teste em hardware. O pacote iOS também não foi executado em um iPod físico.
