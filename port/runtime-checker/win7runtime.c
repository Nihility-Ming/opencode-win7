// Win7 运行库检测 / 自动安装工具  (win7runtime.exe)
//
// 目标：Windows 7 SP1 x64。系统可能尚未安装 UCRT，因此本程序不依赖任何 C 运行库，
// 只导入 kernel32 / user32 / advapi32 / shell32，可在全新 Win7 上直接双击运行。
// 程序本身为 32 位，以便在 32 位系统上也能给出明确提示（安装包仅支持 x64）。
//
// 检测项：
//   KB4490628  服务堆栈更新        — %windir%\servicing\Packages\Package_for_KB4490628*.mum
//   KB4474419  SHA-2 代码签名支持  — 同上
//   UCRT       通用 C 运行库        — System32\ucrtbase.dll（KB3118401，失败回退 KB2999226）
//   .NET 4.8                       — HKLM\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full\Release >= 528040
//
// 命令行：
//   win7runtime.exe              图形界面：检测并显示结果，可一键安装
//   win7runtime.exe /install     图形界面，并立即开始安装缺失项
//   win7runtime.exe /quiet       无界面：检测并安装缺失项，必要时自动登记“重启后继续”
//   win7runtime.exe /check       无界面：只检测；退出码 0=全部已安装，1=有缺失
//   /quiet 退出码：0=完成；3010=已登记重启后继续或需重启；1=失败；2=非 Win7 x64
//
// 安装顺序有硬性要求（否则 wusa 返回 14098 / 0x3712）：
//   KB4490628 服务堆栈更新 → 必须重启 → KB4474419 SHA-2 → 必须重启 → UCRT → .NET 4.8
// 因此每一轮只安装“当前允许安装”的项，遇到需要重启就登记 RunOnce 并在重启登录后自动接着装。
//   日志：%TEMP%\win7runtime.log

#include <windows.h>
#include <shellapi.h>

int _tls_index = 0;

// -nostdlib：编译器可能生成 memset/memcpy 调用
void *memset(void *d, int c, unsigned int n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned int n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }

#define APP_TITLE L"Win7 运行库检测与安装"
#define ID_EDIT    1001
#define ID_STATUS  1002
#define ID_INSTALL 1003
#define ID_RECHECK 1004
#define ID_CLOSE   1005
#define WM_APP_APPEND (WM_APP + 1)
#define WM_APP_DONE   (WM_APP + 2)

#define FILE_STACK L"windows6.1-kb4490628-x64.msu"
#define FILE_SHA2  L"windows6.1-kb4474419-v3-x64.msu"
#define FILE_UCRT1 L"Windows6.1-KB3118401-x64.msu"
#define FILE_UCRT2 L"Windows6.1-KB2999226-x64.msu"
#define FILE_NET   L"ndp48-x86-x64-allos-enu.exe"

enum { IDX_STACK, IDX_SHA2, IDX_UCRT, IDX_NET, IDX_COUNT };
enum { RES_FAIL = 0, RES_OK = 1, RES_REBOOT = 2, RES_CONTINUE_AFTER_REBOOT = 3 };

static HWND g_main, g_edit, g_status, g_btnInstall, g_btnRecheck;
static int g_installed[IDX_COUNT];
static WCHAR g_detail[IDX_COUNT][96];
static WCHAR g_dir[MAX_PATH];
static WCHAR g_sys[MAX_PATH];      // 64 位 System32（WOW64 下为 Sysnative）
static WCHAR g_log[MAX_PATH];
static volatile LONG g_busy;
static int g_quiet;
static int g_continue;                  // 由 RunOnce 拉起的续装
static int g_is64os;
static DWORD g_last_rc;                 // 最近一次安装程序的返回码
static const WCHAR *g_reboot_reason;    // 走“重启后继续”时给用户看的原因

static const WCHAR *kNames[IDX_COUNT] = {
    L"KB4490628  服务堆栈更新",
    L"KB4474419  SHA-2 代码签名支持",
    L"UCRT       通用 C 运行库",
    L".NET Framework 4.8",
};
static const WCHAR *kFiles[IDX_COUNT] = { FILE_STACK, FILE_SHA2, FILE_UCRT1, FILE_NET };

/* ---------------------------------------------------------------- 日志 */

