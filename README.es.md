<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Port para Windows 7 SP1 x64

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · **Español** · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-descarga-e-instalación)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**Ejecuta OpenCode Desktop 2.7.0 oficial en Windows 7 SP1 x64 — sin necesidad de Windows 10/11.**

Un port no oficial y de código abierto de [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). El código fuente original no se modifica: los binarios oficiales se parchean a nivel PE y se acompañan de un pequeño shim en C sin dependencias (`win7compat.dll`) que aporta las API y comportamientos de Windows 8+/10 que faltan en Windows 7. Todo el proceso de compilación es reproducible desde este repositorio.

![OpenCode Desktop 2.7.0 ejecutándose en Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Captura real: OpenCode Desktop 2.7.0 respondiendo a un prompt dentro de una máquina virtual Windows 7 SP1 x64.*

---

## ✨ Destacados

- **El 2.7.0 oficial, funcionando en Windows 7.** El shell de escritorio, la interfaz y el CLI del agente arrancan y funcionan en un Windows 7 SP1 x64 limpio (tras instalar los requisitos de abajo).
- **Cero cambios en el código original.** Sin recompilar ni hacer fork: a los binarios oficiales solo se les aplican reescrituras de imports y unos pocos parches RVA propios de 2.7.0; un único shim de 37 KB aporta todo lo que le falta a Windows 7.
- **Auténtico un clic.** Basta con hacer doble clic en `opencode-desktop.exe`. El shim engancha `CreateProcessW` y copia automáticamente una copia de sí mismo junto al CLI que el shell coloca en `%APPDATA%\rune-opencode.stable\cli\…`: sin scripts `.cmd` ni copias manuales.
- **Abierto y reproducible.** Todos los scripts de parcheo, el código C del shim y las herramientas de compilación/empaquetado están en este repositorio. `build.py` reproduce byte a byte la compilación publicada a partir del instalador oficial.
- **Ligero.** Funciona con renderizado por CPU (probado en una VM de VMware sin GPU); el shim no depende de CRT y la aplicación no necesita permisos de administrador.

## 📥 Descarga e instalación

Descarga los archivos desde la [última release](https://github.com/Nihility-Ming/opencode-win7/releases/latest):

| Archivo | Tamaño | Descripción |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ~199 MB | La aplicación OpenCode 2.7.0 parcheada. Extraer en `C:\OpenCode`. |
| `Win7-Runtime-Pack.zip` | ~182 MB | Requisitos de Windows 7: KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, la herramienta `Win7运行库检测与安装.exe` (código en [`port/runtime-checker`](port/runtime-checker)) y notas de instalación. |
| `SHA256SUMS.txt` | 1 KB | Sumas SHA-256 de los archivos de la release. |

### Paso 1 — Instalar los requisitos de ejecución de Windows 7

Un Windows 7 SP1 x64 limpio necesita **KB4490628** (servicing stack), **KB4474419 v3** (firma de código SHA-2), **UCRT** (KB3118401, alternativa KB2999226) y **.NET Framework 4.8**.

- **Lo más fácil:** extrae `Win7-Runtime-Pack.zip` y ejecuta `Win7运行库检测与安装.exe` como administrador → «自动安装缺失项». La herramienta comprueba cada elemento, instala los que falten en el orden correcto y continúa automáticamente tras los reinicios necesarios (interfaz en chino).
- **Manual:** instala exactamente en este orden, reiniciando donde se indica: KB4490628 → reinicio → KB4474419 v3 → reinicio → KB3118401 (o KB2999226) → .NET Framework 4.8 → reinicio. Los detalles están en `安装说明.txt` dentro del paquete.

### Paso 2 — Extraer la aplicación

Extrae `OpenCode-2.7.0-Win7-x64.zip` en `C:\` y cambia el nombre de la carpeta a `OpenCode` (quedará `C:\OpenCode\opencode-desktop.exe`). Mantén `win7compat.dll` junto a `opencode-desktop.exe`.

### Paso 3 — Doble clic en `opencode-desktop.exe`

Eso es todo. En el primer arranque, el shell Rune copia `opencode-cli.exe` a `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`; el hook `CreateProcessW` del shim copia `win7compat.dll` a su lado y el CLI arranca en modo servicio en `127.0.0.1:28894`. La interfaz se conecta y se carga el selector de modelos. Cualquier copia ausente, dañada o antigua del shim en la carpeta de staging se repara automáticamente en cada arranque.

Comprobación opcional del CLI: `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ Estado de verificación

Probado en una máquina virtual **Windows 7 SP1 x64** (VMware Workstation, renderizado CPU, sin GPU):

| Prueba | Resultado |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ Correcto (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (modo predeterminado) | ✅ Correcto — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (modo servicio del shell, puerto 28894) | ✅ Correcto — `GET /api/info` con Basic auth devuelve `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Primer arranque limpio** — borrar `%APPDATA%\rune-opencode.stable\cli` y lanzar `opencode-desktop.exe` | ✅ Correcto — se recrea la carpeta de staging, `win7compat.dll` se copia sola (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37 376 bytes), el servicio arranca y se establecen varias conexiones `ESTABLISHED` al puerto 28894 |
| `win7compat.dll` dañado / antiguo en staging | ✅ Correcto — se sobrescribe en el siguiente arranque, servicio sano |
| Interfaz del shell (`opencode-desktop.exe`) | ✅ Correcto — la ventana abre, se cargan los modelos (p. ej. *OpenCode / DeepSeek V4.1 Flash*), un prompt se ejecuta y devuelve resultado, sin «Restarting local server» |
| `Win7运行库检测与安装.exe` | ✅ Correcto — herramienta ya verificada en una VM Win7 de la misma arquitectura |

![VM de Win7 SP1 x64](docs/assets/screenshot-win7-vm.jpg)

*El mismo primer arranque dentro de la VM Windows 7 SP1 x64 (VMware Workstation).*

### ⚠️ Limitaciones conocidas

- **No se probó el chat en red dentro de nuestra VM** (la VM no tiene controlador de red ni conexión: no se ejecutaron la descarga de 147 MB del motor de navegador, el inicio de sesión OAuth ni las llamadas a API de modelos externos). Todo lo local — interfaz, lista de modelos, servicio CLI, ejecución de un prompt local — está verificado.
- **Binarios sin firma.** El parcheo invalida la firma Authenticode; el actualizador integrado muestra `updater: off` (esperado). Actualiza descargando una nueva release de este repositorio.
- **El software de seguridad** que bloquee hooks de creación de procesos / copia de archivos puede impedir el staging automático. Solución: copiar manualmente `win7compat.dll` junto a `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe`.
- **Solo Windows 7 SP1 x64 y OpenCode 2.7.0.** En Windows 8/10/11 usa la compilación oficial de OpenCode. El shim comprueba los bytes de prólogo de `ws2_32` / `kernel32` en Win7 SP1 x64 y omite el hook sin problemas si no coinciden.

## 🔧 Cómo funciona

![Arquitectura](docs/assets/architecture.svg)

1. **Parches PE estáticos** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — reescriben las tablas de imports y descriptores de carga diferida de `opencode-desktop.exe`, `opencode-desktop.dll` y `opencode-cli.exe` para dirigir todas las DLL/API exclusivas de Windows 8+/10 a `win7compat.dll`; renombran las cadenas `bcryptprimitives` a `win7compat`; redirigen los imports diferidos de `WS2_32`, `powrprof`, `comctl32` y `uiautomationcore`. Unos pocos RVA fijos son propios de 2.7.0.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, C sin dependencias, compilado con Zig 0.13 para `x86_64-windows-gnu`, sin CRT) — 105 exports que implementan las API ausentes en Windows 7: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, pseudoconsola, DPI, WinRT/COM, stubs de UIA / TaskDialog / energía, funciones de rutas, reenvíos de `ws2_32`, etc. Además, hooks en tiempo de ejecución: `ntdll!NtDeviceIoControlFile` (finalización síncrona AFD_POLL), hook inline en `ws2_32!WSARecv` (elimina `MSG_PUSH_IMMEDIATE`, que Win7 rechaza con `WSAEOPNOTSUPP`) y hook en `kernel32!CreateProcessW` para el staging automático.
3. **Flujo del primer arranque** — ver el diagrama.

![Flujo del primer arranque](docs/assets/workflow.svg)

Notas técnicas detalladas (en chino, con el historial de depuración v4/v5): [README-Win7.md](README-Win7.md).

## 🏗️ Compilar desde el código fuente

Requisitos: **Windows de 64 bits**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (solo para el shim), ~2 GB libres.

```powershell
python port/scripts/fetch_upstream.py    # descargar + verificar + extraer OpenCode 2.7.0 oficial -> _work/app270
python port/scripts/build_shim.py        # compilar port/shim/win7compat.dll con Zig
python port/scripts/build.py             # parchear -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + sumas de control
```

Guía detallada: [docs/BUILD.md](docs/BUILD.md) ([English](docs/BUILD.en.md)); código de la herramienta de requisitos: `port/runtime-checker/` (`build.cmd`).

## 📁 Estructura del repositorio

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   traducciones del README (10 idiomas)
├─ README-Win7.md                   notas de portado detalladas (chino)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        guía de compilación
│  └─ assets/                       banner, capturas, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         workflow de CI + plantillas de issues
```

Las entradas/salidas de compilación (`_work/`, `build/`, `dist/`, `原安装包/`, `*.dll` compilados) están ignoradas por git; los binarios de release se publican en GitHub Releases, no se commitean.

## 🔑 Sumas de control clave (OpenCode 2.7.0 port Win7 v5)

| Archivo | Tamaño (bytes) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276 822 528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174 029 312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37 376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

SHA-256 de `win7compat.dll`: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. Las SHA-256 de los archivos de la release están en `SHA256SUMS.txt` en la página de release.

## 📜 Licencia y descargo de responsabilidad

- **Licencia:** [MIT](LICENSE). OpenCode es © 2026 Anomaly y colaboradores; las modificaciones y herramientas del port a Windows 7 son © 2026 Nihility-Ming. La carpeta de la aplicación publicada conserva `LICENSE` y `THIRD_PARTY_NOTICES.md` originales.
- **No oficial:** port comunitario, **sin afiliación ni respaldo de Anomaly / OpenCode**. «OpenCode» y sus marcas pertenecen a sus respectivos propietarios.
- **Binarios modificados:** los binarios publicados son copias parcheadas de la release oficial OpenCode 2.7.0 Windows x64, redistribuidas bajo la licencia MIT.
- **Paquetes de Microsoft:** `Win7-Runtime-Pack.zip` contiene actualizaciones de Microsoft y .NET Framework 4.8 sin modificar, sujetos a las condiciones de licencia de Microsoft; es solo un espejo de conveniencia (también disponibles en Microsoft Update Catalog / Microsoft Download Center).
- **Sin garantía:** se ofrece «tal cual», bajo su propio riesgo. Haz una copia de seguridad antes de instalar actualizaciones del sistema.

## 🙏 Créditos

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — el proyecto original (MIT)
- [Zig](https://ziglang.org) — el compilador de C usado para el shim sin dependencias
- [pefile](https://github.com/erocarrera/pefile) — análisis/parcheo de PE en Python

---

<sub>Si este proyecto te ayuda a usar OpenCode en Windows 7, ¡considera darle una ⭐ y contar tu hardware/versión de Windows 7 en los Issues!</sub>
