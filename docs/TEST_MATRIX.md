# Matriz de testes WaveLink

“Passou” descreve somente a verificação indicada; não comprova funcionamento em iPod físico ou reprodução de áudio real.

## Verificado

| Área | Verificação | Resultado |
|---|---|---|
| Servidor | Descoberta, subscribe, cabeçalho/PCM e registro/expiração de clientes | 5 testes `unittest` passaram (`server/test_server.py`). |
| Build iOS | Configuração Theos `iphone:clang:16.5:9.0`, `ARCHS=armv7` | Pacote de dispositivo; arquitetura não é Simulator. |
| Executável | Executável dentro do `.deb` inspecionado com `file` | Mach-O ARMv7. |
| Compatibilidade declarada | `Info.plist`/controle Debian | Binário mínimo iOS 9.0; pacote exige `firmware (>= 9.3)`. |
| Pacote | Leitura do `.deb` com `dpkg-deb` | Contém `Applications/WaveLink.app`, `Info.plist` e executável. Versão `0.1.0-3+debug`, arquitetura `iphoneos-arm`. |
| Integridade do pacote | Comparação entre `ios/packages/` e `docs/repo/` | Cópias idênticas; SHA-256 `93ab4cafc74d7552a94fd6888164e25191caaf4537d2dfd1ca38bc2f5a95d89`. |
| Feed APT | Teste de `Packages.gz` e `Packages.bz2`; conferência dos hashes em `Release` | Índices comprimidos legíveis e hashes correspondentes; `Filename` aponta para o `.deb` local do feed. |
| Site | `node --check docs/assets/site.js` | Sintaxe válida. |

## Pendente

| Área | Verificação | Limite atual |
|---|---|---|
| Instalação | Instalar e abrir o beta no iPod touch 5/iOS 9.3.5 | Ainda não executado em hardware físico. |
| Rede | Descoberta multicast entre iPod e servidor na mesma LAN | Testes unitários verificam contrato/serialização, não tráfego real. |
| Áudio no Windows | Captura WASAPI loopback com dispositivo real | Não executada nesta sandbox Linux. |
| Reprodução | Áudio PCM de ponta a ponta e saída Core Audio no iPod | Não executada em hardware. |
| Background | Continuidade com tela bloqueada | Não executada em iPod real. |
| Robustez | Perda/reordenação UDP, troca de rede, multicast filtrado e ciclos de reconexão | Não coberto pelos cinco testes de host. |
| Segurança | Autenticação e criptografia do protocolo local | Não implementadas/verificadas; o protocolo beta pressupõe LAN confiável. |

A publicação do pacote não substitui os testes físicos pendentes listados acima.

## Reproduzir os testes do servidor

```sh
cd server
python3 -m unittest discover -s . -p 'test_*.py' -v
```
