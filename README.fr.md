<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Portage Windows 7 SP1 x64

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · **Français** · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-téléchargement--installation)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**Faire tourner le OpenCode Desktop 2.7.0 officiel sous Windows 7 SP1 x64 — sans Windows 10/11.**

Un portage non officiel et open source d'[OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). Le code source amont n'est pas modifié : les binaires officiels sont patchés au niveau PE et accompagnés d'un petit shim C autonome (`win7compat.dll`) qui fournit les API et comportements Windows 8+/10 absents de Windows 7. Tout le build est reproductible depuis ce dépôt.

![OpenCode Desktop 2.7.0 sous Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Vraie capture : OpenCode Desktop 2.7.0 répond à une invite dans une machine virtuelle Windows 7 SP1 x64.*

---

## ✨ Points forts

- **Le 2.7.0 officiel, sous Windows 7.** Le shell de bureau, l'interface et le CLI agent démarrent et fonctionnent sur un Windows 7 SP1 x64 propre (après les prérequis ci-dessous).
- **Zéro modification du code amont.** Pas de recompilation ni de fork : les binaires officiels reçoivent des réécritures d'imports et quelques patchs RVA propres à 2.7.0 ; un seul shim de 37 Ko fournit tout ce qui manque à Windows 7.
- **Vraiment en un clic.** Double-cliquez `opencode-desktop.exe`. Le shim hooke `CreateProcessW` et copie automatiquement une copie de lui-même à côté du CLI que le shell place dans `%APPDATA%\rune-opencode.stable\cli\…` — aucun script `.cmd`, aucune copie manuelle.
- **Ouvert et reproductible.** Tous les scripts de patch, le source C du shim et l'outillage de build/packaging sont dans ce dépôt. `build.py` reproduit le build publié octet pour octet depuis l'installateur officiel.
- **Léger.** Fonctionne en rendu CPU (testé dans une VM VMware sans GPU) ; le shim n'a pas besoin de CRT et l'application n'a pas besoin de droits administrateur.

## 📥 Téléchargement & installation

Récupérez les fichiers depuis la [dernière release](https://github.com/Nihility-Ming/opencode-win7/releases/latest) :

| Fichier | Taille | Description |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ~199 Mo | L'application OpenCode 2.7.0 patchée. À extraire dans `C:\OpenCode`. |
| `Win7-Runtime-Pack.zip` | ~182 Mo | Prérequis Windows 7 : KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, l'outil `Win7运行库检测与安装.exe` (source : [`port/runtime-checker`](port/runtime-checker)) et les notes d'installation. |
| `SHA256SUMS.txt` | 1 Ko | Sommes SHA-256 des fichiers de la release. |

### Étape 1 — Installer les prérequis d'exécution Windows 7

Un Windows 7 SP1 x64 propre a besoin de **KB4490628** (servicing stack), **KB4474419 v3** (signature de code SHA-2), **UCRT** (KB3118401, secours KB2999226) et **.NET Framework 4.8**.

- **Le plus simple :** extrayez `Win7-Runtime-Pack.zip`, lancez `Win7运行库检测与安装.exe` en administrateur → « 自动安装缺失项 ». L'outil vérifie chaque élément, installe les manquants dans le bon ordre et reprend automatiquement après les redémarrages nécessaires (interface en chinois).
- **Manuel :** installez exactement dans cet ordre, en redémarrant aux étapes indiquées : KB4490628 → redémarrage → KB4474419 v3 → redémarrage → KB3118401 (ou KB2999226) → .NET Framework 4.8 → redémarrage. Détails dans `安装说明.txt` du pack.

### Étape 2 — Extraire l'application

Extrayez `OpenCode-2.7.0-Win7-x64.zip` dans `C:\` et renommez le dossier en `OpenCode` (soit `C:\OpenCode\opencode-desktop.exe`). Gardez `win7compat.dll` à côté de `opencode-desktop.exe`.

### Étape 3 — Double-cliquer sur `opencode-desktop.exe`

C'est tout. Au premier lancement, le shell Rune copie `opencode-cli.exe` dans `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\` ; le hook `CreateProcessW` du shim copie `win7compat.dll` juste à côté et le CLI démarre en mode service sur `127.0.0.1:28894`. L'interface se connecte et le sélecteur de modèles se charge. Toute copie absente, corrompue ou ancienne du shim dans le dossier de staging est réparée automatiquement à chaque lancement.

Vérification CLI facultative : `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ État de vérification

Testé dans une machine virtuelle **Windows 7 SP1 x64** (VMware Workstation, rendu CPU, sans GPU) :

| Test | Résultat |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ OK (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (mode par défaut) | ✅ OK — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (mode service du shell, port 28894) | ✅ OK — `GET /api/info` avec Basic auth renvoie `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Premier lancement** — supprimer `%APPDATA%\rune-opencode.stable\cli`, puis lancer `opencode-desktop.exe` | ✅ OK — dossier de staging recréé, `win7compat.dll` copié automatiquement (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37 376 octets), service démarré, plusieurs connexions `ESTABLISHED` vers le port 28894 |
| `win7compat.dll` corrompu / ancien dans le staging | ✅ OK — écrasé au lancement suivant, service sain |
| Interface du shell (`opencode-desktop.exe`) | ✅ OK — fenêtre ouverte, modèles chargés (ex. *OpenCode / DeepSeek V4.1 Flash*), invite exécutée avec résultat, pas de « Restarting local server » |
| `Win7运行库检测与安装.exe` | ✅ OK — même outil déjà validé sur une VM Win7 de même architecture |

![VM Win7 SP1 x64](docs/assets/screenshot-win7-vm.jpg)

*Le même premier lancement dans la VM Windows 7 SP1 x64 (VMware Workstation).*

### ⚠️ Limites connues

- **Le chat en réseau n'a pas été testé dans notre VM** (pas de pilote réseau / pas de connexion : téléchargement du moteur navigateur de 147 Mo, connexion OAuth et appels d'API de modèles externes non exécutés). Toutes les fonctions locales — interface, liste de modèles, service CLI, exécution d'une invite locale — sont vérifiées.
- **Binaires non signés.** Le patch invalide la signature Authenticode ; le mises à jour intégrées affichent `updater: off` (normal). Mettez à jour via une nouvelle release de ce dépôt.
- **Les logiciels de sécurité** qui bloquent les hooks de création de processus / copie de fichiers peuvent empêcher le staging automatique. Solution : copier manuellement `win7compat.dll` à côté de `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe`.
- **Windows 7 SP1 x64 et OpenCode 2.7.0 uniquement.** Sous Windows 8/10/11, utilisez le build officiel d'OpenCode. Le shim vérifie les octets de prologue de `ws2_32` / `kernel32` sur Win7 SP1 x64 et ignore proprement un hook en cas de non-correspondance.

## 🔧 Fonctionnement

![Architecture](docs/assets/architecture.svg)

1. **Patchs PE statiques** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — réécrivent les tables d'imports et descripteurs de chargement différé de `opencode-desktop.exe`, `opencode-desktop.dll` et `opencode-cli.exe` pour rediriger toutes les DLL/API Windows 8+/10 vers `win7compat.dll` ; renomment les chaînes `bcryptprimitives` en `win7compat` ; redirigent les imports différés `WS2_32`, `powrprof`, `comctl32` et `uiautomationcore`. Quelques RVA fixes sont propres à 2.7.0.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, C autonome, compilé avec Zig 0.13 pour `x86_64-windows-gnu`, sans CRT) — 105 exports implémentant les API absentes de Windows 7 : `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, pseudo-console, DPI, WinRT/COM, stubs UIA / TaskDialog / alimentation, fonctions de chemin, transferts `ws2_32`, etc. Plus des hooks d'exécution : `ntdll!NtDeviceIoControlFile` (complétion synchrone AFD_POLL), hook inline `ws2_32!WSARecv` (retire `MSG_PUSH_IMMEDIATE`, rejeté par Win7 avec `WSAEOPNOTSUPP`) et hook `kernel32!CreateProcessW` pour le staging automatique.
3. **Flux du premier lancement** — voir le schéma ci-dessous.

![Flux du premier lancement](docs/assets/workflow.svg)

Notes techniques détaillées (en chinois, avec l'historique de débogage v4/v5) : [README-Win7.md](README-Win7.md).

## 🏗️ Compiler depuis les sources

Prérequis : **Windows 64 bits**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (pour le shim seulement), ~2 Go d'espace libre.

```powershell
python port/scripts/fetch_upstream.py    # télécharger + vérifier + extraire OpenCode 2.7.0 officiel -> _work/app270
python port/scripts/build_shim.py        # compiler port/shim/win7compat.dll avec Zig
python port/scripts/build.py             # patcher -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + sommes de contrôle
```

Guide détaillé : [docs/BUILD.md](docs/BUILD.md) ([English](docs/BUILD.en.md)) ; source de l'outil de vérification des prérequis : `port/runtime-checker/` (`build.cmd`).

## 📁 Structure du dépôt

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   traductions du README (10 langues)
├─ README-Win7.md                   notes de portage détaillées (chinois)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        guide de compilation
│  └─ assets/                       bannière, captures, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         workflow CI + modèles d'issues
```

Les entrées/sorties de build (`_work/`, `build/`, `dist/`, `原安装包/`, `*.dll` compilés) sont ignorées par git ; les binaires de release sont joints aux GitHub Releases, pas commités.

## 🔑 Sommes de contrôle clés (OpenCode 2.7.0 port Win7 v5)

| Fichier | Taille (octets) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276 822 528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174 029 312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37 376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

SHA-256 de `win7compat.dll` : `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. Les SHA-256 des fichiers de la release sont dans `SHA256SUMS.txt` sur la page de release.

## 📜 Licence & avertissement

- **Licence :** [MIT](LICENSE). OpenCode © 2026 Anomaly et contributeurs ; modifications et outillage du portage Windows 7 © 2026 Nihility-Ming. Le dossier de l'application publiée conserve `LICENSE` et `THIRD_PARTY_NOTICES.md` d'origine.
- **Non officiel :** portage communautaire, **sans affiliation ni approbation d'Anomaly / OpenCode**. « OpenCode » et ses marques appartiennent à leurs propriétaires respectifs.
- **Binaires modifiés :** les binaires publiés sont des copies patchées de la release officielle OpenCode 2.7.0 Windows x64, redistribuées sous licence MIT.
- **Paquets Microsoft :** `Win7-Runtime-Pack.zip` contient des mises à jour Microsoft et .NET Framework 4.8 non modifiés, soumis aux propres conditions de licence de Microsoft ; simple miroir de commodité (également disponibles via Microsoft Update Catalog / Microsoft Download Center).
- **Aucune garantie :** fourni « tel quel », à utiliser à vos risques. Sauvegardez votre système avant d'installer des mises à jour.

## 🙏 Crédits

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — le projet amont (MIT)
- [Zig](https://ziglang.org) — le compilateur C utilisé pour le shim autonome
- [pefile](https://github.com/erocarrera/pefile) — analyse/patch PE en Python

---

<sub>Si ce projet vous aide à utiliser OpenCode sous Windows 7, n'hésitez pas à mettre une ⭐ — et à partager votre matériel/version de Windows 7 dans les Issues.</sub>
