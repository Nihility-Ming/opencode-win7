<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 포트

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · **한국어** · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-다운로드-및-설치)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**공식 OpenCode Desktop 2.7.0을 Windows 7 SP1 x64에서 실행 — Windows 10/11이 필요 없습니다.**

[OpenCode](https://github.com/anomalyco/opencode) 2.7.0(MIT)의 비공식 오픈소스 포트입니다. 업스트림 소스 코드는 전혀 수정하지 않고, 공식 바이너리에 PE 수준 패치만 적용한 뒤 CRT 의존성이 없는 자체 C 심(shim) `win7compat.dll`로 Windows 7에 없는 Windows 8+/10+ API와 런타임 동작을 채웁니다. 빌드 전체를 이 저장소에서 재현할 수 있습니다.

![Windows 7 SP1 x64에서 실행 중인 OpenCode Desktop 2.7.0](docs/assets/screenshot-win7.png)

*실제 스크린샷: Windows 7 SP1 x64 가상 머신 안에서 OpenCode Desktop 2.7.0이 프롬프트를 실행하고 결과를 반환하는 모습.*

---

## ✨ 하이라이트

- **공식 2.7.0이 Windows 7에서 실행됩니다.** 깨끗한 Windows 7 SP1 x64(아래 런타임 사전 요구 사항 설치 후)에서 데스크톱 셸, UI, 에이전트 CLI가 모두 시작되고 동작합니다.
- **업스트림 소스 변경 제로.** 재빌드나 포크 없음: 공식 릴리스 바이너리에 임포트 재작성과 2.7.0 전용 소수의 RVA 패치만 적용하며, Windows 7에 부족한 기능은 37 KB 심 하나가 전부 제공합니다.
- **진짜 원클릭.** `opencode-desktop.exe`를 더블 클릭하면 끝입니다. 심은 `CreateProcessW`를 후킹해 셸이 CLI를 `%APPDATA%\rune-opencode.stable\cli\…`에 스테이징할 때 자기 자신을 그 옆에 자동으로 복사합니다. `.cmd` 스크립트도, 수동 복사도 필요 없습니다.
- **개방적이고 재현 가능.** 모든 패치 스크립트, 심의 C 소스, 빌드/패키징 도구가 저장소에 있습니다. `build.py`는 공식 설치 프로그램으로부터 릴리스 빌드를 바이트 단위로 재현합니다.
- **가벼움.** GPU 없이 CPU 렌더링으로 동작(VMware VM에서 실측), 심은 CRT 의존성이 없고 앱 자체도 관리자 권한이 필요 없습니다.

## 📥 다운로드 및 설치

[최신 릴리스](https://github.com/Nihility-Ming/opencode-win7/releases/latest)에서 에셋을 받으세요:

| 에셋 | 크기 | 설명 |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | 약 199 MB | Win7 호환 패치가 적용된 OpenCode 2.7.0 본체. `C:\OpenCode`에 압축 해제하세요. |
| `Win7-Runtime-Pack.zip` | 약 182 MB | Win7 런타임 사전 요구 사항: KB4490628, KB4474419 v3, KB3118401 / KB2999226(UCRT), .NET Framework 4.8, `Win7运行库检测与安装.exe`(소스: [`port/runtime-checker`](port/runtime-checker)) 및 설치 안내. |
| `SHA256SUMS.txt` | 1 KB | 릴리스 에셋의 SHA-256 체크섬. |

### 1단계 — Windows 7 런타임 사전 요구 사항 설치

깨끗한 Windows 7 SP1 x64에는 **KB4490628**(서비스 스택 업데이트), **KB4474419 v3**(SHA-2 코드 서명 지원), **UCRT**(KB3118401, 대체 KB2999226), **.NET Framework 4.8**이 필요합니다.

- **가장 쉬운 방법:** `Win7-Runtime-Pack.zip`을 풀고 `Win7运行库检测与安装.exe`를 관리자 권한으로 실행 → “自动安装缺失项” 클릭. 누락 항목을 올바른 순서로 자동 설치하며, 필요한 재부팅 후 자동으로 이어서 설치합니다(UI는 중국어).
- **수동:** 아래 순서를 반드시 지키고 표시된 곳에서 재부팅하세요: KB4490628 → 재부팅 → KB4474419 v3 → 재부팅 → KB3118401(또는 KB2999226) → .NET Framework 4.8 → 재부팅. 자세한 내용은 팩 안의 `安装说明.txt` 참고.

### 2단계 — 앱 압축 해제

`OpenCode-2.7.0-Win7-x64.zip`을 `C:\`에 풀고 폴더 이름을 `OpenCode`로 바꾸세요(`C:\OpenCode\opencode-desktop.exe`). `win7compat.dll`은 `opencode-desktop.exe`와 같은 폴더에 있어야 합니다.

### 3단계 — `opencode-desktop.exe` 더블 클릭

이게 전부입니다. 첫 실행 시 Rune 셸이 `opencode-cli.exe`를 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`로 복사하고, 심의 `CreateProcessW` 후크가 그 옆에 `win7compat.dll`을 복사한 뒤 CLI가 서비스 모드로 `127.0.0.1:28894`에서 시작됩니다. UI가 연결되고 모델 선택기가 로드됩니다. 스테이징 폴더의 `win7compat.dll`이 없거나 손상되었거나 구버전이면 매번 시작 시 자동으로 복구됩니다.

선택적 CLI 확인: `opencode-cli.exe --version` → `opencode v2.7.0`.

## ✅ 검증 상태

**Windows 7 SP1 x64** 가상 머신(VMware Workstation, GPU 없음, CPU 렌더링)에서 실측:

| 테스트 | 결과 |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ 통과 (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096`(기본 모드) | ✅ 통과 — HTTP `200 OK` |
| `opencode-cli.exe serve --service`(데스크톱 셸이 쓰는 서비스 모드, 28894 포트) | ✅ 통과 — Basic 인증 `GET /api/info`가 `200 OK` + JSON 반환(version 2.7.0 / pid / urls / capabilities) |
| **완전 첫 실행** — `%APPDATA%\rune-opencode.stable\cli` 삭제 후 `opencode-desktop.exe` 실행 | ✅ 통과 — 스테이징 폴더 재생성, `win7compat.dll` 자동 복사(MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37,376바이트), 서비스 정상 기동, 28894에 다수의 `ESTABLISHED` 연결 |
| 스테이징 폴더의 손상/구버전 `win7compat.dll` | ✅ 통과 — 다음 실행 시 자동 덮어쓰기, 서비스 정상 |
| 데스크톱 셸 UI(`opencode-desktop.exe`) | ✅ 통과 — 창 정상 표시, 모델 목록 로드(예: *OpenCode / DeepSeek V4.1 Flash*), 프롬프트 실행 및 결과 반환, “Restarting local server” 없음 |
| `Win7运行库检测与安装.exe` | ✅ 통과 — 동일 아키텍처 Win7 VM에서 이전에 검증된 도구 |

![Win7 SP1 x64 가상 머신](docs/assets/screenshot-win7-vm.jpg)

*같은 Windows 7 SP1 x64 가상 머신에서의 첫 실행 화면(VMware Workstation).*

### ⚠️ 알려진 제한 사항

- **네트워크 채팅은 VM에서 테스트하지 않았습니다** (VM에 NIC 드라이버/네트워크가 없어 브라우저 엔진 147MB 다운로드, OAuth 로그인, 외부 모델 API 호출은 실행되지 않음). 로컬 기능(UI, 모델 목록, CLI 서비스, 로컬 프롬프트 실행)은 모두 검증했습니다.
- **바이너리 서명 없음.** 패치로 Authenticode 서명이 무효화되어 내장 업데이터는 `updater: off`를 표시합니다(정상). 업데이트는 이 저장소의 새 릴리스를 내려받으세요.
- **보안 소프트웨어**가 프로세스 생성/파일 복사 API 후킹을 차단하면 자동 스테이징이 실패할 수 있습니다. 해결책: 설치 폴더의 `win7compat.dll`을 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` 옆에 수동 복사.
- **Windows 7 SP1 x64 및 OpenCode 2.7.0 전용.** Windows 8/10/11에서는 공식 OpenCode 빌드를 사용하세요. 심은 Win7 SP1 x64의 `ws2_32` / `kernel32` 프롤로그 바이트를 검사하며, 일치하지 않으면 해당 후크를 안전하게 건너뜁니다.

## 🔧 동작 원리

![아키텍처](docs/assets/architecture.svg)

1. **정적 PE 패치**(`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — `opencode-desktop.exe`, `opencode-desktop.dll`, `opencode-cli.exe`의 임포트 테이블과 지연 로드 디스크립터를 재작성해 Windows 8+/10+ 전용 DLL/API를 모두 `win7compat.dll`로 연결합니다. `bcryptprimitives` 문자열을 `win7compat`으로 이름 변경하고 `WS2_32`, `powrprof`, `comctl32`, `uiautomationcore` 지연 임포트를 리다이렉트합니다. 일부 고정 RVA는 2.7.0 전용입니다.
2. **`win7compat.dll`**(`port/shim/win7compat.c` + `w7crt.c`, freestanding C, Zig 0.13으로 `x86_64-windows-gnu` 타깃 빌드, CRT 없음) — 105개 익스포트로 Windows 7에 없는 API 구현: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, 의사 콘솔, DPI, WinRT/COM, UIA / TaskDialog / 전원 알림 스텁, 경로 함수, `ws2_32` 포워드 등. 런타임 후크도 포함: `ntdll!NtDeviceIoControlFile`(AFD_POLL 동기 완료), `ws2_32!WSARecv` 인라인 후크(Win7에서 `WSAEOPNOTSUPP`를 내는 `MSG_PUSH_IMMEDIATE` 제거), 자동 스테이징을 담당하는 `kernel32!CreateProcessW` 후크.
3. **첫 실행 흐름** — 아래 다이어그램 참고.

![첫 실행 흐름](docs/assets/workflow.svg)

더 깊은 엔지니어링 노트(중국어, v4/v5 디버깅 이력 포함): [README-Win7.md](README-Win7.md).

## 🏗️ 소스에서 빌드

요구 사항: **64비트 Windows**, **Python 3.10+**(`pip install pefile`), **Zig 0.13.x**(심 빌드에만 필요), 약 2 GB 여유 디스크.

```powershell
python port/scripts/fetch_upstream.py    # 공식 OpenCode 2.7.0 다운로드 + 검증 + 추출 -> _work/app270
python port/scripts/build_shim.py        # Zig로 port/shim/win7compat.dll 빌드
python port/scripts/build.py             # 패치 적용 -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + 체크섬
```

자세한 절차는 [docs/BUILD.md](docs/BUILD.md)([English](docs/BUILD.en.md)) 참고. 런타임 검사 도구 소스는 `port/runtime-checker/`(`build.cmd`).

## 📁 저장소 구조

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   다국어 README(총 10개 언어)
├─ README-Win7.md                   상세 포팅 노트(중국어)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        소스 빌드 가이드
│  └─ assets/                       banner, 스크린샷, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI 워크플로 + Issue 템플릿
```

빌드 입출력(`_work/`, `build/`, `dist/`, `原安装包/`, 컴파일된 `*.dll`)은 git에서 무시됩니다. 릴리스 바이너리는 GitHub Releases로 배포하며 저장소에 커밋하지 않습니다.

## 🔑 주요 체크섬(OpenCode 2.7.0 Win7 포트 v5)

| 파일 | 크기(바이트) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276,822,528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174,029,312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37,376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. 릴리스 에셋 SHA-256은 Release 페이지의 `SHA256SUMS.txt` 참고.

## 📜 라이선스 및 면책 조항

- **라이선스:** [MIT](LICENSE). OpenCode는 © 2026 Anomaly 및 기여자 소유. Windows 7 포트 수정과 도구는 © 2026 Nihility-Ming. 릴리스 앱 폴더에는 업스트림의 원본 `LICENSE`와 `THIRD_PARTY_NOTICES.md`가 그대로 포함됩니다.
- **비공식:** 커뮤니티 포트이며 **Anomaly / OpenCode와 제휴하거나 공식 승인을 받지 않았습니다**. “OpenCode” 이름과 상표는 각 권리자에게 있습니다.
- **수정된 바이너리:** 릴리스 바이너리는 공식 OpenCode 2.7.0 Windows x64 릴리스의 패치 사본이며 MIT 라이선스에 따라 재배포됩니다.
- **Microsoft 패키지:** `Win7-Runtime-Pack.zip`의 Windows 업데이트와 .NET Framework 4.8은 수정되지 않은 Microsoft 파일이며 Microsoft 자체 라이선스 조건을 따릅니다. 편의를 위한 미러일 뿐이며 Microsoft Update Catalog / Microsoft 다운로드 센터에서도 받을 수 있습니다.
- **보증 없음:** “있는 그대로” 제공되며 사용 위험은 사용자에게 있습니다. 시스템 업데이트 전에 백업하세요.

## 🙏 크레딧

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — 업스트림 프로젝트(MIT)
- [Zig](https://ziglang.org) — freestanding 심을 빌드하는 C 컴파일러
- [pefile](https://github.com/erocarrera/pefile) — Python PE 파싱/패치 라이브러리

---

<sub>이 프로젝트가 Windows 7에서 OpenCode를 실행하는 데 도움이 되었다면 ⭐를 눌러 주세요. 하드웨어와 Windows 7 빌드 정보를 Issues에 남겨 주셔도 좋습니다.</sub>
