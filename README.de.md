<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 Port

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Deutsch** · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-download--installation)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**OpenCode Desktop 2.7.0 (offiziell) unter Windows 7 SP1 x64 ausführen — ganz ohne Windows 10/11.**

Ein inoffizieller, quelloffener Port von [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). Der Upstream-Quellcode bleibt unverändert: Die offiziellen Binärdateien werden auf PE-Ebene gepatcht und mit einem kleinen, freistehenden C-Shim (`win7compat.dll`) ergänzt, der die unter Windows 7 fehlenden Windows-8+/10-APIs und Laufzeitverhalten nachliefert. Der gesamte Build ist aus diesem Repository reproduzierbar.

![OpenCode Desktop 2.7.0 unter Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Echter Screenshot: OpenCode Desktop 2.7.0 beantwortet einen Prompt in einer Windows-7-SP1-x64-VM.*

---

## ✨ Highlights

- **Offizielles 2.7.0 läuft unter Windows 7.** Desktop-Shell, UI und Agent-CLI starten und funktionieren auf einem sauberen Windows 7 SP1 x64 (nach den unten genannten Laufzeit-Voraussetzungen).
- **Null Änderungen am Upstream-Quellcode.** Kein Neubauen, kein Fork: Die offiziellen Release-Binärdateien erhalten nur Import-Rewrites und wenige 2.7.0-spezifische RVA-Patches; alles, was Windows 7 fehlt, liefert ein einzelner 37-KB-Shim.
- **Wirklich Ein-Klick.** Einfach `opencode-desktop.exe` doppelklicken. Der Shim hookt `CreateProcessW` und kopiert sich automatisch neben die CLI, die die Shell unter `%APPDATA%\rune-opencode.stable\cli\…` ablegt — keine `.cmd`-Skripte, kein manuelles Kopieren.
- **Offen und reproduzierbar.** Alle Patch-Skripte, der C-Quellcode des Shims und die Build-/Packaging-Werkzeuge liegen in diesem Repository. `build.py` reproduziert den Release-Build byte-genau aus dem offiziellen Installer.
- **Leichtgewichtig.** Läuft mit CPU-Rendering (in einer VMware-VM ohne GPU getestet); der Shim braucht keine CRT und die App keine Admin-Rechte.

## 📥 Download & Installation

Assets aus dem [neuesten Release](https://github.com/Nihility-Ming/opencode-win7/releases/latest) herunterladen:

| Asset | Größe | Beschreibung |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ca. 199 MB | Die gepatchte OpenCode-2.7.0-App. Nach `C:\OpenCode` entpacken. |
| `Win7-Runtime-Pack.zip` | ca. 182 MB | Windows-7-Voraussetzungen: KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, das Tool `Win7运行库检测与安装.exe` (Quellcode: [`port/runtime-checker`](port/runtime-checker)) sowie Installationshinweise. |
| `SHA256SUMS.txt` | 1 KB | SHA-256-Prüfsummen der Release-Assets. |

### Schritt 1 — Windows-7-Laufzeitvoraussetzungen installieren

Ein frisches Windows 7 SP1 x64 benötigt **KB4490628** (Servicing Stack), **KB4474419 v3** (SHA-2-Codesignatur), **UCRT** (KB3118401, ersatzweise KB2999226) und **.NET Framework 4.8**.

- **Am einfachsten:** `Win7-Runtime-Pack.zip` entpacken und `Win7运行库检测与安装.exe` als Administrator starten → „自动安装缺失项“. Das Tool prüft alle Punkte, installiert fehlende in der richtigen Reihenfolge und setzt nach den nötigen Neustarts automatisch fort (Oberfläche auf Chinesisch).
- **Manuell:** exakt in dieser Reihenfolge installieren und an den markierten Stellen neu starten: KB4490628 → Neustart → KB4474419 v3 → Neustart → KB3118401 (oder KB2999226) → .NET Framework 4.8 → Neustart. Details stehen in `安装说明.txt` im Paket.

### Schritt 2 — App entpacken

`OpenCode-2.7.0-Win7-x64.zip` nach `C:\` entpacken und den Ordner in `OpenCode` umbenennen (also `C:\OpenCode\opencode-desktop.exe`). `win7compat.dll` muss neben `opencode-desktop.exe` liegen.

### Schritt 3 — `opencode-desktop.exe` doppelklicken

Das war's. Beim ersten Start kopiert die Rune-Shell `opencode-cli.exe` nach `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`; der `CreateProcessW`-Hook des Shims kopiert `win7compat.dll` daneben, und die CLI startet im Service-Modus auf `127.0.0.1:28894`. Die UI verbindet sich, die Modellauswahl lädt. Fehlende, beschädigte oder veraltete Shim-Kopien im Staging-Ordner werden bei jedem Start automatisch repariert.

Optionale CLI-Prüfung: `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ Verifikationsstatus

Getestet in einer **Windows 7 SP1 x64**-VM (VMware Workstation, CPU-Rendering, keine GPU):

| Test | Ergebnis |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ Bestanden (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (Standardmodus) | ✅ Bestanden — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (Service-Modus der Desktop-Shell, Port 28894) | ✅ Bestanden — `GET /api/info` mit Basic-Auth liefert `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Erster Start** — `%APPDATA%\rune-opencode.stable\cli` löschen, dann `opencode-desktop.exe` starten | ✅ Bestanden — Staging-Ordner neu angelegt, `win7compat.dll` automatisch kopiert (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37.376 Bytes), Dienst startet, mehrere `ESTABLISHED`-Verbindungen zu Port 28894 |
| Beschädigte / alte `win7compat.dll` im Staging-Ordner | ✅ Bestanden — beim nächsten Start überschrieben, Dienst gesund |
| Desktop-Shell-UI (`opencode-desktop.exe`) | ✅ Bestanden — Fenster öffnet, Modellliste lädt (z. B. *OpenCode / DeepSeek V4.1 Flash*), Prompt läuft durch, kein „Restarting local server“ |
| `Win7运行库检测与安装.exe` | ✅ Bestanden — dasselbe Tool wurde zuvor in einer Win7-VM derselben Architektur geprüft |

![Win7 SP1 x64 VM](docs/assets/screenshot-win7-vm.jpg)

*Derselbe Erststart in der Windows-7-SP1-x64-VM (VMware Workstation).*

### ⚠️ Bekannte Einschränkungen

- **Chat über Netzwerk wurde in unserer VM nicht getestet** (die VM hat keinen NIC-Treiber / kein Netzwerk; Browser-Engine-Download von 147 MB, OAuth-Login und externe Modell-API-Aufrufe wurden nicht ausgeführt). Alle lokalen Funktionen — UI, Modellliste, CLI-Dienst, lokaler Prompt-Lauf — sind verifiziert.
- **Unsignierte Binärdateien.** Durch das Patchen wird die Authenticode-Signatur ungültig; der eingebaute Updater meldet `updater: off` (erwartet). Updates kommen als neues Release aus diesem Repository.
- **Sicherheitssoftware**, die Hooks für Prozesserstellung/Dateikopieren blockiert, kann das automatische Staging verhindern. Notlösung: `win7compat.dll` aus dem Installationsordner manuell neben `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` kopieren.
- **Nur Windows 7 SP1 x64 und nur OpenCode 2.7.0.** Unter Windows 8/10/11 bitte den offiziellen OpenCode-Build verwenden. Der Shim prüft die Prolog-Bytes von `ws2_32` / `kernel32` auf Win7 SP1 x64 und überspringt einen Hook andernfalls sauber.

## 🔧 Funktionsweise

![Architektur](docs/assets/architecture.svg)

1. **Statische PE-Patches** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — schreiben die Importtabellen und Delay-Load-Deskriptoren von `opencode-desktop.exe`, `opencode-desktop.dll` und `opencode-cli.exe` um, sodass alle Windows-8+/10-only-DLLs/APIs auf `win7compat.dll` zeigen; benennen die `bcryptprimitives`-Strings in `win7compat` um; lenken die Delay-Imports von `WS2_32`, `powrprof`, `comctl32` und `uiautomationcore` um. Einige feste RVAs gelten nur für 2.7.0.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, freistehendes C, mit Zig 0.13 für `x86_64-windows-gnu` gebaut, ohne CRT) — 105 Exporte für die unter Windows 7 fehlenden APIs: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, Pseudokonsole, DPI, WinRT/COM, UIA-/TaskDialog-/Power-Stubs, Pfadfunktionen, `ws2_32`-Forwards u. a. Dazu Laufzeit-Hooks: `ntdll!NtDeviceIoControlFile` (AFD_POLL-Synchronabschluss), ein `ws2_32!WSARecv`-Inline-Hook (entfernt `MSG_PUSH_IMMEDIATE`, das Win7 mit `WSAEOPNOTSUPP` ablehnt) und der `kernel32!CreateProcessW`-Hook fürs automatische Staging.
3. **Ablauf beim ersten Start** — siehe Diagramm.

![Ablauf beim ersten Start](docs/assets/workflow.svg)

Ausführlichere technische Notizen (Chinesisch, inkl. v4/v5-Debug-Historie): [README-Win7.md](README-Win7.md).

## 🏗️ Aus dem Quellcode bauen

Voraussetzungen: **64-Bit-Windows**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (nur für den Shim), ca. 2 GB freier Speicher.

```powershell
python port/scripts/fetch_upstream.py    # offizielles OpenCode 2.7.0 laden + prüfen + entpacken -> _work/app270
python port/scripts/build_shim.py        # port/shim/win7compat.dll mit Zig bauen
python port/scripts/build.py             # patchen -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + Prüfsummen
```

Detaillierte Anleitung: [docs/BUILD.md](docs/BUILD.md) ([English](docs/BUILD.en.md)); Quellcode des Runtime-Checkers: `port/runtime-checker/` (`build.cmd`).

## 📁 Repository-Struktur

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   README-Übersetzungen (10 Sprachen)
├─ README-Win7.md                   ausführliche Porting-Notizen (Chinesisch)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        Build-Anleitung
│  └─ assets/                       Banner, Screenshots, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI-Workflow + Issue-Vorlagen
```

Build-Ein-/Ausgaben (`_work/`, `build/`, `dist/`, `原安装包/`, kompilierte `*.dll`) sind in `.gitignore`; Release-Binärdateien werden als GitHub-Release-Assets verteilt und nicht committet.

## 🔑 Wichtige Prüfsummen (OpenCode 2.7.0 Win7 Port v5)

| Datei | Größe (Bytes) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276.822.528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174.029.312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37.376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. Die SHA-256-Werte der Release-Assets stehen in `SHA256SUMS.txt` auf der Release-Seite.

## 📜 Lizenz & Haftungsausschluss

- **Lizenz:** [MIT](LICENSE). OpenCode ist © 2026 Anomaly und Mitwirkende; die Windows-7-Port-Änderungen und Werkzeuge sind © 2026 Nihility-Ming. Im Release-App-Ordner bleiben die ursprüngliche `LICENSE` und `THIRD_PARTY_NOTICES.md` erhalten.
- **Inoffiziell:** Community-Port, **nicht mit Anomaly / OpenCode verbunden und nicht von ihnen unterstützt**. „OpenCode“ und zugehörige Marken gehören ihren jeweiligen Inhabern.
- **Modifizierte Binärdateien:** Die Release-Binärdateien sind gepatchte Kopien des offiziellen OpenCode-2.7.0-Windows-x64-Release und werden unter der MIT-Lizenz weiterverbreitet.
- **Microsoft-Pakete:** `Win7-Runtime-Pack.zip` enthält unveränderte Microsoft-Updates und .NET Framework 4.8, die Microsofts eigenen Lizenzbedingungen unterliegen; das Paket ist nur ein praktischer Mirror (auch über Microsoft Update Catalog / Microsoft Download Center erhältlich).
- **Keine Gewährleistung:** Bereitstellung „wie besehen“, Nutzung auf eigenes Risiko. Vor Systemupdates ein Backup anlegen.

## 🙏 Danksagungen

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — das Upstream-Projekt (MIT)
- [Zig](https://ziglang.org) — der C-Compiler für den freistehenden Shim
- [pefile](https://github.com/erocarrera/pefile) — PE-Parsing/Patching in Python

---

<sub>Wenn dir dieses Projekt hilft, OpenCode unter Windows 7 zu nutzen, freuen wir uns über einen ⭐ — und über Hardware-/Windows-7-Build-Infos in den Issues.</sub>
