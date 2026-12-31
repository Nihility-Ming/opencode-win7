# 参与贡献

**简体中文** · [English](CONTRIBUTING.en.md)

感谢你帮助 OpenCode 在 Windows 7 上继续“活下去”！Bug 报告、真机测试结果、文档修正和翻译都欢迎。

## 报告问题

请使用 [Issue 模板](.github/ISSUE_TEMPLATE)，并附上：

- 你的 Windows 7 版本/补丁号（`winver`）、CPU 架构（仅 x64）和内存大小；
- 是否已安装运行库前置（KB4490628、KB4474419 v3、KB3118401/KB2999226、.NET 4.8）；
- 精确的复现步骤、期望结果与实际结果；
- 相关日志（如有）：
  - `opencode-cli.exe serve --service --print-logs --log-level debug`
  - 调试版 shim（`python port/scripts/build_shim.py --debug-log`）会写 `C:\oc\w7shim.log`
  - `%USERPROFILE%\.local\state\opencode\service.json`
- 该问题在**全新配置**（删除 `%APPDATA%\rune-opencode.stable\cli`）下是否同样出现。

如果是 OpenCode 本身的问题（与 Win7 移植无关），请反馈给 [上游项目](https://github.com/anomalyco/opencode/issues)。

## 开发流程

1. Fork 仓库并新建主题分支。
2. 搭好构建环境（见 [docs/BUILD.md](docs/BUILD.md)）：`pip install pefile`、Zig 0.13.x，然后依次运行 `fetch_upstream.py`、`build_shim.py`、`build.py`。
3. 做你的修改。补丁只针对 **OpenCode 2.7.0** —— 固定 RVA 写在 `w7patch.py`、`patch_delay.py`、`patch_bc.py` 里；如果改动了它们，请说明偏移量以及你是怎么定位到的。
4. 提 PR 前先自检：

   ```powershell
   python -m py_compile port/scripts/*.py port/shim/rename_exports.py
   python port/scripts/build_shim.py
   python port/scripts/build.py
   # 可选，在真实 Windows 7 SP1 x64 上：
   #   把 build\opencode-win7 复制到 C:\OpenCode，删除 %APPDATA%\rune-opencode.stable\cli，再双击启动
   ```

   CI 也会用 Zig 0.13.0 编译 shim，并对所有 Python 脚本做语法检查。
5. 说明你测试了什么，以及在哪个 Windows 7 版本上测试的。

## 仓库约定

- **不要提交二进制或构建产物。** `_work/`、`build/`、`dist/`、`原安装包/` 和编译出的 `*.dll`/`*.exe` 都已加入 git 忽略；发布二进制放到 GitHub Releases。
- 保持 shim 的 freestanding：不用 C 运行时、不用 C++ —— 它必须在干净的 Win7 上、UCRT 还不存在时就能加载。
- 保持 `win7check.py` 干净（输出 `0 file(s) with hard Win7 incompatibilities`）。
- 如果增删或修改了 `win7compat.c` 的导出，请重新构建，并更新各 README 里的校验值和导出数量。
- 文档：`README.md` 是**中文源稿**，`README.en.md` 是英文版，其余 `README.<lang>.md` 是各语言译本。改 `README.md` 时请尽量同步更新你能改的译本（没做完的在 PR 里注明），并保持语言切换行完整。
- 代码风格：Python 只用标准库 + `pefile`；构建脚本不要引入新的运行时依赖。

## 翻译

README 译本放在仓库根目录（`README.en.md`、`README.ja.md`、…）。请保持章节顺序、图片路径、命令和链接一致；机翻可以作为起点，但请统一术语（例如 *shim* → 兼容层，*stage* → 暂存）。
