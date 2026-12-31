<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Порт для Windows 7 SP1 x64

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · **Русский**

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-загрузка-и-установка)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**Запустите официальный OpenCode Desktop 2.7.0 в Windows 7 SP1 x64 — без Windows 10/11.**

Неофициальный открытый порт [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). Исходный код upstream не изменяется: официальные бинарники патчатся на уровне PE и дополняются небольшим автономным C-шимом (`win7compat.dll`), который восполняет отсутствующие в Windows 7 API и поведение Windows 8+/10. Вся сборка воспроизводима из этого репозитория.

![OpenCode Desktop 2.7.0 в Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Реальный скриншот: OpenCode Desktop 2.7.0 отвечает на запрос внутри виртуальной машины Windows 7 SP1 x64.*

---

## ✨ Главное

- **Официальный 2.7.0 работает в Windows 7.** Оболочка, интерфейс и CLI агента запускаются и работают на чистой Windows 7 SP1 x64 (после установки предварительных требований ниже).
- **Ноль изменений в исходниках upstream.** Без пересборки и форка: официальные бинарники получают перезапись импортов и несколько RVA-патчей, специфичных для 2.7.0; всё, чего не хватает Windows 7, даёт один 37-КБ шим.
- **Настоящий запуск в один клик.** Просто дважды щёлкните `opencode-desktop.exe`. Шим перехватывает `CreateProcessW` и автоматически копирует себя рядом с CLI, который оболочка размещает в `%APPDATA%\rune-opencode.stable\cli\…` — никаких `.cmd`-скриптов и ручного копирования.
- **Открыто и воспроизводимо.** Все скрипты патчей, C-исходник шима и инструменты сборки/упаковки находятся в этом репозитории. `build.py` побайтно воспроизводит релизную сборку из официального установщика.
- **Легковесно.** Работает с программным рендерингом (проверено в виртуальной машине VMware без GPU); шиму не нужна CRT, а приложению — права администратора.

## 📥 Загрузка и установка

Скачайте файлы из [последнего релиза](https://github.com/Nihility-Ming/opencode-win7/releases/latest):

| Файл | Размер | Описание |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ~199 МБ | Пропатченное приложение OpenCode 2.7.0. Распакуйте в `C:\OpenCode`. |
| `Win7-Runtime-Pack.zip` | ~182 МБ | Предварительные требования Windows 7: KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, утилита `Win7运行库检测与安装.exe` (исходник: [`port/runtime-checker`](port/runtime-checker)) и инструкция по установке. |
| `SHA256SUMS.txt` | 1 КБ | Контрольные суммы SHA-256 файлов релиза. |

### Шаг 1 — Установите компоненты Windows 7

Чистой Windows 7 SP1 x64 нужны **KB4490628** (servicing stack), **KB4474419 v3** (поддержка подписей SHA-2), **UCRT** (KB3118401, запасной вариант — KB2999226) и **.NET Framework 4.8**.

- **Проще всего:** распакуйте `Win7-Runtime-Pack.zip` и запустите `Win7运行库检测与安装.exe` от администратора → «自动安装缺失项». Утилита проверит каждый пункт, установит отсутствующие в правильном порядке и автоматически продолжит после необходимых перезагрузок (интерфейс на китайском).
- **Вручную:** устанавливайте строго в этом порядке, перезагружаясь в отмеченных местах: KB4490628 → перезагрузка → KB4474419 v3 → перезагрузка → KB3118401 (или KB2999226) → .NET Framework 4.8 → перезагрузка. Подробности — в `安装说明.txt` внутри пакета.

### Шаг 2 — Распакуйте приложение

Распакуйте `OpenCode-2.7.0-Win7-x64.zip` в `C:\` и переименуйте папку в `OpenCode` (получится `C:\OpenCode\opencode-desktop.exe`). `win7compat.dll` должен лежать рядом с `opencode-desktop.exe`.

### Шаг 3 — Дважды щёлкните `opencode-desktop.exe`

Всё. При первом запуске оболочка Rune копирует `opencode-cli.exe` в `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`; перехват `CreateProcessW` в шиме копирует туда же `win7compat.dll`, после чего CLI запускается в сервисном режиме на `127.0.0.1:28894`. Интерфейс подключается, список моделей загружается. Отсутствующие, повреждённые или устаревшие копии шима в папке staging автоматически исправляются при каждом запуске.

Необязательная проверка CLI: `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ Статус проверки

Проверено в виртуальной машине **Windows 7 SP1 x64** (VMware Workstation, программный рендеринг, без GPU):

| Тест | Результат |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ Успешно (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (обычный режим) | ✅ Успешно — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (сервисный режим оболочки, порт 28894) | ✅ Успешно — `GET /api/info` с Basic-авторизацией возвращает `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Первый чистый запуск** — удалить `%APPDATA%\rune-opencode.stable\cli` и запустить `opencode-desktop.exe` | ✅ Успешно — папка staging создаётся заново, `win7compat.dll` копируется автоматически (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37 376 байт), сервис запускается, установлено несколько соединений `ESTABLISHED` к порту 28894 |
| Повреждённый / устаревший `win7compat.dll` в staging | ✅ Успешно — перезаписывается при следующем запуске, сервис в норме |
| Интерфейс оболочки (`opencode-desktop.exe`) | ✅ Успешно — окно открывается, модели загружаются (например, *OpenCode / DeepSeek V4.1 Flash*), запрос выполняется и возвращает результат, без «Restarting local server» |
| `Win7运行库检测与安装.exe` | ✅ Успешно — утилита ранее проверена в VM Win7 той же архитектуры |

![VM Windows 7 SP1 x64](docs/assets/screenshot-win7-vm.jpg)

*Тот же первый запуск внутри виртуальной машины Windows 7 SP1 x64 (VMware Workstation).*

### ⚠️ Известные ограничения

- **Сетевой чат в нашей VM не проверялся** (у VM нет драйвера сетевой карты / сети: загрузка движка браузера на 147 МБ, вход через OAuth и запросы к внешним API моделей не выполнялись). Все локальные функции — интерфейс, список моделей, сервис CLI, выполнение локального запроса — проверены.
- **Бинарники без подписи.** Патчи делают подпись Authenticode недействительной, поэтому встроенный апдейтер показывает `updater: off` (это ожидаемо). Обновляйтесь, скачивая новый релиз из этого репозитория.
- **Антивирус / средства защиты**, блокирующие хуки создания процессов и копирования файлов, могут помешать автоматическому staging. Решение: вручную скопируйте `win7compat.dll` из папки установки рядом с `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe`.
- **Только Windows 7 SP1 x64 и только OpenCode 2.7.0.** В Windows 8/10/11 используйте официальную сборку OpenCode. Шим проверяет прологи `ws2_32` / `kernel32` для Win7 SP1 x64 и безопасно пропускает хук при несовпадении.

## 🔧 Как это работает

![Архитектура](docs/assets/architecture.svg)

1. **Статические PE-патчи** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — переписывают таблицы импортов и дескрипторы отложенной загрузки `opencode-desktop.exe`, `opencode-desktop.dll` и `opencode-cli.exe`, направляя все DLL/API Windows 8+/10 на `win7compat.dll`; переименовывают строки `bcryptprimitives` в `win7compat`; перенаправляют отложенные импорты `WS2_32`, `powrprof`, `comctl32` и `uiautomationcore`. Несколько фиксированных RVA специфичны для 2.7.0.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, автономный C, собран Zig 0.13 под `x86_64-windows-gnu`, без CRT) — 105 экспортов, реализующих отсутствующие в Windows 7 API: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, псевдоконсоль, DPI, WinRT/COM, заглушки UIA / TaskDialog / питания, функции путей, форварды `ws2_32` и др. Плюс хуки времени выполнения: `ntdll!NtDeviceIoControlFile` (синхронное завершение AFD_POLL), inline-хук `ws2_32!WSARecv` (убирает `MSG_PUSH_IMMEDIATE`, который Win7 отклоняет с `WSAEOPNOTSUPP`) и хук `kernel32!CreateProcessW` для автоматического staging.
3. **Поток первого запуска** — см. диаграмму.

![Поток первого запуска](docs/assets/workflow.svg)

Подробные технические заметки (на китайском, включая историю отладки v4/v5): [README-Win7.md](README-Win7.md).

## 🏗️ Сборка из исходников

Требования: **64-битная Windows**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (только для шима), ~2 ГБ свободного места.

```powershell
python port/scripts/fetch_upstream.py    # скачать + проверить + распаковать официальный OpenCode 2.7.0 -> _work/app270
python port/scripts/build_shim.py        # собрать port/shim/win7compat.dll с помощью Zig
python port/scripts/build.py             # применить патчи -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + контрольные суммы
```

Подробное руководство: [docs/BUILD.md](docs/BUILD.md) ([English](docs/BUILD.en.md)); исходник утилиты проверки компонентов: `port/runtime-checker/` (`build.cmd`).

## 📁 Структура репозитория

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   переводы README (10 языков)
├─ README-Win7.md                   подробные заметки о портировании (китайский)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        руководство по сборке
│  └─ assets/                       баннер, скриншоты, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI workflow + шаблоны issue
```

Входы/выходы сборки (`_work/`, `build/`, `dist/`, `原安装包/`, скомпилированные `*.dll`) игнорируются git; релизные бинарники публикуются в GitHub Releases и не коммитятся.

## 🔑 Ключевые контрольные суммы (OpenCode 2.7.0 Win7 port v5)

| Файл | Размер (байт) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276 822 528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174 029 312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37 376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

SHA-256 `win7compat.dll`: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. SHA-256 файлов релиза — в `SHA256SUMS.txt` на странице релиза.

## 📜 Лицензия и отказ от ответственности

- **Лицензия:** [MIT](LICENSE). OpenCode © 2026 Anomaly и участники проекта; изменения и инструменты порта для Windows 7 © 2026 Nihility-Ming. В папке релизного приложения сохранены оригинальные `LICENSE` и `THIRD_PARTY_NOTICES.md`.
- **Неофициально:** это общественный порт, **не связанный с Anomaly / OpenCode и не одобренный ими**. Название «OpenCode» и его знаки принадлежат их владельцам.
- **Изменённые бинарники:** релизные бинарники — пропатченные копии официального релиза OpenCode 2.7.0 Windows x64, распространяемые по лицензии MIT.
- **Пакеты Microsoft:** `Win7-Runtime-Pack.zip` содержит неизменённые обновления Microsoft и .NET Framework 4.8, на которые распространяются собственные условия лицензии Microsoft; это лишь удобное зеркало (их также можно получить в Microsoft Update Catalog / Microsoft Download Center).
- **Без гарантий:** предоставляется «как есть», используйте на свой страх и риск. Сделайте резервную копию перед установкой системных обновлений.

## 🙏 Благодарности

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — проект upstream (MIT)
- [Zig](https://ziglang.org) — компилятор C для автономного шима
- [pefile](https://github.com/erocarrera/pefile) — разбор/патчинг PE на Python

---

<sub>Если проект помог вам запустить OpenCode в Windows 7, поставьте ⭐ — и расскажите в Issues о своём железе и сборке Windows 7.</sub>
