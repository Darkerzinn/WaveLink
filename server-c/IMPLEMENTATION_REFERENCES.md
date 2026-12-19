# Referências de implementação — Windows C

Fontes oficiais Microsoft Learn consultadas para a implementação WASAPI e do ícone da área de notificação.

## WASAPI loopback

- [Loopback Recording](https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording) — captura do endpoint de renderização em modo compartilhado com `AUDCLNT_STREAMFLAGS_LOOPBACK`; event-driven loopback tem ressalva de compatibilidade antes do Windows 10 versão 1703.
- [Capturing a Stream](https://learn.microsoft.com/en-us/windows/win32/coreaudio/capturing-a-stream) — sequência de `IAudioClient`, `IAudioCaptureClient`, drenagem de pacotes por `GetNextPacketSize`/`GetBuffer` e liberação com `ReleaseBuffer`.
- [IAudioClient::GetMixFormat](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getmixformat) — formato retornado pode ser `WAVEFORMATEXTENSIBLE`; a memória do formato deve ser liberada com `CoTaskMemFree`.
- [AUDCLNT_STREAMFLAGS constants](https://learn.microsoft.com/en-us/windows/win32/coreaudio/audclnt-streamflags-xxx-constants) — significado e condições de uso das flags WASAPI, incluindo loopback.
- [IAudioCaptureClient::GetBuffer](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudiocaptureclient-getbuffer) e [ReleaseBuffer](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudiocaptureclient-releasebuffer) — validade dos buffers, flags de silêncio e liberação do número exato de frames.
- [CoInitializeEx](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-coinitializeex) — modelo de apartment COM e balanceamento de cada inicialização bem-sucedida.

## Bandeja do sistema

- [Notifications and the Notification Area](https://learn.microsoft.com/en-us/windows/win32/shell/notification-area) — adicionar/alterar/remover o ícone, versão 4, callbacks, menus e interação com a janela.
- [NOTIFYICONDATAW](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/ns-shellapi-notifyicondataw) — campos e flags da estrutura do ícone.
- [Shell_NotifyIconW](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shell_notifyiconw) — API da Shell usada para operar o ícone.

A versão C usa o loopback shared-mode sem assumir que o modo de eventos está disponível em sistemas antigos. O formato do dispositivo é inspecionado antes de converter amostras; o encerramento para a captura e remove o ícone da bandeja.