static void log_write(const WCHAR *text)
{
    HANDLE f = CreateFileW(g_log, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    {
        SYSTEMTIME t; WCHAR line[1200]; char u8[3600]; DWORD n, w;
        GetLocalTime(&t);
        wsprintfW(line, L"%04u-%02u-%02u %02u:%02u:%02u  %s\r\n",
                  t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, text);
        n = (DWORD)WideCharToMultiByte(CP_UTF8, 0, line, -1, u8, sizeof u8, NULL, NULL);
        if (n > 1) WriteFile(f, u8, n - 1, &w, NULL);
    }
    CloseHandle(f);
}

static void say(const WCHAR *text)
{
    log_write(text);
    if (!g_quiet && g_main) {
        int n = lstrlenW(text) + 3;
        WCHAR *p = (WCHAR *)GlobalAlloc(GMEM_FIXED, (DWORD)n * sizeof(WCHAR));
        if (p) { lstrcpyW(p, text); lstrcatW(p, L"\r\n"); PostMessageW(g_main, WM_APP_APPEND, 0, (LPARAM)p); }
    }
}

/* ---------------------------------------------------------------- 系统信息 */

static int os_is_win7_sp1(WCHAR *desc)
{
    typedef LONG (WINAPI *RtlGetVersion_t)(PRTL_OSVERSIONINFOW);
    RTL_OSVERSIONINFOW v;
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    RtlGetVersion_t fn = nt ? (RtlGetVersion_t)GetProcAddress(nt, "RtlGetVersion") : NULL;
    ZeroMemory(&v, sizeof v);
    v.dwOSVersionInfoSize = sizeof v;
    if (fn) fn(&v);
    if (desc)
        wsprintfW(desc, L"系统：Windows %u.%u.%u %s，%s", v.dwMajorVersion, v.dwMinorVersion,
                  v.dwBuildNumber, v.szCSDVersion, g_is64os ? L"64 位" : L"32 位");
    return v.dwMajorVersion == 6 && v.dwMinorVersion == 1 && v.dwBuildNumber >= 7601;
}

static void init_paths(void)
{
    typedef BOOL (WINAPI *IsWow64Process_t)(HANDLE, PBOOL);
    WCHAR win[MAX_PATH], self[MAX_PATH];
    BOOL wow = FALSE;
    int i;
    IsWow64Process_t fn = (IsWow64Process_t)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process");
    if (fn) fn(GetCurrentProcess(), &wow);
    g_is64os = wow ? 1 : 0;

    GetWindowsDirectoryW(win, MAX_PATH);
    wsprintfW(g_sys, wow ? L"%s\\Sysnative" : L"%s\\System32", win);

    GetModuleFileNameW(NULL, self, MAX_PATH);
    for (i = lstrlenW(self); i > 0; i--) if (self[i - 1] == L'\\') break;
    self[i > 0 ? i - 1 : 0] = 0;
    lstrcpyW(g_dir, self);

    GetTempPathW(MAX_PATH, g_log);
    lstrcatW(g_log, L"win7runtime.log");
}

static int file_exists(const WCHAR *path)
{
    DWORD a = GetFileAttributesW(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int pkg_file_exists(const WCHAR *name)
{
    WCHAR p[MAX_PATH];
    wsprintfW(p, L"%s\\%s", g_dir, name);
    return file_exists(p);
}

static int has_package(const WCHAR *kb)
{
    WCHAR win[MAX_PATH], pat[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    GetWindowsDirectoryW(win, MAX_PATH);
    wsprintfW(pat, L"%s\\servicing\\Packages\\Package_for_%s*.mum", win, kb);
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    FindClose(h);
    return 1;
}

static DWORD dotnet_release(void)
{
    HKEY k; DWORD v = 0, sz = sizeof v, type = 0;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\NET Framework Setup\\NDP\\v4\\Full",
                      0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS)
        return 0;
    if (RegQueryValueExW(k, L"Release", NULL, &type, (BYTE *)&v, &sz) != ERROR_SUCCESS || type != REG_DWORD)
        v = 0;
    RegCloseKey(k);
    return v;
}

static int is_elevated(void)
{
    HANDLE tok; TOKEN_ELEVATION e; DWORD n; int ok;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return 0;
    ok = GetTokenInformation(tok, TokenElevation, &e, sizeof e, &n) && e.TokenIsElevated;
    CloseHandle(tok);
    return ok;
}

/* ---------------------------------------------------------------- 检测 */

static int os_newer_than_win7(void)
{
    typedef LONG (WINAPI *RtlGetVersion_t)(PRTL_OSVERSIONINFOW);
    RTL_OSVERSIONINFOW v;
    RtlGetVersion_t fn = (RtlGetVersion_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    ZeroMemory(&v, sizeof v);
    v.dwOSVersionInfoSize = sizeof v;
    if (fn) fn(&v);
    return v.dwMajorVersion > 6 || (v.dwMajorVersion == 6 && v.dwMinorVersion >= 2);
}

static int check_all(void)
{
    WCHAR path[MAX_PATH];
    DWORD rel;
    int i, missing = 0, builtin = os_newer_than_win7();

    g_installed[IDX_STACK] = builtin || has_package(L"KB4490628");
    g_installed[IDX_SHA2] = builtin || has_package(L"KB4474419");
    wsprintfW(path, L"%s\\ucrtbase.dll", g_sys);
    g_installed[IDX_UCRT] = file_exists(path);
    rel = dotnet_release();
    g_installed[IDX_NET] = rel >= 528040;

    for (i = 0; i < IDX_COUNT; i++) lstrcpyW(g_detail[i], g_installed[i] ? L"已安装" : L"缺失");
    if (builtin) {
        lstrcpyW(g_detail[IDX_STACK], L"系统已内置（Win8 及以上无需安装）");
        lstrcpyW(g_detail[IDX_SHA2], L"系统已内置（Win8 及以上无需安装）");
    }
    if (rel && !g_installed[IDX_NET]) wsprintfW(g_detail[IDX_NET], L"版本过低（Release %u，需要 528040 以上）", rel);
    else if (rel) wsprintfW(g_detail[IDX_NET], L"已安装（Release %u）", rel);

    for (i = 0; i < IDX_COUNT; i++) if (!g_installed[i]) missing++;
    return missing;
}

static void report(int missing)
{
    WCHAR line[600], desc[200];
    int i, win7 = os_is_win7_sp1(desc);

    if (!g_quiet) SetWindowTextW(g_edit, L"");
    say(desc);
    if (!g_is64os) say(L"警告：本目录的安装包只适用于 64 位 Windows 7，当前是 32 位系统。");
    else if (!win7 && os_newer_than_win7()) say(L"当前系统比 Windows 7 新，KB 补丁已内置，只需检查 UCRT 与 .NET。");
    else if (!win7) say(L"注意：当前系统不是 Windows 7 SP1（可能缺少 SP1），这些更新可能无法安装。");
    say(L"");
    for (i = 0; i < IDX_COUNT; i++) {
        wsprintfW(line, L"  %s  %-28s  %s", g_installed[i] ? L"[√]" : L"[×]", kNames[i], g_detail[i]);
        say(line);
    }
    say(L"");
    if (!missing) {
        say(L"全部已就绪，可以安装并运行 Win7 版 OpenCode。");
    } else {
        wsprintfW(line, L"有 %d 项缺失。点击“自动安装缺失项”将按正确顺序安装。", missing);
        say(line);
        for (i = 0; i < IDX_COUNT; i++)
            if (!g_installed[i] && !pkg_file_exists(kFiles[i])) {
                wsprintfW(line, L"  未找到安装包：%s\\%s", g_dir, kFiles[i]);
                say(line);
            }
    }
    if (!g_quiet) {
        SetWindowTextW(g_status, missing ? L"检测完成：存在缺失项" : L"检测完成：全部已安装");
        EnableWindow(g_btnInstall, missing && g_is64os && (win7 || (os_newer_than_win7() && !g_installed[IDX_NET] && g_installed[IDX_UCRT])));
    }
}

/* ---------------------------------------------------------------- 安装 */

static DWORD run_wait(const WCHAR *exe, WCHAR *args)
{
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD code = (DWORD)-1;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    if (!CreateProcessW(exe, args, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WCHAR line[200];
        wsprintfW(line, L"  无法启动安装程序，错误码 %u", GetLastError());
        say(line);
        return (DWORD)-1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code;
}

static const WCHAR *explain(DWORD rc)
{
    switch (rc) {
    case 0: return L"成功";
    case 3010: return L"成功，需要重启";
    case 1641: return L"成功，安装程序已发起重启";
    case 0x240006: return L"已安装";
    case 0x80240017: return L"此更新不适用于当前系统";
    case 0x80070422: return L"Windows Update 服务被禁用，请先启用该服务";
    case 0x8007000D: case 0x80092004: return L"安装包签名无法验证（通常是缺少 SHA-2 支持）";
    case 0x800F0922: return L"系统组件存储异常，请先运行 sfc /scannow";
    case 0x3712:     return L"组件存储（CBS）有未完成的挂起操作或已损坏（= 0x80073712）：先重启再装；重启后仍失败请运行 sfc /scannow 和系统更新准备工具 KB947821";
    case 0x80073712: return L"组件存储（CBS）有未完成的挂起操作或已损坏：先重启再装；重启后仍失败请运行 sfc /scannow 和 KB947821";
    case 0x8007371B: return L"组件存储事务未完成，需重启后重试";
    case 0x80070490: return L"组件未找到，系统可能不是 Win7 SP1，或组件存储已损坏";
    case 0x80070643: return L"安装过程中出现致命错误（0x80070643），请查看 %TEMP% 下的日志";
    case 1618:       return L"另一个安装程序正在运行，请等它结束后重试";
    case 1602: return L"用户取消";
    case 1603: return L"安装失败（1603），请查看 %TEMP% 下的日志";
    case 5100: return L".NET 安装条件不满足";
    case (DWORD)-1: return L"无法启动安装程序";
    }
    return L"失败";
}

static int install_one(const WCHAR *file, const WCHAR *label, int is_msu, int *reboot)
{
    WCHAR path[MAX_PATH], exe[MAX_PATH], args[MAX_PATH * 2], line[600];
    DWORD rc;
    wsprintfW(path, L"%s\\%s", g_dir, file);
    if (!file_exists(path)) {
        wsprintfW(line, L"缺少安装包：%s", path);
        say(line);
        return 0;
    }
    wsprintfW(line, L"正在安装 %s ……（可能需要几分钟）", label);
    say(line);
    if (is_msu) {
        wsprintfW(exe, L"%s\\wusa.exe", g_sys);
        wsprintfW(args, L"\"%s\" \"%s\" /quiet /norestart", exe, path);
    } else {
        lstrcpyW(exe, path);
        wsprintfW(args, L"\"%s\" /q /norestart", path);
    }
    rc = run_wait(exe, args);
    // 刚登录时 TrustedInstaller 可能还在收尾上一轮更新，等一会儿重试
    {
        int tries;
        for (tries = 0; tries < 3 && (rc == 1618 || rc == 0x80240016); tries++) {
            wsprintfW(line, L"  %s：返回码 %u (0x%08X) —— 系统正忙，60 秒后重试（%d/3）", label, rc, rc, tries + 1);
            say(line);
            Sleep(60000);
            rc = run_wait(exe, args);
        }
    }
    g_last_rc = rc;
    wsprintfW(line, L"  %s：返回码 %u (0x%08X) —— %s", label, rc, rc, explain(rc));
    say(line);
    if (rc == 3010 || rc == 1641) *reboot = 1;
    return rc == 0 || rc == 3010 || rc == 1641 || rc == 0x240006;
}

static int rc_is_cbs_pending(DWORD rc)
{
    return rc == 0x3712 || rc == 0x80073712 || rc == 0x8007371B || rc == 0x371B;
}

// 组件存储是否有挂起的重启操作（有的话 wusa 会返回 0x3712）
static int cbs_reboot_pending(void)
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Component Based Servicing\\RebootPending",
                      0, KEY_READ | KEY_WOW64_64KEY, &k) == ERROR_SUCCESS) {
        RegCloseKey(k);
        return 1;
    }
    return 0;
}

#define STATE_KEY L"SOFTWARE\\Win7Runtime"

// 本次开机的标识：当前时间减去开机后经过的时间，同一次开机内不变，重启后必变
static DWORD boot_marker(void)
{
    FILETIME ft;
    ULONGLONG now, up;
    GetSystemTimeAsFileTime(&ft);
    now = ((ULONGLONG)ft.dwHighDateTime << 32) | (ULONGLONG)ft.dwLowDateTime;
    up = (ULONGLONG)GetTickCount64() * 10000ULL;
    if (up > now) up = 0;
    return (DWORD)(((now - up) / 10000000ULL) & 0x7FFFFFFF);
}

static void state_read(DWORD *rounds, DWORD *boot, DWORD *chain)
{
    HKEY k; DWORD sz, t;
    *rounds = 0;
    *boot = 0;
    if (chain) *chain = 0;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, STATE_KEY, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return;
    sz = sizeof *rounds;
    if (RegQueryValueExW(k, L"PendingRounds", NULL, &t, (BYTE *)rounds, &sz) != ERROR_SUCCESS || t != REG_DWORD) *rounds = 0;
    sz = sizeof *boot;
    if (RegQueryValueExW(k, L"BootMark", NULL, &t, (BYTE *)boot, &sz) != ERROR_SUCCESS || t != REG_DWORD) *boot = 0;
    if (chain) {
        sz = sizeof *chain;
        if (RegQueryValueExW(k, L"ChainRounds", NULL, &t, (BYTE *)chain, &sz) != ERROR_SUCCESS || t != REG_DWORD) *chain = 0;
    }
    RegCloseKey(k);
}

static void state_write(DWORD rounds, DWORD boot, DWORD chain)
{
    HKEY k;
    if (!rounds && !chain) {
        RegDeleteKeyExW(HKEY_LOCAL_MACHINE, STATE_KEY, KEY_WOW64_64KEY, 0);
        return;
    }
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, STATE_KEY, 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &k, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(k, L"PendingRounds", 0, REG_DWORD, (const BYTE *)&rounds, sizeof rounds);
        RegSetValueExW(k, L"BootMark", 0, REG_DWORD, (const BYTE *)&boot, sizeof boot);
        RegSetValueExW(k, L"ChainRounds", 0, REG_DWORD, (const BYTE *)&chain, sizeof chain);
        RegCloseKey(k);
    }
}

// 组件存储挂起时：前两轮请求重启后自动重试；重启两次仍挂起则返回 0（不再拦截，避免死循环）
static int pending_allows_retry(void)
{
    DWORD rounds, boot, chain, cur = boot_marker();
    state_read(&rounds, &boot, &chain);
    if (boot != cur) {          // 同一次开机里反复点“安装”不重复计数
        rounds++;
        boot = cur;
        state_write(rounds, boot, chain);
    }
    return rounds <= 2;
}

#define MAX_CHAIN_ROUNDS 8   // 一次完整的补丁链最多自动重启这么多次，防止个别补丁装不上时无限重启

static int register_continue(void)
{
    WCHAR self[MAX_PATH], cmd[MAX_PATH + 48];
    HKEY k;
    DWORD rounds, boot, chain;
    GetModuleFileNameW(NULL, self, MAX_PATH);
    state_read(&rounds, &boot, &chain);
    chain++;
    state_write(rounds, boot, chain);
    if (chain > MAX_CHAIN_ROUNDS) {
        say(L"自动重启续装次数已达上限，停止自动继续。");
        say(L"请手动逐项安装本目录的更新（每项装完重启），或用“重新检测”查看进度。");
        state_write(0, 0, 0);
        return 0;
    }
    // 无界面模式续装用 /continue（装完需要重启时自动重启）；图形界面续装用 /install（弹窗让用户决定）
    wsprintfW(cmd, L"\"%s\" %s", self, g_quiet ? L"/continue" : L"/install");
    // HKLM RunOnce 在管理员登录时以提升权限执行
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce",
                        0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &k, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(k, L"Win7RuntimeContinue", 0, REG_SZ, (const BYTE *)cmd,
                       (DWORD)((lstrlenW(cmd) + 1) * sizeof(WCHAR)));
        RegCloseKey(k);
        say(L"已登记：重启并登录后自动继续安装剩余项。");
    }
    return 1;
}

static int do_install(void)
{
    int reboot = 0;

    check_all();
    say(L"—— 开始安装缺失项 ——");
    if (g_installed[IDX_STACK] && g_installed[IDX_SHA2] && g_installed[IDX_UCRT] && g_installed[IDX_NET]) {
        say(L"没有需要安装的项。");
        state_write(0, 0, 0);
        return RES_OK;
    }

    // 组件存储有挂起的重启操作时，wusa 会直接返回 14098 / 0x3712，先处理它
    if (cbs_reboot_pending() && pending_allows_retry()) {
        say(L"系统组件存储有未完成的更新操作（挂起重启），KB 更新现在装不上。");
        g_reboot_reason = L"系统有未完成的更新，必须先重启。\n\n重启并登录后本工具会自动继续安装。现在重启吗？";
        return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
    }

    // 第 1 轮：服务堆栈更新。它装完后必须重启，否则下一步的 SHA-2 更新返回 0x3712
    if (!g_installed[IDX_STACK]) {
        if (!install_one(FILE_STACK, L"KB4490628 服务堆栈更新", 1, &reboot)) {
            if (rc_is_cbs_pending(g_last_rc) && pending_allows_retry()) {
                g_reboot_reason = L"组件存储需要重启后才能继续安装。\n\n重启并登录后本工具会自动继续。现在重启吗？";
                return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
            }
            return RES_FAIL;
        }
        say(L"服务堆栈更新已装好，必须重启后才会生效，下一项 KB4474419 依赖它。");
        g_reboot_reason = L"KB4490628 服务堆栈更新需要重启后才生效，之后才能安装 SHA-2 支持和 .NET 4.8。\n\n"
                          L"重启并登录后本工具会自动继续。现在重启吗？";
        return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
    }

    // 第 2 轮：SHA-2 代码签名支持
    if (!g_installed[IDX_SHA2]) {
        if (!install_one(FILE_SHA2, L"KB4474419 SHA-2 支持", 1, &reboot)) {
            if (rc_is_cbs_pending(g_last_rc) && pending_allows_retry()) {
                g_reboot_reason = L"KB4474419 需要先重启系统清理挂起的更新操作。\n\n"
                                  L"重启并登录后本工具会自动继续。现在重启吗？";
                return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
            }
            if (rc_is_cbs_pending(g_last_rc)) {
                say(L"多次重启后组件存储仍有挂起操作，请手动处理：");
                say(L"  1) 以管理员身份运行 cmd，执行 sfc /scannow");
                say(L"  2) 安装系统更新准备工具 KB947821（System Update Readiness Tool），装完重启后再运行本工具");
            }
            return RES_FAIL;
        }
        if (reboot) {
            g_reboot_reason = L"KB4474419 SHA-2 支持已安装，需要重启后生效，.NET 4.8 依赖它。\n\n"
                              L"重启并登录后本工具会自动继续。现在重启吗？";
            return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
        }
    }

    // 第 3 轮：UCRT
    if (!g_installed[IDX_UCRT]) {
        if (!install_one(FILE_UCRT1, L"KB3118401 UCRT", 1, &reboot)) {
            say(L"改用备用包 KB2999226 ……");
            if (!install_one(FILE_UCRT2, L"KB2999226 UCRT", 1, &reboot)) return RES_FAIL;
        }
    }

    // 第 4 轮：.NET 4.8。安装包是 SHA-2 签名，SHA-2 支持必须已重启生效
    if (!g_installed[IDX_NET]) {
        if (!g_installed[IDX_SHA2]) {
            g_reboot_reason = L"SHA-2 代码签名支持还没生效，需要重启后才能安装 .NET Framework 4.8。\n\n"
                              L"重启并登录后本工具会自动继续。现在重启吗？";
            return register_continue() ? RES_CONTINUE_AFTER_REBOOT : RES_FAIL;
        }
        if (!install_one(FILE_NET, L".NET Framework 4.8", 0, &reboot)) return RES_FAIL;
    }

    state_write(0, 0, 0);
    say(reboot ? L"全部安装完成，重启后生效。" : L"全部安装完成。");
    return reboot ? RES_REBOOT : RES_OK;
}

static DWORD WINAPI worker(LPVOID unused)
{
    int r;
    (void)unused;
    r = do_install();
    PostMessageW(g_main, WM_APP_DONE, (WPARAM)r, 0);
    return 0;
}

static void reboot_now(void)
{
    WCHAR exe[MAX_PATH], args[200];
    wsprintfW(exe, L"%s\\shutdown.exe", g_sys);
    wsprintfW(args, L"\"%s\" /r /t 10 /c \"安装运行库需要重启\"", exe);
    run_wait(exe, args);
}

static int relaunch_elevated(const WCHAR *params)
{
    WCHAR self[MAX_PATH];
    SHELLEXECUTEINFOW sei;
    GetModuleFileNameW(NULL, self, MAX_PATH);
    ZeroMemory(&sei, sizeof sei);
    sei.cbSize = sizeof sei;
    sei.lpVerb = L"runas";
    sei.lpFile = self;
    sei.lpParameters = params;
    sei.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&sei) ? 1 : 0;
}

