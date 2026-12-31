# NOTICE（声明）

## 上游项目

本仓库是 **OpenCode Desktop 2.7.0** 的**非官方 Windows 7 移植版**。

- 上游：<https://github.com/anomalyco/opencode>（发布标签 `v2.7.0`）
- 上游许可证：MIT —— Copyright (c) 2026 Anomaly
- 上游与本仓库**没有任何关联**；“OpenCode” 名称及相关标识归各自权利人所有。

`OpenCode-2.7.0-Win7-x64.zip` 中的发布二进制是官方 OpenCode Desktop 2.7.0 Windows x64 发行版的
**修改副本**。修改仅限于：

- 重写 `opencode-desktop.exe`、`opencode-desktop.dll` 和 `opencode-cli.exe` 的导入表 / 延迟加载描述符，
  把仅 Win8+/Win10+ 才有的 API 交给 `win7compat.dll`；
- 对 `opencode-cli.exe` 和 `opencode-desktop.dll` 做少量二进制补丁（见 [`port/scripts/`](port/scripts)）；
- 移除 Authenticode 签名（打补丁后签名必然失效）；
- 添加原创的 `win7compat.dll` 兼容层，以及一份清理过的 `install.json`。

上游原始的 `LICENSE` 与 `THIRD_PARTY_NOTICES.md` 原封不动地保留在发布包的应用目录内。
OpenCode 的 MIT 许可证允许修改与再分发，前提是保留版权与许可声明（见 [LICENSE](LICENSE)）。

## 本仓库自有工作

Windows 7 兼容层（`port/shim/`）、补丁脚本（`port/scripts/`）、运行库检测工具（`port/runtime-checker/`）
以及全部文档均以 MIT 协议发布 —— Copyright (c) 2026 Nihility-Ming。

## 第三方软件

| 组件 | 用途 | 许可证 / 条款 |
| --- | --- | --- |
| [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 | 被移植的应用 | MIT（© 2026 Anomaly） |
| [Zig](https://ziglang.org) 0.13 | 编译 freestanding shim 与运行库检测工具（仅构建期） | MIT |
| [pefile](https://github.com/erocarrera/pefile) | 构建脚本中的 PE 解析 / 修补（仅构建期） | MIT |

## `Win7-Runtime-Pack.zip` 中的 Microsoft 安装包

运行库包包含**未经修改**的 Microsoft 文件（Windows 6.1 更新 KB4490628、KB4474419 v3、
KB3118401、KB2999226 以及 .NET Framework 4.8 离线安装包）。它们**不**受本仓库 MIT 许可证覆盖，
仍受 Microsoft 自身许可条款约束，此处仅作为 Microsoft Update Catalog / Microsoft 下载中心
已有文件的便利镜像。如果你再分发修改过的运行库包，请移除这些文件。

---

<details>
<summary>English version</summary>

## Upstream project

This repository is an **unofficial Windows 7 port** of **OpenCode Desktop 2.7.0**.

- Upstream: <https://github.com/anomalyco/opencode> (release tag `v2.7.0`)
- Upstream license: MIT — Copyright (c) 2026 Anomaly
- Upstream is **not** affiliated with this repository; “OpenCode” and its marks belong to their respective owners.

The release binaries in `OpenCode-2.7.0-Win7-x64.zip` are **modified copies** of the official
OpenCode Desktop 2.7.0 Windows x64 release. Modifications are limited to:

- rewriting import tables / delay-load descriptors of `opencode-desktop.exe`, `opencode-desktop.dll`
  and `opencode-cli.exe` to route Windows 8+/10-only APIs to `win7compat.dll`;
- a few binary patches in `opencode-cli.exe` and `opencode-desktop.dll` (documented in
  [`port/scripts/`](port/scripts));
- removing the Authenticode signature (invalid after patching);
- adding the original `win7compat.dll` compatibility shim and a sanitised `install.json`.

The original upstream `LICENSE` and `THIRD_PARTY_NOTICES.md` are kept unmodified inside the release
app folder. The MIT license of OpenCode permits modification and redistribution provided the
copyright and permission notice are retained (see [LICENSE](LICENSE)).

## This repository's own work

The Windows 7 compatibility shim (`port/shim/`), the patch scripts (`port/scripts/`), the runtime
checker (`port/runtime-checker/`) and the documentation are licensed under the MIT license —
Copyright (c) 2026 Nihility-Ming.

## Third-party software

| Component | Use | License / terms |
| --- | --- | --- |
| [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 | the ported application | MIT (© 2026 Anomaly) |
| [Zig](https://ziglang.org) 0.13 | compiler for the freestanding shim and runtime checker (build-time only) | MIT |
| [pefile](https://github.com/erocarrera/pefile) | PE parsing / patching in the build scripts (build-time only) | MIT |

## Microsoft packages in `Win7-Runtime-Pack.zip`

The runtime pack contains **unmodified** Microsoft files (Windows 6.1 updates KB4490628, KB4474419 v3,
KB3118401, KB2999226 and the .NET Framework 4.8 offline installer). They are **not** covered by this
repository's MIT license; they remain governed by Microsoft's own license terms and are included
only as a convenience mirror of files available from Microsoft Update Catalog / Microsoft Download
Center. Remove them if you redistribute a modified pack.

</details>
