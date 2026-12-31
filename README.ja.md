<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 移植版

[English](README.en.md) · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · **日本語** · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-ダウンロードとインストール)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**公式の OpenCode Desktop 2.7.0 を Windows 7 SP1 x64 で動かす — Windows 10/11 は不要です。**

本プロジェクトは [OpenCode](https://github.com/anomalyco/opencode) 2.7.0（MIT）の非公式・オープンソースな移植版です。上流のソースコードには一切手を加えず、公式バイナリに PE レベルのパッチを適用し、CRT 非依存の自作 C シム `win7compat.dll` で Windows 7 に欠けている Windows 8+/10+ の API とランタイム挙動を補います。ビルド全体はこのリポジトリから再現できます。

![Windows 7 SP1 x64 上で動作する OpenCode Desktop 2.7.0](docs/assets/screenshot-win7.png)

*実際のスクリーンショット：Windows 7 SP1 x64 の仮想マシン上で、OpenCode Desktop 2.7.0 がプロンプトを実行して結果を返しているところ。*

---

## ✨ ハイライト

- **公式 2.7.0 が Windows 7 で動作。** クリーンな Windows 7 SP1 x64（下記のランタイム前提を導入後）で、デスクトップシェル・UI・エージェント CLI がすべて起動し動作します。
- **上流ソースの変更ゼロ。** 再ビルドもフォークもなし：公式リリースのバイナリにインポート書き換えと 2.7.0 固有の少数の RVA パッチを当てるだけ。Windows 7 に足りないものは 37 KB のシム 1 つがすべて提供します。
- **本当にワンクリック。** `opencode-desktop.exe` をダブルクリックするだけ。シムが `CreateProcessW` をフックし、シェルが CLI を `%APPDATA%\rune-opencode.stable\cli\…` にステージングした際に自分自身を自動で隣にコピーします。`.cmd` スクリプトも手動コピーも不要です。
- **オープンで再現可能。** パッチスクリプト、シムの C ソース、ビルド／パッケージツールはすべてこのリポジトリにあります。`build.py` は公式インストーラーからリリースビルドをバイト単位で再現できます。
- **軽量。** GPU なしの CPU レンダリングでも動作（VMware 仮想マシンで実測）。シムは CRT 不要で、アプリ自体に管理者権限も不要です。

## 📥 ダウンロードとインストール

[最新リリース](https://github.com/Nihility-Ming/opencode-win7/releases/latest) からアセットを取得してください：

| アセット | サイズ | 内容 |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | 約 199 MB | Win7 互換パッチ済みの OpenCode 2.7.0 本体。`C:\OpenCode` に展開します。 |
| `Win7-Runtime-Pack.zip` | 約 182 MB | Win7 の前提パッケージ：KB4490628、KB4474419 v3、KB3118401 / KB2999226（UCRT）、.NET Framework 4.8、`Win7运行库检测与安装.exe`（ソースは [`port/runtime-checker`](port/runtime-checker)）、インストール手順。 |
| `SHA256SUMS.txt` | 1 KB | リリースアセットの SHA-256 チェックサム。 |

### ステップ 1 — Windows 7 のランタイム前提をインストール

クリーンな Windows 7 SP1 x64 には **KB4490628**（サービススタック更新）、**KB4474419 v3**（SHA-2 コード署名対応）、**UCRT**（KB3118401、予備 KB2999226）、**.NET Framework 4.8** が必要です。

- **簡単な方法：** `Win7-Runtime-Pack.zip` を展開し、`Win7运行库检测与安装.exe` を管理者として実行 →「自动安装缺失项」をクリック。不足項目を正しい順序でサイレント インストールし、必要な再起動後に自動で続行します（UI は中国語）。
- **手動：** 次の順序を厳守し、指定箇所で再起動：KB4490628 → 再起動 → KB4474419 v3 → 再起動 → KB3118401（または KB2999226）→ .NET Framework 4.8 → 再起動。詳細はパック内の `安装说明.txt` を参照。

### ステップ 2 — アプリを展開

`OpenCode-2.7.0-Win7-x64.zip` を `C:\` に展開し、フォルダー名を `OpenCode` に変更します（`C:\OpenCode\opencode-desktop.exe` となるように）。`win7compat.dll` は `opencode-desktop.exe` と同じフォルダーに置いてください。

### ステップ 3 — `opencode-desktop.exe` をダブルクリック

これだけです。初回起動時に Rune シェルが `opencode-cli.exe` を `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\` にコピーし、シムの `CreateProcessW` フックが `win7compat.dll` をその隣にコピー、CLI がサービスモードで `127.0.0.1:28894` に起動します。UI が接続し、モデルピッカーが読み込まれます。ステージングフォルダー内の `win7compat.dll` が欠落・破損・旧版の場合は、毎回の起動時に自動修復されます。

任意の CLI 確認：`opencode-cli.exe --version` → `opencode v2.7.0`。

## ✅ 検証状況

**Windows 7 SP1 x64** 仮想マシン（VMware Workstation、GPU なし・CPU レンダリング）で実測：

| テスト | 結果 |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ 合格（`opencode v2.7.0`） |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096`（デフォルトモード） | ✅ 合格 — HTTP `200 OK` |
| `opencode-cli.exe serve --service`（デスクトップシェルが使うサービスモード、ポート 28894） | ✅ 合格 — Basic 認証付き `GET /api/info` が `200 OK` + JSON（version 2.7.0 / pid / urls / capabilities） |
| **初回起動** — `%APPDATA%\rune-opencode.stable\cli` を削除して `opencode-desktop.exe` を起動 | ✅ 合格 — ステージングフォルダーが再作成され、`win7compat.dll` が自動コピー（MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`、37,376 バイト）、サービス起動、28894 への `ESTABLISHED` 接続が複数確立 |
| ステージング内の `win7compat.dll` が破損／旧版 | ✅ 合格 — 次回起動時に上書きされ、サービス正常 |
| デスクトップシェル UI（`opencode-desktop.exe`） | ✅ 合格 — ウィンドウ表示、モデル一覧読み込み（*OpenCode / DeepSeek V4.1 Flash* など）、プロンプト実行と結果表示、”Restarting local server” なし |
| `Win7运行库检测与安装.exe` | ✅ 合格 — 同アーキテクチャの Win7 VM で以前検証済みのツール |

![Win7 SP1 x64 仮想マシン](docs/assets/screenshot-win7-vm.jpg)

*同じ Windows 7 SP1 x64 仮想マシンでの初回起動の様子（VMware Workstation）。*

### ⚠️ 既知の制限

- **ネットワーク経由のチャットは VM で未検証**（VM に NIC ドライバー／ネットワークがないため、ブラウザーエンジンの 147MB ダウンロード、OAuth ログイン、外部モデル API 呼び出しは未実行）。ローカル機能（UI、モデル一覧、CLI サービス、ローカルでのプロンプト実行）はすべて検証済みです。
- **バイナリは未署名。** パッチにより Authenticode 署名が無効になるため、内蔵アップデーターは `updater: off` と表示します（想定どおり）。更新は本リポジトリの新しいリリースをダウンロードしてください。
- **セキュリティソフト**がプロセス作成／ファイルコピー系 API フックをブロックすると自動ステージングが失敗する場合があります。その場合はインストールフォルダーの `win7compat.dll` を `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` の隣に手動コピーしてください。
- **Windows 7 SP1 x64 と OpenCode 2.7.0 のみ対応。** Windows 8/10/11 では公式 OpenCode ビルドを使用してください。シムは Win7 SP1 x64 の `ws2_32` / `kernel32` のプロローグバイトを検証し、一致しない場合は該当フックを安全にスキップします。

## 🔧 仕組み

![アーキテクチャ](docs/assets/architecture.svg)

1. **静的 PE パッチ**（`port/scripts/peshim.py`、`w7patch.py`、`patch_delay.py`、`patch_bc.py`）— `opencode-desktop.exe`、`opencode-desktop.dll`、`opencode-cli.exe` のインポートテーブルと遅延ロード記述子を書き換え、Windows 8+/10+ 専用の DLL/API をすべて `win7compat.dll` に向けます。`bcryptprimitives` 文字列を `win7compat` に改名し、`WS2_32`・`powrprof`・`comctl32`・`uiautomationcore` の遅延インポートをリダイレクトします。一部の固定 RVA は 2.7.0 専用です。
2. **`win7compat.dll`**（`port/shim/win7compat.c` + `w7crt.c`、freestanding C、Zig 0.13 で `x86_64-windows-gnu` 向けにビルド、CRT なし）— 105 エクスポートで Windows 7 にない API を実装：`ProcessPrng`、`WaitOnAddress`/`WakeByAddress*`、擬似コンソール、DPI、WinRT/COM、UIA / TaskDialog / 電源通知スタブ、パス関数、`ws2_32` フォワードなど。さらに実行時フック：`ntdll!NtDeviceIoControlFile`（AFD_POLL 同期完了）、`ws2_32!WSARecv` インラインフック（Win7 で `WSAEOPNOTSUPP` になる `MSG_PUSH_IMMEDIATE` を除去）、自動ステージングを行う `kernel32!CreateProcessW` フック。
3. **初回起動フロー** — 下図を参照。

![初回起動フロー](docs/assets/workflow.svg)

詳細な技術ノート（中国語、v4/v5 のデバッグ経緯を含む）：[README-Win7.md](README-Win7.md)。

## 🏗️ ソースからビルド

前提：**64 ビット Windows**、**Python 3.10+**（`pip install pefile`）、**Zig 0.13.x**（シムのビルドのみ）、約 2 GB の空き容量。

```powershell
python port/scripts/fetch_upstream.py    # 公式 OpenCode 2.7.0 をダウンロード・検証・展開 -> _work/app270
python port/scripts/build_shim.py        # Zig で port/shim/win7compat.dll をビルド
python port/scripts/build.py             # パッチ適用 -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip とチェックサム
```

詳しい手順は [docs/BUILD.md](docs/BUILD.md)（[English](docs/BUILD.en.md)）を参照。ランタイムチェッカーのソースは `port/runtime-checker/`（`build.cmd`）。

## 📁 リポジトリ構成

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   多言語 README（全 10 言語）
├─ README-Win7.md                   詳細な移植ノート（中国語）
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        ソースからのビルドガイド
│  └─ assets/                       banner、スクリーンショット、architecture.svg、workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI ワークフロー + Issue テンプレート
```

ビルド入出力（`_work/`、`build/`、`dist/`、`原安装包/`、コンパイル済み `*.dll`）は git で無視されます。リリースバイナリは GitHub Releases で配布し、リポジトリにはコミットしません。

## 🔑 主要チェックサム（OpenCode 2.7.0 Win7 移植版 v5）

| ファイル | サイズ（バイト） | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276,822,528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174,029,312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37,376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256：`7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`。リリースアセットの SHA-256 は Release ページの `SHA256SUMS.txt` にあります。

## 📜 ライセンスと免責事項

- **ライセンス：** [MIT](LICENSE)。OpenCode は © 2026 Anomaly および貢献者に帰属します。Windows 7 移植の変更とツールは © 2026 Nihility-Ming。リリースのアプリフォルダーには上流の `LICENSE` と `THIRD_PARTY_NOTICES.md` がそのまま含まれます。
- **非公式：** 本プロジェクトはコミュニティによる移植であり、**Anomaly / OpenCode とは提携しておらず、承認も受けていません**。「OpenCode」およびその商標は各権利者に帰属します。
- **改変バイナリ：** リリースバイナリは公式 OpenCode 2.7.0 Windows x64 リリースのパッチ版であり、MIT ライセンスに基づいて再配布されます。
- **Microsoft パッケージ：** `Win7-Runtime-Pack.zip` に含まれる Windows 更新と .NET Framework 4.8 は Microsoft 提供の未改変ファイルで、Microsoft のライセンス条項に従います。便宜上のミラーであり、Microsoft Update Catalog / Microsoft ダウンロード センターからも入手できます。
- **無保証：** 「現状のまま」提供されます。自己責任でご利用ください。システム更新の前にバックアップを取ってください。

## 🙏 クレジット

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — 上流プロジェクト（MIT）
- [Zig](https://ziglang.org) — freestanding シムをビルドする C コンパイラー
- [pefile](https://github.com/erocarrera/pefile) — Python での PE 解析・パッチライブラリ

---

<sub>Windows 7 で OpenCode を使う助けになったら、ぜひ ⭐ を。ハードウェアや Windows 7 のビルド情報も Issues でお知らせください。</sub>