/* ---------------------------------------------------------------- 界面 */

static void start_install(HWND h)
{
    if (!is_elevated()) {
        if (relaunch_elevated(L"/install")) DestroyWindow(h);
        else MessageBoxW(h, L"安装更新需要管理员权限，请在提示时点击“是”。", APP_TITLE, MB_ICONWARNING);
        return;
    }
    if (InterlockedExchange(&g_busy, 1)) return;
    EnableWindow(g_btnInstall, 0);
    EnableWindow(g_btnRecheck, 0);
    SetWindowTextW(g_status, L"正在安装，请勿关闭窗口……");
    CreateThread(NULL, 0, worker, NULL, 0, NULL);
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        NONCLIENTMETRICSW ncm;
        HFONT f, mono;
        ncm.cbSize = sizeof ncm;
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
        f = CreateFontIndirectW(&ncm.lfMessageFont);
        mono = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY,
                           FIXED_PITCH, L"NSimSun");
        g_status = CreateWindowW(L"STATIC", L"正在检测……", WS_CHILD | WS_VISIBLE,
                                 16, 14, 680, 22, h, (HMENU)ID_STATUS, NULL, NULL);
        g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                 WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                 16, 42, 696, 330, h, (HMENU)ID_EDIT, NULL, NULL);
        g_btnInstall = CreateWindowW(L"BUTTON", L"自动安装缺失项", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                     16, 386, 170, 32, h, (HMENU)ID_INSTALL, NULL, NULL);
        g_btnRecheck = CreateWindowW(L"BUTTON", L"重新检测", WS_CHILD | WS_VISIBLE,
                                     196, 386, 110, 32, h, (HMENU)ID_RECHECK, NULL, NULL);
        {
            HWND c = CreateWindowW(L"BUTTON", L"退出", WS_CHILD | WS_VISIBLE,
                                   622, 386, 90, 32, h, (HMENU)ID_CLOSE, NULL, NULL);
            SendMessageW(c, WM_SETFONT, (WPARAM)f, FALSE);
        }
        SendMessageW(g_status, WM_SETFONT, (WPARAM)f, FALSE);
        SendMessageW(g_edit, WM_SETFONT, (WPARAM)(mono ? mono : f), FALSE);
        SendMessageW(g_btnInstall, WM_SETFONT, (WPARAM)f, FALSE);
        SendMessageW(g_btnRecheck, WM_SETFONT, (WPARAM)f, FALSE);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_INSTALL: start_install(h); return 0;
        case ID_RECHECK: if (!g_busy) report(check_all()); return 0;
        case ID_CLOSE: DestroyWindow(h); return 0;
        }
        return 0;
    case WM_APP_APPEND: {
        WCHAR *text = (WCHAR *)lp;
        int len = GetWindowTextLengthW(g_edit);
        SendMessageW(g_edit, EM_SETSEL, (WPARAM)len, (LPARAM)len);
        SendMessageW(g_edit, EM_REPLACESEL, FALSE, (LPARAM)text);
        GlobalFree(text);
        return 0;
    }
    case WM_APP_DONE: {
        int r = (int)wp;
        InterlockedExchange(&g_busy, 0);
        EnableWindow(g_btnRecheck, 1);
        SetWindowTextW(g_status, r == RES_FAIL ? L"安装出错，请查看上面的说明"
                               : r == RES_CONTINUE_AFTER_REBOOT ? L"需要重启后继续安装" : L"安装完成");
        if (r == RES_FAIL) {
            EnableWindow(g_btnInstall, 1);
            MessageBoxW(h, L"有更新安装失败，请查看窗口中的返回码说明。\n日志：%TEMP%\\win7runtime.log", APP_TITLE, MB_ICONERROR);
        } else if (r == RES_CONTINUE_AFTER_REBOOT) {
            if (MessageBoxW(h, g_reboot_reason ? g_reboot_reason
                               : L"需要重启后才能继续安装剩余项。\n\n重启并登录后本工具会自动继续。现在重启吗？",
                            APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES)
                reboot_now();
        } else if (r == RES_REBOOT) {
            if (MessageBoxW(h, L"全部安装完成，需要重启系统使更新生效。现在重启吗？",
                            APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES)
                reboot_now();
        } else {
            MessageBoxW(h, L"全部安装完成。", APP_TITLE, MB_ICONINFORMATION);
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static int run_gui(int autostart)
{
    WNDCLASSW wc;
    MSG msg;
    HINSTANCE inst = GetModuleHandleW(NULL);

    ZeroMemory(&wc, sizeof wc);
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"Win7RuntimeCheckWnd";
    RegisterClassW(&wc);

    g_main = CreateWindowExW(0, wc.lpszClassName, APP_TITLE,
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             CW_USEDEFAULT, CW_USEDEFAULT, 744, 470, NULL, NULL, inst, NULL);
    if (!g_main) return 1;
    ShowWindow(g_main, SW_SHOWNORMAL);
    UpdateWindow(g_main);
    report(check_all());
    if (autostart && g_is64os) PostMessageW(g_main, WM_COMMAND, ID_INSTALL, 0);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

static int run_quiet(int check_only)
{
    int missing, r;
    WCHAR desc[200];
    int win7 = os_is_win7_sp1(desc);
    missing = check_all();
    report(missing);
    if (check_only) return missing ? 1 : 0;
    if (!g_is64os || !win7) return 2;
    if (!missing) return 0;
    if (!is_elevated()) {
        say(L"需要管理员权限：请以管理员身份运行（/quiet 模式不会弹出提升提示）。");
        return 1;
    }
    r = do_install();
    if (r == RES_FAIL) return 1;
    if (r == RES_OK) return 0;
    // 续装（RunOnce 拉起）时无人值守，直接重启，避免更新一直挂到下次手动运行
    if (g_continue) {
        say(L"续装已推进，重新启动系统以让更新生效并继续剩余项。");
        reboot_now();
    }
    return 3010;  // RES_REBOOT / RES_CONTINUE_AFTER_REBOOT
}

/* 取第一个参数（跳过程序路径） */
static const WCHAR *first_arg(void)
{
    const WCHAR *p = GetCommandLineW();
    if (*p == L'"') { p++; while (*p && *p != L'"') p++; if (*p) p++; }
    else { while (*p && *p != L' ' && *p != L'\t') p++; }
    while (*p == L' ' || *p == L'\t') p++;
    return p;
}

static int arg_is(const WCHAR *a, const WCHAR *opt)
{
    int n = lstrlenW(opt);
    WCHAR buf[32];
    if (n >= 32) return 0;
    lstrcpynW(buf, a, n + 1);
    return lstrcmpiW(buf, opt) == 0 && (a[n] == 0 || a[n] == L' ');
}

void __cdecl entry(void)
{
    const WCHAR *a;
    int code;
    init_paths();
    a = first_arg();
    if (arg_is(a, L"/continue") || arg_is(a, L"-continue")) { g_continue = 1; g_quiet = 1; code = run_quiet(0); }
    else if (arg_is(a, L"/quiet") || arg_is(a, L"-quiet")) { g_quiet = 1; code = run_quiet(0); }
    else if (arg_is(a, L"/check") || arg_is(a, L"-check")) { g_quiet = 1; code = run_quiet(1); }
    else if (arg_is(a, L"/?") || arg_is(a, L"/help")) {
        MessageBoxW(NULL,
            L"win7runtime.exe            图形界面检测，可一键安装\n"
            L"win7runtime.exe /install   打开后立即安装缺失项\n"
            L"win7runtime.exe /quiet     无界面安装（需管理员）\n"
            L"win7runtime.exe /continue  重启后的自动续装（本工具自己登记）\n"
            L"win7runtime.exe /check     无界面检测，退出码 0=齐全 1=缺失\n\n"
            L"/quiet 退出码：0 完成，3010 已登记重启续装，1 失败，2 非 Win7 x64\n"
            L"日志：%TEMP%\\win7runtime.log",
            APP_TITLE, MB_ICONINFORMATION);
        code = 0;
    }
    else code = run_gui(arg_is(a, L"/install") || arg_is(a, L"-install"));
    ExitProcess((UINT)code);
}
