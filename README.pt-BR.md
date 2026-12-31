<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Port para Windows 7 SP1 x64

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português (Brasil)** · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-download-e-instalação)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**Rode o OpenCode Desktop 2.7.0 oficial no Windows 7 SP1 x64 — sem precisar de Windows 10/11.**

Um port não oficial e de código aberto do [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). O código-fonte original não é alterado: os binários oficiais recebem patches em nível de PE e um pequeno shim em C sem dependências (`win7compat.dll`) que supre as APIs e comportamentos de Windows 8+/10 ausentes no Windows 7. Todo o build é reproduzível a partir deste repositório.

![OpenCode Desktop 2.7.0 rodando no Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Captura real: o OpenCode Desktop 2.7.0 respondendo a um prompt dentro de uma máquina virtual Windows 7 SP1 x64.*

---

## ✨ Destaques

- **O 2.7.0 oficial rodando no Windows 7.** O shell de desktop, a interface e o CLI do agente iniciam e funcionam em um Windows 7 SP1 x64 limpo (depois dos pré-requisitos abaixo).
- **Zero alterações no código original.** Sem recompilar nem fazer fork: os binários oficiais recebem reescrita de imports e alguns patches RVA específicos do 2.7.0; um único shim de 37 KB fornece tudo o que falta ao Windows 7.
- **Um clique de verdade.** Basta dar dois cliques em `opencode-desktop.exe`. O shim hooka `CreateProcessW` e copia automaticamente uma cópia de si mesmo ao lado do CLI que o shell coloca em `%APPDATA%\rune-opencode.stable\cli\…` — sem scripts `.cmd` e sem cópia manual.
- **Aberto e reproduzível.** Todos os scripts de patch, o código C do shim e as ferramentas de build/empacotamento estão neste repositório. O `build.py` reproduz byte a byte o build publicado a partir do instalador oficial.
- **Leve.** Funciona com renderização por CPU (testado em uma VM VMware sem GPU); o shim não depende de CRT e o aplicativo não precisa de privilégios de administrador.

## 📥 Download e instalação

Baixe os arquivos na [última release](https://github.com/Nihility-Ming/opencode-win7/releases/latest):

| Arquivo | Tamanho | Descrição |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ~199 MB | O aplicativo OpenCode 2.7.0 com patches. Extraia em `C:\OpenCode`. |
| `Win7-Runtime-Pack.zip` | ~182 MB | Pré-requisitos do Windows 7: KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, a ferramenta `Win7运行库检测与安装.exe` (código em [`port/runtime-checker`](port/runtime-checker)) e notas de instalação. |
| `SHA256SUMS.txt` | 1 KB | Checksums SHA-256 dos arquivos da release. |

### Passo 1 — Instalar os pré-requisitos de runtime do Windows 7

Um Windows 7 SP1 x64 limpo precisa de **KB4490628** (servicing stack), **KB4474419 v3** (assinatura de código SHA-2), **UCRT** (KB3118401, alternativa KB2999226) e **.NET Framework 4.8**.

- **Mais fácil:** extraia `Win7-Runtime-Pack.zip` e execute `Win7运行库检测与安装.exe` como administrador → «自动安装缺失项». A ferramenta verifica cada item, instala os ausentes na ordem correta e continua automaticamente após as reinicializações necessárias (interface em chinês).
- **Manual:** instale exatamente nesta ordem, reiniciando onde indicado: KB4490628 → reiniciar → KB4474419 v3 → reiniciar → KB3118401 (ou KB2999226) → .NET Framework 4.8 → reiniciar. Detalhes em `安装说明.txt` dentro do pacote.

### Passo 2 — Extrair o aplicativo

Extraia `OpenCode-2.7.0-Win7-x64.zip` em `C:\` e renomeie a pasta para `OpenCode` (ficando `C:\OpenCode\opencode-desktop.exe`). Mantenha `win7compat.dll` ao lado de `opencode-desktop.exe`.

### Passo 3 — Dois cliques em `opencode-desktop.exe`

É só isso. Na primeira execução, o shell Rune copia `opencode-cli.exe` para `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`; o hook `CreateProcessW` do shim copia `win7compat.dll` ao lado e o CLI inicia em modo serviço em `127.0.0.1:28894`. A interface conecta e o seletor de modelos carrega. Cópias ausentes, corrompidas ou antigas do shim na pasta de staging são reparadas automaticamente a cada inicialização.

Verificação opcional do CLI: `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ Status de verificação

Testado em uma máquina virtual **Windows 7 SP1 x64** (VMware Workstation, renderização por CPU, sem GPU):

| Teste | Resultado |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ Passou (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (modo padrão) | ✅ Passou — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (modo serviço usado pelo shell, porta 28894) | ✅ Passou — `GET /api/info` com Basic auth retorna `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Primeira execução limpa** — apagar `%APPDATA%\rune-opencode.stable\cli` e abrir `opencode-desktop.exe` | ✅ Passou — pasta de staging recriada, `win7compat.dll` copiado automaticamente (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37.376 bytes), serviço inicia, várias conexões `ESTABLISHED` na porta 28894 |
| `win7compat.dll` corrompido / antigo no staging | ✅ Passou — sobrescrito na próxima inicialização, serviço saudável |
| Interface do shell (`opencode-desktop.exe`) | ✅ Passou — janela abre, modelos carregam (ex.: *OpenCode / DeepSeek V4.1 Flash*), prompt executa e retorna resultado, sem “Restarting local server” |
| `Win7运行库检测与安装.exe` | ✅ Passou — ferramenta já validada em uma VM Win7 da mesma arquitetura |

![VM Windows 7 SP1 x64](docs/assets/screenshot-win7-vm.jpg)

*A mesma primeira execução dentro da VM Windows 7 SP1 x64 (VMware Workstation).*

### ⚠️ Limitações conhecidas

- **O chat em rede não foi testado na nossa VM** (a VM não tem driver de rede / conexão: download de 147 MB do motor de navegador, login OAuth e chamadas a APIs de modelos externos não foram executados). Tudo que é local — interface, lista de modelos, serviço CLI, execução de prompt local — está verificado.
- **Binários sem assinatura.** O patch invalida a assinatura Authenticode; o atualizador integrado mostra `updater: off` (esperado). Atualize baixando uma nova release deste repositório.
- **Softwares de segurança** que bloqueiam hooks de criação de processo / cópia de arquivo podem impedir o staging automático. Alternativa: copie manualmente `win7compat.dll` para junto de `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe`.
- **Somente Windows 7 SP1 x64 e OpenCode 2.7.0.** No Windows 8/10/11 use o build oficial do OpenCode. O shim verifica os bytes de prólogo de `ws2_32` / `kernel32` no Win7 SP1 x64 e ignora o hook com segurança se não corresponderem.

## 🔧 Como funciona

![Arquitetura](docs/assets/architecture.svg)

1. **Patches PE estáticos** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — reescrevem tabelas de imports e descritores de delay-load de `opencode-desktop.exe`, `opencode-desktop.dll` e `opencode-cli.exe` para direcionar todas as DLLs/APIs exclusivas de Windows 8+/10 ao `win7compat.dll`; renomeiam as strings `bcryptprimitives` para `win7compat`; redirecionam os imports diferidos `WS2_32`, `powrprof`, `comctl32` e `uiautomationcore`. Alguns RVAs fixos são específicos do 2.7.0.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, C sem dependências, compilado com Zig 0.13 para `x86_64-windows-gnu`, sem CRT) — 105 exports implementando as APIs ausentes no Windows 7: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, pseudoconsolo, DPI, WinRT/COM, stubs de UIA / TaskDialog / energia, funções de caminho, forwards de `ws2_32` etc. Além disso, hooks em runtime: `ntdll!NtDeviceIoControlFile` (conclusão síncrona AFD_POLL), hook inline em `ws2_32!WSARecv` (remove `MSG_PUSH_IMMEDIATE`, rejeitado pelo Win7 com `WSAEOPNOTSUPP`) e hook em `kernel32!CreateProcessW` para o staging automático.
3. **Fluxo da primeira execução** — veja o diagrama.

![Fluxo da primeira execução](docs/assets/workflow.svg)

Notas técnicas detalhadas (em chinês, com o histórico de depuração v4/v5): [README-Win7.md](README-Win7.md).

## 🏗️ Compilar do código-fonte

Requisitos: **Windows 64 bits**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (apenas para o shim), ~2 GB livres.

```powershell
python port/scripts/fetch_upstream.py    # baixar + verificar + extrair OpenCode 2.7.0 oficial -> _work/app270
python port/scripts/build_shim.py        # compilar port/shim/win7compat.dll com Zig
python port/scripts/build.py             # aplicar patches -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + checksums
```

Guia detalhado: [docs/BUILD.md](docs/BUILD.md) ([English](docs/BUILD.en.md)); código da ferramenta de pré-requisitos: `port/runtime-checker/` (`build.cmd`).

## 📁 Estrutura do repositório

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   traduções do README (10 idiomas)
├─ README-Win7.md                   notas de port detalhadas (chinês)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        guia de compilação
│  └─ assets/                       banner, capturas, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         workflow de CI + templates de issues
```

Entradas/saídas de build (`_work/`, `build/`, `dist/`, `原安装包/`, `*.dll` compilados) são ignoradas pelo git; os binários da release ficam nas GitHub Releases, não são commitados.

## 🔑 Checksums principais (OpenCode 2.7.0 port Win7 v5)

| Arquivo | Tamanho (bytes) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276.822.528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174.029.312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37.376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

SHA-256 do `win7compat.dll`: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. Os SHA-256 dos arquivos da release estão em `SHA256SUMS.txt` na página da release.

## 📜 Licença e aviso legal

- **Licença:** [MIT](LICENSE). OpenCode é © 2026 Anomaly e colaboradores; as modificações e ferramentas do port para Windows 7 são © 2026 Nihility-Ming. A pasta do aplicativo publicado mantém o `LICENSE` e o `THIRD_PARTY_NOTICES.md` originais.
- **Não oficial:** port da comunidade, **sem afiliação ou endosso da Anomaly / OpenCode**. “OpenCode” e suas marcas pertencem aos respectivos donos.
- **Binários modificados:** os binários da release são cópias com patch da release oficial OpenCode 2.7.0 Windows x64, redistribuídas sob a licença MIT.
- **Pacotes da Microsoft:** `Win7-Runtime-Pack.zip` contém atualizações da Microsoft e .NET Framework 4.8 sem modificação, sujeitos aos termos de licença da Microsoft; é apenas um espelho de conveniência (também disponíveis no Microsoft Update Catalog / Microsoft Download Center).
- **Sem garantia:** fornecido “como está”, use por sua conta e risco. Faça backup antes de instalar atualizações do sistema.

## 🙏 Créditos

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — o projeto original (MIT)
- [Zig](https://ziglang.org) — o compilador C usado no shim sem dependências
- [pefile](https://github.com/erocarrera/pefile) — parsing/patch de PE em Python

---

<sub>Se este projeto te ajudou a rodar o OpenCode no Windows 7, considere dar uma ⭐ — e conte seu hardware/versão do Windows 7 nas Issues.</sub>
