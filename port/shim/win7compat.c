/* Windows 7 SP1 compatibility shim.
 *
 * Windows 8/10 moved or added APIs that modern toolchains (Rust >= 1.78, MSVC
 * STL, Chromium) import directly. This DLL supplies them on Windows 7. It is
 * shipped next to the patched binaries and the binaries' import tables are
 * rewritten (porter/tools/peshim.py) to point at it.
 *
 * Implementations use a w7_ prefix and win7compat.def maps them to the real
 * names so they do not clash with the system headers. Every function that does
 * exist on Win7 is forwarded to the real implementation at runtime when
 * available (so on Win10 behaviour is unchanged).
 */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <shlwapi.h>
#include <objbase.h>
#include <string.h>
#include <intrin.h>
extern void w7log(const char *s);

#define RESOLVE(type, dll, name) \
  static type p_ = NULL; static int r_ = 0; \
  if (!r_) { HMODULE m = GetModuleHandleW(dll); if (!m) m = LoadLibraryW(dll); if (m) p_ = (type)GetProcAddress(m, name); r_ = 1; }

/* ------------------------------------------------------------------ */
/* api-ms-win-core-synch-l1-2-0                                        */
/* ------------------------------------------------------------------ */
__declspec(dllexport) BOOL WINAPI w7_InitOnceBeginInitialize(LPINIT_ONCE o, DWORD f, PBOOL p, LPVOID *c) { w7log("w7_InitOnceBeginInitialize\n"); return InitOnceBeginInitialize(o, f, p, c); }
__declspec(dllexport) BOOL WINAPI w7_InitOnceComplete(LPINIT_ONCE o, DWORD f, LPVOID c) { return InitOnceComplete(o, f, c); }
__declspec(dllexport) BOOL WINAPI w7_InitOnceExecuteOnce(PINIT_ONCE o, PINIT_ONCE_FN fn, PVOID p, LPVOID *c) { w7log("w7_InitOnceExecuteOnce\n"); return InitOnceExecuteOnce(o, fn, p, c); }
__declspec(dllexport) VOID WINAPI w7_InitializeConditionVariable(PCONDITION_VARIABLE cv) { InitializeConditionVariable(cv); }
__declspec(dllexport) VOID WINAPI w7_WakeConditionVariable(PCONDITION_VARIABLE cv) { WakeConditionVariable(cv); }
__declspec(dllexport) VOID WINAPI w7_WakeAllConditionVariable(PCONDITION_VARIABLE cv) { WakeAllConditionVariable(cv); }
__declspec(dllexport) BOOL WINAPI w7_SleepConditionVariableCS(PCONDITION_VARIABLE cv, PCRITICAL_SECTION cs, DWORD ms) { w7log("w7_SleepConditionVariableCS\n"); return SleepConditionVariableCS(cv, cs, ms); }
__declspec(dllexport) BOOL WINAPI w7_SleepConditionVariableSRW(PCONDITION_VARIABLE cv, PSRWLOCK l, DWORD ms, ULONG f) { w7log("w7_SleepConditionVariableSRW\n"); return SleepConditionVariableSRW(cv, l, ms, f); }
__declspec(dllexport) VOID WINAPI w7_Sleep(DWORD ms) { Sleep(ms); }

typedef BOOL (WINAPI *WaitOnAddress_t)(volatile VOID *, PVOID, SIZE_T, DWORD);
typedef VOID (WINAPI *WakeByAddress_t)(PVOID);

/* Emulation for Win7: bounded spin then 1ms polling. Every real caller
 * (Rust std futex, parking_lot, MSVC STL atomic wait) re-checks the value in a
 * loop, so spurious or late wake-ups are correct, only slightly slower. */
__declspec(dllexport) BOOL WINAPI w7_WaitOnAddress(volatile VOID *addr, PVOID cmp, SIZE_T size, DWORD timeout) { w7log("w7_WaitOnAddress\n");
  RESOLVE(WaitOnAddress_t, L"api-ms-win-core-synch-l1-2-0.dll", "WaitOnAddress");
  if (p_) return p_(addr, cmp, size, timeout);
  {
    DWORD start = GetTickCount();
    unsigned spins = 0;
    if (size == 0 || size > 8) size = 8;
    for (;;) {
      if (memcmp((const void *)addr, cmp, size) != 0) return TRUE;
      if (timeout != INFINITE && GetTickCount() - start >= timeout) { SetLastError(ERROR_TIMEOUT); return FALSE; }
      if (spins < 64) { spins++; SwitchToThread(); } else Sleep(1);
    }
  }
}
__declspec(dllexport) VOID WINAPI w7_WakeByAddressAll(PVOID a) { w7log("w7_WakeByAddressAll\n");
  RESOLVE(WakeByAddress_t, L"api-ms-win-core-synch-l1-2-0.dll", "WakeByAddressAll");
  if (p_) p_(a);
}
__declspec(dllexport) VOID WINAPI w7_WakeByAddressSingle(PVOID a) { w7log("w7_WakeByAddressSingle\n");
  RESOLVE(WakeByAddress_t, L"api-ms-win-core-synch-l1-2-0.dll", "WakeByAddressSingle");
  if (p_) p_(a);
}

/* ------------------------------------------------------------------ */
/* bcryptprimitives!ProcessPrng                                        */
/* ------------------------------------------------------------------ */
typedef LONG (WINAPI *BCryptGenRandom_t)(void *, PUCHAR, ULONG, ULONG);
typedef BOOLEAN (WINAPI *RtlGenRandom_t)(PVOID, ULONG);
typedef BOOL (WINAPI *ProcessPrng_t)(PBYTE, SIZE_T);
/* Self-contained PRNG (xoshiro256**), seeded from clock/rdtsc/address entropy.
 * On Win7 both BCryptGenRandom and advapi32!SystemFunction036 (RtlGenRandom) end up in
 * bcrypt.dll, whose lazy init blocks on a threadpool wait that can never complete while
 * the loader lock is held (i.e. inside a TLS callback) -> deadlock.  This generator
 * never waits on other threads, so it is safe to call from DllMain/TLS callbacks. */
static unsigned long long g_rng_s[4];
static volatile LONG g_rng_inited = 0;
static unsigned long long rng_splitmix(unsigned long long *x) {
  unsigned long long z = (*x += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}
static void rng_seed(void) {
  unsigned long long x = 0;
  LARGE_INTEGER q; QueryPerformanceCounter(&q);
  x ^= (unsigned long long)q.QuadPart;
  x ^= ((unsigned long long)GetTickCount() << 32) ^ (unsigned long long)GetCurrentThreadId();
  x ^= __rdtsc();
  x ^= (unsigned long long)(unsigned long long)&x;
  x ^= (unsigned long long)(unsigned long long)&g_rng_s;
  for (int i = 0; i < 4; i++) g_rng_s[i] = rng_splitmix(&x);
}
static unsigned long long rng_rotl(unsigned long long x, int k) { return (x << k) | (x >> (64 - k)); }
static unsigned long long rng_next(void) {
  unsigned long long *s = g_rng_s;
  unsigned long long result = rng_rotl(s[1] * 5, 7) * 9;
  unsigned long long t = s[1] << 17;
  s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3];
  s[2] ^= t; s[3] = rng_rotl(s[3], 45);
  return result;
}
__declspec(dllexport) BOOL WINAPI w7_ProcessPrng(PBYTE data, SIZE_T len) {
  if (InterlockedCompareExchange(&g_rng_inited, 1, 0) == 0) rng_seed();
  while (len > 0) {
    unsigned long long v = rng_next();
    SIZE_T n = len < 8 ? len : 8;
    for (SIZE_T i = 0; i < n; i++) data[i] = ((PBYTE)&v)[i];
    data += n; len -= n;
  }
  return TRUE;
}

/* ------------------------------------------------------------------ */
/* kernel32 additions (Win8+)                                          */
/* ------------------------------------------------------------------ */
typedef VOID (WINAPI *GSTPAFT_t)(LPFILETIME);
__declspec(dllexport) VOID WINAPI w7_GetSystemTimePreciseAsFileTime(LPFILETIME ft) { w7log("w7_GetSystemTimePreciseAsFileTime\n");
  RESOLVE(GSTPAFT_t, L"kernel32.dll", "GetSystemTimePreciseAsFileTime");
  if (p_) { p_(ft); return; }
  GetSystemTimeAsFileTime(ft);
}

typedef DWORD (WINAPI *DiscardVirtualMemory_t)(PVOID, SIZE_T);
__declspec(dllexport) DWORD WINAPI w7_DiscardVirtualMemory(PVOID addr, SIZE_T size) { w7log("w7_DiscardVirtualMemory\n");
  RESOLVE(DiscardVirtualMemory_t, L"kernel32.dll", "DiscardVirtualMemory");
  if (p_) return p_(addr, size);
  /* MEM_RESET gives the same "contents may be discarded" semantics on Win7. */
  return VirtualAlloc(addr, size, MEM_RESET, PAGE_READWRITE) ? ERROR_SUCCESS : GetLastError();
}

typedef BOOL (WINAPI *PrefetchVirtualMemory_t)(HANDLE, ULONG_PTR, PVOID, ULONG);
__declspec(dllexport) BOOL WINAPI w7_PrefetchVirtualMemory(HANDLE h, ULONG_PTR n, PVOID e, ULONG f) { w7log("w7_PrefetchVirtualMemory\n");
  RESOLVE(PrefetchVirtualMemory_t, L"kernel32.dll", "PrefetchVirtualMemory");
  if (p_) return p_(h, n, e, f);
  return TRUE; /* advisory only */
}

typedef LONG (WINAPI *GetCurrentPackageFullName_t)(UINT32 *, PWSTR);
__declspec(dllexport) LONG WINAPI w7_GetCurrentPackageFullName(UINT32 *len, PWSTR name) {
  RESOLVE(GetCurrentPackageFullName_t, L"kernel32.dll", "GetCurrentPackageFullName");
  if (p_) return p_(len, name);
  (void)name; if (len) *len = 0;
  return 15700L; /* APPMODEL_ERROR_NO_PACKAGE */
}
typedef LONG (WINAPI *GetPackageFamilyName_t)(HANDLE, UINT32 *, PWSTR);
__declspec(dllexport) LONG WINAPI w7_GetPackageFamilyName(HANDLE h, UINT32 *len, PWSTR name) {
  RESOLVE(GetPackageFamilyName_t, L"kernel32.dll", "GetPackageFamilyName");
  if (p_) return p_(h, len, name);
  (void)name; if (len) *len = 0;
  return 15700L;
}

typedef BOOL (WINAPI *ProcInfo_t)(HANDLE, int, LPVOID, DWORD);
__declspec(dllexport) BOOL WINAPI w7_GetProcessInformation(HANDLE h, int cls, LPVOID info, DWORD size) {
  RESOLVE(ProcInfo_t, L"kernel32.dll", "GetProcessInformation");
  if (p_) return p_(h, cls, info, size);
  if (info && size) memset(info, 0, size);
  SetLastError(ERROR_NOT_SUPPORTED); return FALSE;
}
__declspec(dllexport) BOOL WINAPI w7_SetProcessInformation(HANDLE h, int cls, LPVOID info, DWORD size) {
  RESOLVE(ProcInfo_t, L"kernel32.dll", "SetProcessInformation");
  if (p_) return p_(h, cls, info, size);
  SetLastError(ERROR_NOT_SUPPORTED); return FALSE;
}
typedef BOOL (WINAPI *ThreadInfo_t)(HANDLE, int, LPVOID, DWORD);
__declspec(dllexport) BOOL WINAPI w7_SetThreadInformation(HANDLE h, int cls, LPVOID info, DWORD size) {
  RESOLVE(ThreadInfo_t, L"kernel32.dll", "SetThreadInformation");
  if (p_) return p_(h, cls, info, size);
  SetLastError(ERROR_NOT_SUPPORTED); return FALSE;
}
typedef BOOL (WINAPI *GetMit_t)(HANDLE, int, PVOID, SIZE_T);
__declspec(dllexport) BOOL WINAPI w7_GetProcessMitigationPolicy(HANDLE h, int pol, PVOID buf, SIZE_T len) {
  RESOLVE(GetMit_t, L"kernel32.dll", "GetProcessMitigationPolicy");
  if (p_) return p_(h, pol, buf, len);
  if (buf && len) memset(buf, 0, len);
  return TRUE; /* "no mitigations enabled" is the truthful answer on Win7 */
}
typedef BOOL (WINAPI *SetMit_t)(int, PVOID, SIZE_T);
__declspec(dllexport) BOOL WINAPI w7_SetProcessMitigationPolicy(int pol, PVOID buf, SIZE_T len) {
  RESOLVE(SetMit_t, L"kernel32.dll", "SetProcessMitigationPolicy");
  if (p_) return p_(pol, buf, len);
  return TRUE; /* hardening request ignored on Win7 */
}

typedef HANDLE (WINAPI *CreateFile2_t)(LPCWSTR, DWORD, DWORD, DWORD, LPVOID);
typedef struct {
  DWORD dwSize, dwFileAttributes, dwFileFlags, dwSecurityQosFlags;
  LPSECURITY_ATTRIBUTES lpSecurityAttributes; HANDLE hTemplateFile;
} W7_CREATEFILE2_EXTENDED_PARAMETERS;
__declspec(dllexport) HANDLE WINAPI w7_CreateFile2(LPCWSTR name, DWORD access, DWORD share, DWORD disp, LPVOID ext) {
  RESOLVE(CreateFile2_t, L"kernel32.dll", "CreateFile2");
  if (p_) return p_(name, access, share, disp, ext);
  {
    W7_CREATEFILE2_EXTENDED_PARAMETERS *e = (W7_CREATEFILE2_EXTENDED_PARAMETERS *)ext;
    DWORD flags = e ? (e->dwFileAttributes | e->dwFileFlags | e->dwSecurityQosFlags) : FILE_ATTRIBUTE_NORMAL;
    return CreateFileW(name, access, share, e ? e->lpSecurityAttributes : NULL, disp, flags, e ? e->hTemplateFile : NULL);
  }
}

/* ------------------------------------------------------------------ */
/* user32 additions (Win10)                                            */
/* ------------------------------------------------------------------ */
typedef UINT (WINAPI *GetDpiForWindow_t)(HWND);
__declspec(dllexport) UINT WINAPI w7_GetDpiForWindow(HWND h) { w7log("w7_GetDpiForWindow\n");
  RESOLVE(GetDpiForWindow_t, L"user32.dll", "GetDpiForWindow");
  if (p_) return p_(h);
  {
    HDC dc = GetDC(h); UINT dpi = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(h, dc);
    return dpi ? dpi : 96;
  }
}
typedef PVOID (WINAPI *SetThreadDpiAwarenessContext_t)(PVOID);
__declspec(dllexport) PVOID WINAPI w7_SetThreadDpiAwarenessContext(PVOID ctx) { w7log("w7_SetThreadDpiAwarenessContext\n");
  RESOLVE(SetThreadDpiAwarenessContext_t, L"user32.dll", "SetThreadDpiAwarenessContext");
  if (p_) return p_(ctx);
  return (PVOID)(LONG_PTR)-1; /* DPI_AWARENESS_CONTEXT_UNAWARE: "previous" value */
}

/* ------------------------------------------------------------------ */
/* api-ms-win-core-handle-l1-1-0                                       */
/* ------------------------------------------------------------------ */
__declspec(dllexport) BOOL WINAPI w7_CloseHandle(HANDLE h) { return CloseHandle(h); }
__declspec(dllexport) BOOL WINAPI w7_DuplicateHandle(HANDLE sp, HANDLE sh, HANDLE tp, LPHANDLE th, DWORD a, BOOL i, DWORD o) { return DuplicateHandle(sp, sh, tp, th, a, i, o); }
__declspec(dllexport) BOOL WINAPI w7_SetHandleInformation(HANDLE h, DWORD m, DWORD f) { return SetHandleInformation(h, m, f); }
typedef BOOL (WINAPI *CompareObjectHandles_t)(HANDLE, HANDLE);
typedef LONG (NTAPI *NtQueryObject_t)(HANDLE, int, PVOID, ULONG, PULONG);
__declspec(dllexport) BOOL WINAPI w7_CompareObjectHandles(HANDLE a, HANDLE b) { w7log("w7_CompareObjectHandles\n");
  RESOLVE(CompareObjectHandles_t, L"kernelbase.dll", "CompareObjectHandles");
  if (p_) return p_(a, b);
  if (a == b) return TRUE;
  {
    /* Same file object if both resolve to identical volume+file index. */
    BY_HANDLE_FILE_INFORMATION ia, ib;
    if (GetFileInformationByHandle(a, &ia) && GetFileInformationByHandle(b, &ib))
      return ia.dwVolumeSerialNumber == ib.dwVolumeSerialNumber && ia.nFileIndexHigh == ib.nFileIndexHigh && ia.nFileIndexLow == ib.nFileIndexLow;
  }
  return FALSE;
}

/* ------------------------------------------------------------------ */
/* api-ms-win-core-path-l1-1-0                                         */
/* ------------------------------------------------------------------ */
__declspec(dllexport) HRESULT WINAPI w7_PathCchCombineEx(PWSTR out, size_t cch, PCWSTR a, PCWSTR b, ULONG flags) {
  WCHAR tmp[MAX_PATH * 4];
  (void)flags;
  if (!out || cch == 0) return E_INVALIDARG;
  if (!PathCombineW(tmp, a, b)) return E_INVALIDARG;
  if (wcslen(tmp) + 1 > cch) { out[0] = 0; return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER); }
  wcscpy(out, tmp);
  return S_OK;
}
__declspec(dllexport) HRESULT WINAPI w7_PathCchRemoveBackslash(PWSTR p, size_t cch) {
  size_t n; (void)cch;
  if (!p) return E_INVALIDARG;
  n = wcslen(p);
  if (n > 0 && p[n - 1] == L'\\' && !(n == 3 && p[1] == L':')) { p[n - 1] = 0; return S_OK; }
  return S_FALSE;
}
__declspec(dllexport) HRESULT WINAPI w7_PathCchRemoveExtension(PWSTR p, size_t cch) {
  PWSTR ext; (void)cch;
  if (!p) return E_INVALIDARG;
  ext = PathFindExtensionW(p);
  if (ext && *ext) { *ext = 0; return S_OK; }
  return S_FALSE;
}
__declspec(dllexport) HRESULT WINAPI w7_PathCchRemoveFileSpec(PWSTR p, size_t cch) {
  (void)cch;
  if (!p) return E_INVALIDARG;
  return PathRemoveFileSpecW(p) ? S_OK : S_FALSE;
}
__declspec(dllexport) HRESULT WINAPI w7_PathCchSkipRoot(PCWSTR p, PCWSTR *end) {
  PCWSTR r;
  if (!p || !end) return E_INVALIDARG;
  r = PathSkipRootW(p);
  if (!r) return E_INVALIDARG;
  *end = r;
  return S_OK;
}

/* ------------------------------------------------------------------ */
/* api-ms-win-shcore-scaling-l1-1-1                                    */
/* ------------------------------------------------------------------ */
typedef HRESULT (WINAPI *GetDpiForMonitor_t)(HMONITOR, int, UINT *, UINT *);
__declspec(dllexport) HRESULT WINAPI w7_GetDpiForMonitor(HMONITOR mon, int type, UINT *x, UINT *y) { w7log("w7_GetDpiForMonitor\n");
  RESOLVE(GetDpiForMonitor_t, L"shcore.dll", "GetDpiForMonitor");
  if (p_) return p_(mon, type, x, y);
  {
    HDC dc = GetDC(NULL);
    UINT dx = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96, dy = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(NULL, dc);
    if (x) *x = dx ? dx : 96;
    if (y) *y = dy ? dy : 96;
  }
  return S_OK;
}
typedef HRESULT (WINAPI *SetProcessDpiAwareness_t)(int);
__declspec(dllexport) HRESULT WINAPI w7_SetProcessDpiAwareness(int v) { w7log("w7_SetProcessDpiAwareness\n");
  RESOLVE(SetProcessDpiAwareness_t, L"shcore.dll", "SetProcessDpiAwareness");
  if (p_) return p_(v);
  if (v == 0) return S_OK;
  return SetProcessDPIAware() ? S_OK : E_ACCESSDENIED;
}

/* ------------------------------------------------------------------ */
/* api-ms-win-core-com-l1-1-0  (all exist in ole32 on Win7)            */
/* ------------------------------------------------------------------ */
__declspec(dllexport) ULONG WINAPI w7_CoAddRefServerProcess(void) { return CoAddRefServerProcess(); }
__declspec(dllexport) ULONG WINAPI w7_CoReleaseServerProcess(void) { return CoReleaseServerProcess(); }
__declspec(dllexport) HRESULT WINAPI w7_CoCreateFreeThreadedMarshaler(LPUNKNOWN o, LPUNKNOWN *m) { return CoCreateFreeThreadedMarshaler(o, m); }
__declspec(dllexport) HRESULT WINAPI w7_CoCreateInstance(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *p) { return CoCreateInstance(c, o, ctx, i, p); }
__declspec(dllexport) HRESULT WINAPI w7_CoInitializeEx(LPVOID r, DWORD m) { w7log("w7_CoInitializeEx\n"); return CoInitializeEx(r, m); }
__declspec(dllexport) HRESULT WINAPI w7_CoRegisterClassObject(REFCLSID c, LPUNKNOWN u, DWORD ctx, DWORD f, LPDWORD reg) { return CoRegisterClassObject(c, u, ctx, f, reg); }
__declspec(dllexport) HRESULT WINAPI w7_CoResumeClassObjects(void) { return CoResumeClassObjects(); }
__declspec(dllexport) HRESULT WINAPI w7_CoRevokeClassObject(DWORD r) { return CoRevokeClassObject(r); }
__declspec(dllexport) LPVOID WINAPI w7_CoTaskMemAlloc(SIZE_T n) { w7log("w7_CoTaskMemAlloc\n"); return CoTaskMemAlloc(n); }
__declspec(dllexport) VOID WINAPI w7_CoTaskMemFree(LPVOID p) { w7log("w7_CoTaskMemFree\n"); CoTaskMemFree(p); }
__declspec(dllexport) VOID WINAPI w7_CoUninitialize(void) { CoUninitialize(); }
__declspec(dllexport) HRESULT WINAPI w7_IIDFromString(LPCOLESTR s, LPIID i) { return IIDFromString(s, i); }

/* ------------------------------------------------------------------ */
/* WinRT surface: not present on Win7, report "not implemented"        */
/* ------------------------------------------------------------------ */
typedef HRESULT (WINAPI *RoGAF_t)(void *, REFIID, void **);
__declspec(dllexport) HRESULT WINAPI w7_RoGetActivationFactory(void *cls, REFIID iid, void **out) {
  RESOLVE(RoGAF_t, L"combase.dll", "RoGetActivationFactory");
  if (p_) return p_(cls, iid, out);
  if (out) *out = NULL; return E_NOTIMPL;
}
typedef HRESULT (WINAPI *RoRAF_t)(void *, void *, UINT32, void *);
__declspec(dllexport) HRESULT WINAPI w7_RoRegisterActivationFactories(void *a, void *b, UINT32 c, void *d) {
  RESOLVE(RoRAF_t, L"combase.dll", "RoRegisterActivationFactories");
  if (p_) return p_(a, b, c, d);
  return E_NOTIMPL;
}
typedef void (WINAPI *RoRevoke_t)(void *);
__declspec(dllexport) void WINAPI w7_RoRevokeActivationFactories(void *a) {
  RESOLVE(RoRevoke_t, L"combase.dll", "RoRevokeActivationFactories");
  if (p_) p_(a);
}
typedef HRESULT (WINAPI *RoInit_t)(int);
__declspec(dllexport) HRESULT WINAPI w7_RoInitialize(int t) {
  RESOLVE(RoInit_t, L"combase.dll", "RoInitialize");
  if (p_) return p_(t);
  return CoInitializeEx(NULL, t == 1 ? COINIT_MULTITHREADED : COINIT_APARTMENTTHREADED);
}
typedef void (WINAPI *RoUninit_t)(void);
__declspec(dllexport) void WINAPI w7_RoUninitialize(void) {
  RESOLVE(RoUninit_t, L"combase.dll", "RoUninitialize");
  if (p_) p_(); else CoUninitialize();
}
typedef BOOL (WINAPI *RoOE_t)(HRESULT, void *);
__declspec(dllexport) BOOL WINAPI w7_RoOriginateError(HRESULT hr, void *msg) {
  RESOLVE(RoOE_t, L"combase.dll", "RoOriginateError");
  if (p_) return p_(hr, msg);
  return FALSE;
}
typedef BOOL (WINAPI *RoOEW_t)(HRESULT, UINT, PCWSTR);
__declspec(dllexport) BOOL WINAPI w7_RoOriginateErrorW(HRESULT hr, UINT len, PCWSTR msg) {
  RESOLVE(RoOEW_t, L"combase.dll", "RoOriginateErrorW");
  if (p_) return p_(hr, len, msg);
  return FALSE;
}

/* HSTRING emulation: a small heap block holding length + UTF-16 copy.
 * Only used on Win7 where no WinRT component can consume them anyway. */
typedef struct { UINT32 len; WCHAR buf[1]; } W7_HSTRING;
typedef HRESULT (WINAPI *WCS_t)(PCWSTR, UINT32, void **);
__declspec(dllexport) HRESULT WINAPI w7_WindowsCreateString(PCWSTR src, UINT32 len, void **out) {
  RESOLVE(WCS_t, L"combase.dll", "WindowsCreateString");
  if (p_) return p_(src, len, out);
  if (!out) return E_INVALIDARG;
  if (len == 0) { *out = NULL; return S_OK; }
  {
    W7_HSTRING *s = (W7_HSTRING *)HeapAlloc(GetProcessHeap(), 0, sizeof(W7_HSTRING) + len * sizeof(WCHAR));
    if (!s) return E_OUTOFMEMORY;
    s->len = len; memcpy(s->buf, src, len * sizeof(WCHAR)); s->buf[len] = 0; *out = s;
  }
  return S_OK;
}
typedef HRESULT (WINAPI *WDS_t)(void *);
__declspec(dllexport) HRESULT WINAPI w7_WindowsDeleteString(void *s) {
  RESOLVE(WDS_t, L"combase.dll", "WindowsDeleteString");
  if (p_) return p_(s);
  if (s) HeapFree(GetProcessHeap(), 0, s);
  return S_OK;
}
typedef PCWSTR (WINAPI *WGSRB_t)(void *, UINT32 *);
__declspec(dllexport) PCWSTR WINAPI w7_WindowsGetStringRawBuffer(void *s, UINT32 *len) {
  RESOLVE(WGSRB_t, L"combase.dll", "WindowsGetStringRawBuffer");
  if (p_) return p_(s, len);
  if (!s) { if (len) *len = 0; return L""; }
  if (len) *len = ((W7_HSTRING *)s)->len;
  return ((W7_HSTRING *)s)->buf;
}
typedef BOOL (WINAPI *WISE_t)(void *);
__declspec(dllexport) BOOL WINAPI w7_WindowsIsStringEmpty(void *s) {
  RESOLVE(WISE_t, L"combase.dll", "WindowsIsStringEmpty");
  if (p_) return p_(s);
  return !s || ((W7_HSTRING *)s)->len == 0;
}
typedef HRESULT (WINAPI *WSHEN_t)(void *, BOOL *);
__declspec(dllexport) HRESULT WINAPI w7_WindowsStringHasEmbeddedNull(void *s, BOOL *has) {
  RESOLVE(WSHEN_t, L"combase.dll", "WindowsStringHasEmbeddedNull");
  if (p_) return p_(s, has);
  if (!has) return E_INVALIDARG;
  *has = FALSE;
  if (s) { UINT32 i; for (i = 0; i < ((W7_HSTRING *)s)->len; i++) if (((W7_HSTRING *)s)->buf[i] == 0) { *has = TRUE; break; } }
  return S_OK;
}

/* ------------------------------------------------------------------ */
/* OpenCode / Rune / Bun additions                                     */
/* ------------------------------------------------------------------ */
/* ntdll (Win8+) */
__declspec(dllexport) LONG WINAPI w7_RtlWaitOnAddress(volatile VOID *addr, PVOID cmp, SIZE_T size, void *timeout) { w7log("w7_RtlWaitOnAddress\n");
  DWORD ms = INFINITE;
  if (timeout) {
    LONGLONG t = *(LONGLONG *)timeout; /* 100ns units, negative = relative */
    if (t < 0) { LONGLONG v = (-t) / 10000; ms = v > 0x7FFFFFFEu ? 0x7FFFFFFEu : (DWORD)v; }
    else ms = 0;
  }
  return w7_WaitOnAddress(addr, cmp, size, ms) ? 0 : 0x102; /* STATUS_SUCCESS / STATUS_TIMEOUT */
}
__declspec(dllexport) VOID WINAPI w7_RtlWakeAddressAll(PVOID a) { w7log("w7_RtlWakeAddressAll\n"); w7_WakeByAddressAll(a); }
__declspec(dllexport) VOID WINAPI w7_RtlWakeAddressSingle(PVOID a) { w7log("w7_RtlWakeAddressSingle\n"); w7_WakeByAddressSingle(a); }

typedef BOOLEAN (NTAPI *RtlAddFunctionTable_t)(PVOID, DWORD, DWORD64);
typedef BOOLEAN (NTAPI *RtlDeleteFunctionTable_t)(PVOID);
__declspec(dllexport) DWORD WINAPI w7_RtlAddGrowableFunctionTable(PVOID *DynamicTable, PVOID FunctionTable, DWORD EntryCount, DWORD MaximumEntryCount, ULONG_PTR RangeBase, ULONG_PTR RangeEnd) { w7log("w7_RtlAddGrowableFunctionTable\n");
  RESOLVE(RtlAddFunctionTable_t, L"ntdll.dll", "RtlAddFunctionTable");
  (void)MaximumEntryCount; (void)RangeEnd;
  if (!p_) return 0xC0000001u; /* STATUS_UNSUCCESSFUL */
  if (p_(FunctionTable, EntryCount, (DWORD64)RangeBase)) {
    if (DynamicTable) *DynamicTable = FunctionTable;
    return 0;
  }
  return 0xC0000001u;
}
__declspec(dllexport) DWORD WINAPI w7_RtlGrowFunctionTable(PVOID DynamicTable, DWORD NewEntryCount) {
  (void)DynamicTable; (void)NewEntryCount;
  return 0; /* registered once with max entry count; growth is a no-op */
}
__declspec(dllexport) VOID WINAPI w7_RtlDeleteGrowableFunctionTable(PVOID DynamicTable, DWORD EntryCount) {
  RESOLVE(RtlDeleteFunctionTable_t, L"ntdll.dll", "RtlDeleteFunctionTable");
  (void)EntryCount;
  if (p_ && DynamicTable) p_(DynamicTable);
}

/* ConPTY (Win10 1809+) - not available; report failure */
__declspec(dllexport) HRESULT WINAPI w7_CreatePseudoConsole(COORD size, HANDLE hIn, HANDLE hOut, DWORD flags, void **phPC) {
  (void)size; (void)hIn; (void)hOut; (void)flags;
  if (phPC) *phPC = NULL;
  return E_NOTIMPL;
}
__declspec(dllexport) HRESULT WINAPI w7_ResizePseudoConsole(void *hPC, COORD size) {
  (void)hPC; (void)size;
  return E_NOTIMPL;
}
__declspec(dllexport) VOID WINAPI w7_ClosePseudoConsole(void *hPC) { (void)hPC; }

/* kernel32 (Win8+) */
typedef VOID (WINAPI *GCTSL_t)(PULONG_PTR, PULONG_PTR);
__declspec(dllexport) VOID WINAPI w7_GetCurrentThreadStackLimits(PULONG_PTR low, PULONG_PTR high) { w7log("w7_GetCurrentThreadStackLimits\n");
  RESOLVE(GCTSL_t, L"kernel32.dll", "GetCurrentThreadStackLimits");
  if (p_) { p_(low, high); return; }
  {
    /* x64 TEB: +0x08 StackBase, +0x10 StackLimit */
    void *teb = (void *)__readgsqword(0x30);
    if (low) *low = (ULONG_PTR) * (void **)((char *)teb + 0x10);
    if (high) *high = (ULONG_PTR) * (void **)((char *)teb + 0x08);
  }
}
typedef HRESULT (WINAPI *STD_t)(HANDLE, PCWSTR);
__declspec(dllexport) HRESULT WINAPI w7_SetThreadDescription(HANDLE h, PCWSTR desc) { w7log("w7_SetThreadDescription\n");
  RESOLVE(STD_t, L"kernel32.dll", "SetThreadDescription");
  if (p_) return p_(h, desc);
  (void)h; (void)desc;
  return S_OK; /* no-op on Win7 */
}
typedef HRESULT (WINAPI *GTD_t)(HANDLE, PWSTR *);
__declspec(dllexport) HRESULT WINAPI w7_GetThreadDescription(HANDLE h, PWSTR *desc) { w7log("w7_GetThreadDescription\n");
  RESOLVE(GTD_t, L"kernel32.dll", "GetThreadDescription");
  if (p_) return p_(h, desc);
  if (desc) {
    PWSTR e = (PWSTR)LocalAlloc(LPTR, sizeof(WCHAR));
    *desc = e ? e : NULL;
  }
  return S_OK;
}

/* user32 DPI (Win10) */
typedef BOOL (WINAPI *AWRED_t)(LPRECT, DWORD, BOOL, DWORD, UINT);
__declspec(dllexport) BOOL WINAPI w7_AdjustWindowRectExForDpi(LPRECT r, DWORD style, BOOL menu, DWORD ex, UINT dpi) {
  RESOLVE(AWRED_t, L"user32.dll", "AdjustWindowRectExForDpi");
  if (p_) return p_(r, style, menu, ex, dpi);
  (void)dpi;
  return AdjustWindowRectEx(r, style, menu, ex);
}
typedef int (WINAPI *GSMFD_t)(int, UINT);
__declspec(dllexport) int WINAPI w7_GetSystemMetricsForDpi(int idx, UINT dpi) { w7log("w7_GetSystemMetricsForDpi\n");
  RESOLVE(GSMFD_t, L"user32.dll", "GetSystemMetricsForDpi");
  if (p_) return p_(idx, dpi);
  (void)dpi;
  return GetSystemMetrics(idx);
}

/* powrprof (Win8+) */
typedef ULONG (WINAPI *PRSRN_t)(DWORD, HANDLE, void **);
__declspec(dllexport) ULONG WINAPI w7_PowerRegisterSuspendResumeNotification(DWORD flags, HANDLE rec, void **handle) { w7log("w7_PowerRegisterSuspendResumeNotification\n");
  RESOLVE(PRSRN_t, L"powrprof.dll", "PowerRegisterSuspendResumeNotification");
  if (p_) return p_(flags, rec, handle);
  (void)flags; (void)rec;
  if (handle) *handle = (void *)(ULONG_PTR)1; /* dummy: notifications simply never fire */
  return 0;
}

/* combase (Win8+) */
typedef HRESULT (WINAPI *CIMU_t)(void **);
__declspec(dllexport) HRESULT WINAPI w7_CoIncrementMTAUsage(void **cookie) { w7log("w7_CoIncrementMTAUsage\n");
  HRESULT hr;
  RESOLVE(CIMU_t, L"combase.dll", "CoIncrementMTAUsage");
  if (p_) return p_(cookie);
  hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
  if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return hr;
  if (cookie) *cookie = (void *)(ULONG_PTR)1;
  return S_OK;
}

/* ------------------------------------------------------------------ */
/* AFD_POLL synchronous-completion fix (Win7 kernel quirk)              */
/*                                                                      */
/* Bun submits IOCTL_AFD_POLL through NtDeviceIoControlFile on a shared */
/* AFD helper handle bound to its IOCP. When an event is already ready  */
/* (data pending on a socket) Win7 completes the IRP synchronously and  */
/* returns STATUS_SUCCESS, but -- unlike Win10 -- it does NOT fill the  */
/* IOSB / AFD_POLL_INFO before returning; the buffers only get the real */
/* result when the completion packet is dequeued. Bun reads them right  */
/* after the syscall, sees the stale request mask (0x99 incl. ABORT)    */
/* and tears the connection down. This hook fills in the fired events   */
/* immediately (probing with select()) so the state matches Win10.     */
/* ------------------------------------------------------------------ */
typedef long W7_NTSTATUS;
extern void w7logv(const char *tag, long long a, int hexa, long long b, int hexb, long long c, int hexc);
static unsigned long g_afd_ssn = 0;
static volatile long g_afd_owner = 0;

__attribute__((naked)) static W7_NTSTATUS w7_afd_syscall(HANDLE a1, HANDLE a2, void *a3, void *a4,
    void *a5, unsigned long a6, void *a7, unsigned long a8, void *a9, unsigned long a10, unsigned long ssn)
{
  __asm__ __volatile__(
    "mov %rcx, %r10\n\t"
    "mov 0x58(%rsp), %eax\n\t"
    "syscall\n\t"
    "ret\n\t");
}

typedef struct { unsigned int count; unsigned long long h[64]; } W7_FDS;
typedef int (WINAPI *w7_select_t)(int, W7_FDS *, W7_FDS *, W7_FDS *, void *);
typedef int (WINAPI *w7_recv_t)(unsigned long long, char *, int, int);
typedef int (WINAPI *w7_getsockopt_t)(unsigned long long, int, int, char *, int *);
typedef int (WINAPI *w7_getlasterr_t)(void);

static int w7_fdhas(W7_FDS *s, unsigned long long h) {
  unsigned int i;
  for (i = 0; i < s->count; i++) if (s->h[i] == h) return 1;
  return 0;
}

static unsigned long w7_afd_probe_events(unsigned long long sock, unsigned long want) {
  static w7_select_t psel; static w7_recv_t precv; static w7_getsockopt_t pgetopt; static w7_getlasterr_t perr;
  W7_FDS rs, ws, es;
  struct { long long sec, usec; } tv;
  int r, listening = 0, llen = 4;
  unsigned long fired = 0;
  if (!psel) {
    HMODULE w = GetModuleHandleW(L"ws2_32.dll"); if (!w) w = LoadLibraryW(L"ws2_32.dll");
    if (!w) return 0;
    psel = (w7_select_t)GetProcAddress(w, "select");
    precv = (w7_recv_t)GetProcAddress(w, "recv");
    pgetopt = (w7_getsockopt_t)GetProcAddress(w, "getsockopt");
    perr = (w7_getlasterr_t)GetProcAddress(w, "WSAGetLastError");
    if (!psel || !precv || !pgetopt) return 0;
  }
  rs.count = 0; ws.count = 0; es.count = 0;
  if (want & 0x9B) { rs.count = 1; rs.h[0] = sock; }       /* RECV|OOB|DISC|ABORT|ACCEPT */
  if (want & 0x04) { ws.count = 1; ws.h[0] = sock; }       /* SEND */
  if (want & 0x102) { es.count = 1; es.h[0] = sock; }      /* OOB | CONNECT_FAIL */
  tv.sec = 0; tv.usec = 0;
  r = psel(0, &rs, &ws, &es, &tv);
  if (r <= 0) return 0;
  if (w7_fdhas(&rs, sock)) {
    pgetopt(sock, 0xffff, 2 /*SO_ACCEPTCONN*/, (char *)&listening, &llen);
    if (listening) fired |= want & 0x80;
    else {
      fired |= want & 0x01;
      if (want & 0x18) {
        char b; int n = precv(sock, &b, 1, 2 /*MSG_PEEK*/);
        if (n == 0) fired |= want & 0x08;
        else if (n < 0 && perr) {
          int e = perr();
          if (e == 10054 || e == 10053 || e == 10052) { fired &= ~0x01UL; fired |= want & 0x10; }
        }
      }
    }
  }
  if (w7_fdhas(&ws, sock)) fired |= want & 0x04;
  if (w7_fdhas(&es, sock)) fired |= (want & 0x100) | (want & 0x02);
  return fired;
}

/* ------------------------------------------------------------------ */
/* recv() flag 0x20 (MSG_PUSH_IMMEDIATE) fix                            */
/* Win7 AFD rejects WSARecv/recv with dwFlags=0x20 -> WSAEOPNOTSUPP     */
/* (10045); Win10 accepts it. Bun calls recv() with flags=0x20.         */
/* Bun resolves recv through a pointer slot at CLI RVA 0x69AD798        */
/* (call qword [rip+0x6640066] at 0x36d72c); once the slot has been     */
/* resolved to ws2_32!recv, swap it for a wrapper that drops bit 0x20.  */
/* ------------------------------------------------------------------ */
typedef int (WINAPI *w7_recv4_t)(unsigned long long, char *, int, int);
static w7_recv4_t g_real_recv = 0;
static int w7_recv_patch_state = 0;

static int WINAPI w7_recv_hook(unsigned long long s, char *buf, int len, int flags) {
  int r, fl = flags, err = 0;
  if (flags & 0x20) flags &= ~0x20;
  r = g_real_recv(s, buf, len, flags);
  if (r < 0) err = (int)GetLastError();
#ifndef W7_NOLOG
  { static int n; if (n < 40) { n++; w7logv("RECVHOOK s fl r", (long long)s, 1, fl, 1, r, 0); w7logv("RECVHOOK err", err, 0, len, 0, 0, 0); } }
#endif
  return r;
}

static unsigned long long w7_mod_size(unsigned char *m) {
  unsigned long e = *(unsigned long *)(m + 0x3c);
  return (unsigned long long)*(unsigned long *)(m + e + 24 + 56);   /* OptionalHeader.SizeOfImage (DWORD!) */
}

static int w7_mod_has(unsigned char *m, unsigned long rva) {
  return (unsigned long long)rva + 8 < w7_mod_size(m);
}

static void w7_try_patch_recv(void) {
  unsigned char *m; void **slotp; void *slot; unsigned long long sz; HMODULE w; void *precv;
  if (w7_recv_patch_state) return;
  m = (unsigned char *)GetModuleHandleW(NULL);
  if (!m) { w7_recv_patch_state = -1; return; }
  sz = w7_mod_size(m);
#ifndef W7_NOLOG
  w7logv("RECVCHK base size", (long long)(unsigned long long)m, 1, (long long)sz, 1, (long long)*(unsigned long *)(m + 0x3c), 1);
#endif
  if (!w7_mod_has(m, 0x69AD798)) { w7_recv_patch_state = -1; return; }
  slotp = (void **)(m + 0x69AD798);
  slot = *slotp;
  if (!slot) return;                       /* not resolved yet; retry later */
  w = GetModuleHandleW(L"ws2_32.dll");
  if (!w) return;
  precv = (void *)GetProcAddress(w, "recv");
  if (!precv) return;
  sz = w7_mod_size(m);
  /* bun binds the slot either directly to ws2_32!recv or to its own internal thunk */
  if (slot == precv || (slot >= (void *)m && slot < (void *)(m + sz))) {
    g_real_recv = (w7_recv4_t)slot;
    *slotp = (void *)&w7_recv_hook;
    w7_recv_patch_state = 1;
    w7logv("RECV_FIX patched orig", (long long)slot, 1, 0, 0, 0, 0);
  } else {
    static int logged;
    if (!logged) { logged = 1; w7logv("RECV_FIX slot other", (long long)slot, 1, (long long)precv, 1, 0, 0); }
  }
}

static int w7_ws2fix_done = 0;
static void w7_install_ws2_fix(void);

static W7_NTSTATUS NTAPI w7_afd_hook(HANDLE fh, HANDLE ev, void *apcr, void *ctx, void *iosb,
    unsigned long code, void *inb, unsigned long inl, void *outb, unsigned long outl)
{
  W7_NTSTATUS st;
  if (!w7_ws2fix_done) w7_install_ws2_fix();
  st = w7_afd_syscall(fh, ev, apcr, ctx, iosb, code, inb, inl, outb, outl, g_afd_ssn);
#ifndef W7_NOLOG
  { static int dcnt; if (dcnt < 300) { dcnt++; w7logv("AFDCALL code st", (long long)code, 1, (long long)st, 1, 0, 0); } }
#endif
  w7_try_patch_recv();
  if (code == 0x12017u) {
    w7logv("AFD_RECV inl st b0", (long long)inl, 1, (long long)st, 1, inb ? *(long long *)inb : 0, 1);
    w7logv("AFD_RECV b1 b2 b3", inb ? *((long long *)inb + 1) : 0, 1, inb ? *((long long *)inb + 2) : 0, 1, inb ? *((long long *)inb + 3) : 0, 1);
  }
  if (st == 0 && code == 0x12024u && inb && inb == outb && outl >= 0x20) {
    unsigned char *p = (unsigned char *)outb;
    unsigned long n = *(unsigned long *)(p + 8);
    if (n >= 1) {
      unsigned long long sh = *(unsigned long long *)(p + 0x10);
      unsigned long want = *(unsigned long *)(p + 0x18);
      unsigned long fired;
      long tid = (long)__readgsqword(0x48);
      int spins = 0;
      if (g_afd_owner == tid) return st;               /* reentrant (select helper) */
      while (InterlockedCompareExchange(&g_afd_owner, tid, 0) != 0) {
        if (g_afd_owner == tid) return st;
        if (++spins > 2000) return st;
        Sleep(0);
      }
      fired = w7_afd_probe_events(sh, want);
      g_afd_owner = 0;
      w7logv("AFD_FIX fired want sock", (long long)fired, 1, (long long)want, 1, (long long)sh, 1);
      *(unsigned long *)(p + 0x18) = fired;
      *(unsigned long *)(p + 0x1c) = 0;
      *(unsigned long *)(p + 8) = fired ? 1 : 0;
      if (iosb) { *(long long *)iosb = 0; *((unsigned long long *)iosb + 1) = 0; }
    }
  }
  return st;
}

/* ------------------------------------------------------------------ */
/* ws2_32!WSARecv inline hook: Win7 ws2_32 rejects MSG_PUSH_IMMEDIATE  */
/* (0x20) with WSAEOPNOTSUPP (10045) before reaching AFD.  Bun calls   */
/* ws2_32!WSARecv directly (bypassing GetProcAddress), so patch its    */
/* prologue and strip bit 0x20 from *lpFlags in a tiny emitted stub.   */
/* ------------------------------------------------------------------ */
static void w7_install_ws2_fix(void) {
  HMODULE w;
  unsigned char *orig, *page;
  static const unsigned char expect[15] = {0x48,0x89,0x5C,0x24,0x08, 0x48,0x89,0x6C,0x24,0x10, 0x48,0x89,0x74,0x24,0x18};
  int i;
  DWORD oldp;
  if (w7_ws2fix_done) return;
  w7log("WS2INL called\n");
  w = GetModuleHandleW(L"ws2_32.dll");
  if (!w) return;                          /* retried later from the AFD hook */
  orig = (unsigned char *)GetProcAddress(w, "WSARecv");
  if (!orig) return;
  w7_ws2fix_done = 1;
  w7logv("WS2INL orig b0 b8", (long long)orig, 1, *(unsigned long long *)orig, 1, *(unsigned long long *)(orig + 8), 1);
  for (i = 0; i < 15; i++) if (orig[i] != expect[i]) { w7log("WS2INL prologue mismatch\n"); return; }
  page = (unsigned char *)VirtualAlloc(0, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
  if (!page) { w7log("WS2INL alloc fail\n"); return; }
  {
    unsigned char *tramp = page;       /* 15 copied bytes + abs jmp back to orig+15 */
    unsigned char *stub = page + 0x40; /* flag strip + abs jmp to tramp */
    unsigned long long a;
    int p = 0;
    for (i = 0; i < 15; i++) tramp[i] = orig[i];
    a = (unsigned long long)(unsigned long long)(orig + 15);
    tramp[15] = 0x48; tramp[16] = 0xB8;
    for (i = 0; i < 8; i++) tramp[17 + i] = (unsigned char)(a >> (8 * i));
    tramp[25] = 0xFF; tramp[26] = 0xE0;
    /* mov rax, [rsp+0x28] (lpFlags is 5th arg); test rax, rax; jz +6; and dword [rax], ~0x20; jmp tramp */
    stub[p++] = 0x48; stub[p++] = 0x8B; stub[p++] = 0x44; stub[p++] = 0x24; stub[p++] = 0x28;
    stub[p++] = 0x48; stub[p++] = 0x85; stub[p++] = 0xC0;
    stub[p++] = 0x74; stub[p++] = 0x06;
    stub[p++] = 0x81; stub[p++] = 0x20; stub[p++] = 0xDF; stub[p++] = 0xFF; stub[p++] = 0xFF; stub[p++] = 0xFF;
    a = (unsigned long long)(unsigned long long)tramp;
    stub[p++] = 0x48; stub[p++] = 0xB8;
    for (i = 0; i < 8; i++) stub[p++] = (unsigned char)(a >> (8 * i));
    stub[p++] = 0xFF; stub[p++] = 0xE0;
    if (!VirtualProtect(orig, 15, PAGE_EXECUTE_READWRITE, &oldp)) return;
    orig[0] = 0x48; orig[1] = 0xB8;
    a = (unsigned long long)(unsigned long long)stub;
    for (i = 0; i < 8; i++) orig[2 + i] = (unsigned char)(a >> (8 * i));
    orig[10] = 0xFF; orig[11] = 0xE0;
    orig[12] = 0x90; orig[13] = 0x90; orig[14] = 0x90;
    VirtualProtect(orig, 15, oldp, &oldp);
    FlushInstructionCache(GetCurrentProcess(), orig, 15);
    w7log("WS2INL installed\n");
  }
}

/* ------------------------------------------------------------------ */
/* Auto-stage the shim next to the CLI copy made by opencode-desktop.  */
/* The desktop shell copies opencode-cli.exe into                       */
/*   %APPDATA%\rune-opencode.stable\cli\<ver>-x64-<hash>\               */
/* and runs it from there.  That copy cannot find win7compat.dll in the */
/* app folder, so we IAT-hook CreateProcessW inside the desktop shell   */
/* and copy our own DLL beside the staged opencode-cli.exe just before  */
/* spawning it.  Everything happens inside the already-running shell,   */
/* no user action needed.                                               */
/* ------------------------------------------------------------------ */
typedef BOOL (WINAPI *w7_cpw_t)(LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES,
    BOOL, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
static w7_cpw_t g_real_cpw = 0;

static int w7_streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int w7_wcsieq(const wchar_t *a, const wchar_t *b) {
  while (*a && *b) { wchar_t x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x != y) return 0; a++; b++; }
  return *a == *b;
}

static const wchar_t *w7_base_name(const wchar_t *p) {
  const wchar_t *b = p, *q;
  for (q = p; *q; q++) if (*q == L'\\' || *q == L'/') b = q + 1;
  return b;
}

static int w7_is_desktop_shell(void) {
  wchar_t path[600];
  DWORD n = GetModuleFileNameW(NULL, path, 600);
  if (!n || n >= 600) return 0;
  return w7_wcsieq(w7_base_name(path), L"opencode-desktop.exe");
}

static char *w7_appc(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *w7_appw(char *p, const wchar_t *w, const wchar_t *stop) {
  while (w && *w && (!stop || *w != *stop)) {
    wchar_t c = *w++;
    *p++ = (c >= 32 && c < 127) ? (char)c : '?';
  }
  return p;
}

/* Copy our own DLL next to the staged opencode-cli.exe (dst_exe is the full
   path of the staged CLI).  Small stack frames only (see note above). */
static void w7_copy_shim_beside(const wchar_t *exe) {
  wchar_t dst[300], self[300];
  wchar_t *p;
  DWORD n;
  HMODULE hself;
  if (!exe || !exe[0]) return;
  if (!w7_wcsieq(w7_base_name(exe), L"opencode-cli.exe")) return;
  if (wcslen(exe) >= 290) return;
  wcscpy(dst, exe);
  p = (wchar_t *)w7_base_name(dst);
  if (p == dst) { w7log("STAGE nodir2\n"); return; }   /* no directory part */
  *p = 0;
  wcscat(dst, L"win7compat.dll");
  hself = GetModuleHandleW(L"win7compat.dll");
  if (!hself) {
    if (!GetModuleHandleExW(0x4 /*FROM_ADDRESS*/ | 0x2 /*UNCHANGED_REFCOUNT*/, (LPCWSTR)&w7_copy_shim_beside, &hself)) return;
  }
  n = GetModuleFileNameW(hself, self, 300);
  if (!n || n >= 300) return;
  {
    WIN32_FILE_ATTRIBUTE_DATA fs, fd;
    DWORD e = GetLastError();
    if (GetFileAttributesExW(self, GetFileExInfoStandard, &fs) &&
        GetFileAttributesExW(dst, GetFileExInfoStandard, &fd) &&
        fs.nFileSizeLow == fd.nFileSizeLow && fs.nFileSizeHigh == fd.nFileSizeHigh) {
      SetLastError(e);
      return;
    }
    if (CopyFileW(self, dst, FALSE)) {
      w7log("STAGECOPY ok\n");
    } else {
      w7logv("STAGECOPY fail", GetLastError(), 0, 0, 0, 0, 0);
    }
    SetLastError(e);
  }
}

static void w7_stage_ensure(LPCWSTR app, LPWSTR cmd, LPCWSTR cwd) {
  /* Keep this frame under 4 KB so the compiler does not emit a stack probe
     (__chkstk) which would drag libmingwex into the freestanding build. */
  wchar_t exe[300], tmp[300];
  const wchar_t *base;
  if (app && *app) {
    if (wcslen(app) >= 290) return;
    wcscpy(exe, app);
  } else if (cmd) {
    const wchar_t *q = cmd; int k = 0;
    while (*q == L' ' || *q == L'\t') q++;
    if (*q == L'"') { q++; while (*q && *q != L'"' && k < 289) exe[k++] = *q++; }
    else { while (*q && *q != L' ' && *q != L'\t' && k < 289) exe[k++] = *q++; }
    exe[k] = 0;
  } else return;
  if (!exe[0]) return;
  base = w7_base_name(exe);
  if (!w7_wcsieq(base, L"opencode-cli.exe")) {
    char lb[120], *p2 = lb;
    p2 = w7_appc(p2, "CPW-notcli ");
    p2 = w7_appw(p2, base, 0);
    *p2++ = '\n'; *p2 = 0;
    w7log(lb);
    return;
  }
  /* Relative exe name: resolve against the child's working directory or ours. */
  if (base == exe) {
    const wchar_t *cd = cwd;
    wchar_t cw[260];
    if (!cd || !cd[0]) {
      DWORD cn = GetCurrentDirectoryW(260, cw);
      if (cn && cn < 260) cd = cw;
    }
    if (!cd || !cd[0] || wcslen(cd) + wcslen(exe) >= 295) {
      w7log("STAGE nodir\n");
      return;
    }
    wcscpy(tmp, cd);
    if (tmp[wcslen(tmp) - 1] != L'\\' && tmp[wcslen(tmp) - 1] != L'/') wcscat(tmp, L"\\");
    wcscat(tmp, exe);
    wcscpy(exe, tmp);
  }
  w7_copy_shim_beside(exe);
}

typedef BOOL (WINAPI *w7_cfe_t)(LPCWSTR, LPCWSTR, LPPROGRESS_ROUTINE, LPVOID, LPBOOL, DWORD);
static w7_cfe_t g_real_cfe = 0;
static BOOL WINAPI w7_cfe_hook(LPCWSTR src, LPCWSTR dst, LPPROGRESS_ROUTINE pr, LPVOID data, LPBOOL cancel, DWORD flags) {
  DWORD e = GetLastError();
  BOOL r;
  if (!g_real_cfe) return FALSE;
  {
    char lb[300], *p = lb;
    p = w7_appc(p, "CFE dst=");
    p = w7_appw(p, dst ? w7_base_name(dst) : L"(null)", 0);
    *p++ = '\n'; *p = 0;
    w7log(lb);
  }
  r = g_real_cfe(src, dst, pr, data, cancel, flags);
  e = GetLastError();
  if (r && dst) w7_copy_shim_beside(dst);   /* staging copy of opencode-cli.exe */
  SetLastError(e);
  return r;
}

static BOOL WINAPI w7_cpw_hook(LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
    BOOL inh, DWORD flags, LPVOID env, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi)
{
  DWORD e = GetLastError();
  w7logv("CPW pid", GetCurrentProcessId(), 0, 0, 0, 0, 0);
  {
    char lb[600], *p = lb;
    const wchar_t *q;
    p = w7_appc(p, "CPW app=");
    p = w7_appw(p, app ? w7_base_name(app) : L"(null)", 0);
    p = w7_appc(p, " cmd=");
    if (cmd) {
      q = cmd;
      while (*q == L' ' || *q == L'\t') q++;
      if (*q == L'"') q++;
      while (*q && *q != L'"' && *q != L' ' && *q != L'\t' && p < lb + 560) {
        wchar_t c = *q++;
        *p++ = (c >= 32 && c < 127) ? (char)c : '?';
      }
    } else {
      p = w7_appc(p, "(null)");
    }
    *p++ = '\n'; *p = 0;
    w7log(lb);
  }
  w7_stage_ensure(app, cmd, cwd);
  SetLastError(e);
  return g_real_cpw(app, cmd, pa, ta, inh, flags, env, cwd, si, pi);
}

static int w7_patch_iat_fn(HMODULE mod, const char *fn, void *repl) {
  unsigned char *m = (unsigned char *)mod;
  IMAGE_DOS_HEADER *dos;
  IMAGE_NT_HEADERS *nt;
  IMAGE_DATA_DIRECTORY *dir;
  IMAGE_IMPORT_DESCRIPTOR *imp;
  int cnt = 0;
  if (!m || *(unsigned short *)m != 0x5A4D) return 0;
  dos = (IMAGE_DOS_HEADER *)m;
  nt = (IMAGE_NT_HEADERS *)(m + *(unsigned long *)(m + 0x3c));
  if (*(unsigned long *)nt != 0x00004550) return 0;
  dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (!dir->VirtualAddress) return 0;
  imp = (IMAGE_IMPORT_DESCRIPTOR *)(m + dir->VirtualAddress);
  for (; imp->Name; imp++) {
    IMAGE_THUNK_DATA64 *oft, *ft;
    DWORD i;
    if (!imp->OriginalFirstThunk || !imp->FirstThunk) continue;
    oft = (IMAGE_THUNK_DATA64 *)(m + imp->OriginalFirstThunk);
    ft = (IMAGE_THUNK_DATA64 *)(m + imp->FirstThunk);
    for (i = 0; oft[i].u1.AddressOfData; i++) {
      unsigned long long v = oft[i].u1.AddressOfData;
      IMAGE_IMPORT_BY_NAME *ibn;
      if (v & 0x8000000000000000ULL) continue;      /* import by ordinal */
      ibn = (IMAGE_IMPORT_BY_NAME *)(m + (DWORD)v);
      if (!w7_streq((const char *)ibn->Name, fn)) continue;
      {
        void **slot = (void **)&ft[i].u1.Function;
        DWORD old;
        if (*slot == repl) continue;
        if (VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &old)) {
          *slot = repl;
          VirtualProtect(slot, sizeof(void *), old, &old);
          cnt++;
        }
      }
    }
  }
  return cnt;
}

/* Inline hook of kernel32!CreateProcessW.  Some runtimes (libuv/Bun and
   friends) resolve CreateProcessW at run time with GetProcAddress, so an
   IAT patch alone never sees the CLI spawn.  The Win7 SP1 x64 prologue is
      48 83 EC 68              sub rsp, 68h
      48 8B 84 24 B8 00 00 00  mov rax, [rsp+0B8h]
   (exactly 12 bytes, no RIP-relative instruction), which we relocate into a
   trampoline before installing a 12-byte absolute jump at the entry. */
static w7_cpw_t g_cpw_tramp = 0;
static BOOL WINAPI w7_cpw_inline(LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
    BOOL inh, DWORD flags, LPVOID env, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi);

static int w7_install_cpw_inline(void) {
  static const unsigned char exp[12] = {0x48,0x83,0xEC,0x68,0x48,0x8B,0x84,0x24,0xB8,0,0,0};
  HMODULE k;
  unsigned char *fn, *t;
  DWORD oldp;
  int i;
  unsigned long long a;
  if (g_cpw_tramp) return 1;
  k = GetModuleHandleW(L"kernel32.dll");
  if (!k) return 0;
  fn = (unsigned char *)GetProcAddress(k, "CreateProcessW");
  if (!fn) return 0;
  if (memcmp(fn, exp, 12) != 0) { w7log("CPWINL prologue mismatch\n"); return 0; }
  t = (unsigned char *)VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  if (!t) return 0;
  for (i = 0; i < 12; i++) t[i] = fn[i];
  /* jmp qword ptr [rip+0] ; dq fn+12   (must not clobber RAX: the relocated
     mov rax,[rsp+0B8h] is consumed by the next original instruction) */
  t[12] = 0xFF; t[13] = 0x25; t[14] = 0; t[15] = 0; t[16] = 0; t[17] = 0;
  a = (unsigned long long)(unsigned long long)(fn + 12);
  for (i = 0; i < 8; i++) t[18 + i] = (unsigned char)(a >> (8 * i));
  g_cpw_tramp = (w7_cpw_t)t;
  if (!VirtualProtect(fn, 12, PAGE_EXECUTE_READWRITE, &oldp)) { g_cpw_tramp = 0; return 0; }
  fn[0] = 0x48; fn[1] = 0xB8;
  a = (unsigned long long)(unsigned long long)&w7_cpw_inline;
  for (i = 0; i < 8; i++) fn[2 + i] = (unsigned char)(a >> (8 * i));
  fn[10] = 0xFF; fn[11] = 0xE0;
  VirtualProtect(fn, 12, oldp, &oldp);
  FlushInstructionCache(GetCurrentProcess(), fn, 12);
  w7log("CPWINL installed\n");
  return 1;
}

static BOOL WINAPI w7_cpw_inline(LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
    BOOL inh, DWORD flags, LPVOID env, LPCWSTR cwd, LPSTARTUPINFOW si, LPPROCESS_INFORMATION pi)
{
  DWORD e = GetLastError();
  w7logv("CPWINL pid", GetCurrentProcessId(), 0, 0, 0, 0, 0);
  w7_stage_ensure(app, cmd, cwd);
  SetLastError(e);
  return g_cpw_tramp(app, cmd, pa, ta, inh, flags, env, cwd, si, pi);
}

static void w7_stage_patch_once(void) {
  HMODULE k, m1, m2;
  int n = 0, nc = 0;
  if (!w7_is_desktop_shell()) return;
  if (!g_cpw_tramp) w7_install_cpw_inline();
  k = GetModuleHandleW(L"kernel32.dll");
  if (k) {
    if (!g_real_cpw) {
      if (g_cpw_tramp) g_real_cpw = (w7_cpw_t)g_cpw_tramp;
      else g_real_cpw = (w7_cpw_t)GetProcAddress(k, "CreateProcessW");
    }
    if (!g_real_cfe) g_real_cfe = (w7_cfe_t)GetProcAddress(k, "CopyFileExW");
  }
  if (!g_real_cpw || !g_real_cfe) return;
  m1 = GetModuleHandleW(NULL);
  m2 = GetModuleHandleW(L"opencode-desktop.dll");
  n += w7_patch_iat_fn(m1, "CreateProcessW", (void *)&w7_cpw_hook);
  nc += w7_patch_iat_fn(m1, "CopyFileExW", (void *)&w7_cfe_hook);
  if (m2) {
    n += w7_patch_iat_fn(m2, "CreateProcessW", (void *)&w7_cpw_hook);
    nc += w7_patch_iat_fn(m2, "CopyFileExW", (void *)&w7_cfe_hook);
  }
  if (n || nc) w7logv("STAGE patched pid n nc", GetCurrentProcessId(), 0, n, 0, nc, 0);
}

static DWORD WINAPI w7_stage_thread(LPVOID p) {
  int i;
  (void)p;
  /* Patch as early as possible (the shell may spawn the CLI within a few
     hundred ms), then keep re-checking in case a module loads late. */
  for (i = 0; i < 500; i++) {
    w7_stage_patch_once();
    Sleep(1);
  }
  for (i = 0; i < 1000; i++) {
    w7_stage_patch_once();
    Sleep(60);
  }
  return 0;
}

static void w7_install_stage_fix(void) {
  HANDLE th;
  if (!w7_is_desktop_shell()) return;
  w7_install_cpw_inline();
  th = CreateThread(NULL, 0, w7_stage_thread, NULL, 0, NULL);
  if (th) CloseHandle(th);
}

void w7_install_afd_fix(void) {
  HMODULE nt = GetModuleHandleW(L"ntdll.dll");
  unsigned char *fn;
  DWORD old;
  w7_install_stage_fix();
  w7_install_ws2_fix();
  if (!nt || g_afd_ssn) return;
  w7logv("AFD_FIX enter fn", (long long)nt, 1, 0, 0, 0, 0);
  fn = (unsigned char *)GetProcAddress(nt, "NtDeviceIoControlFile");
  if (!fn) return;
  if (!(fn[0] == 0x4c && fn[1] == 0x8b && fn[2] == 0xd1 && fn[3] == 0xb8 && fn[8] == 0x0f && fn[9] == 0x05)) {
    w7log("AFD_FIX: unexpected ntdll prologue, skipped\n");
    return;
  }
  g_afd_ssn = *(unsigned long *)(fn + 4);
  if (!VirtualProtect(fn, 16, PAGE_EXECUTE_READWRITE, &old)) return;
  fn[0] = 0x48; fn[1] = 0xb8;
  {
    unsigned long long a = (unsigned long long)(unsigned long long)&w7_afd_hook;
    int i;
    for (i = 0; i < 8; i++) fn[2 + i] = (unsigned char)(a >> (8 * i));
  }
  fn[10] = 0xff; fn[11] = 0xe0;
  VirtualProtect(fn, 16, old, &old);
  w7log("AFD_FIX installed\n");
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
  (void)r;
  if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h);
  return TRUE;
}

/* ------------------------------------------------------------------ */
/* ws2_32 delay-load forwards (Win7 ws2_32 lacks GetHostNameW)         */
/* ------------------------------------------------------------------ */
void w7_ws2_init(void);
static void *p_FreeAddrInfoW, *p_GetAddrInfoW, *p_GetNameInfoW, *p_WSADuplicateSocketW,
    *p_WSAGetOverlappedResult, *p_WSAIoctl, *p_WSAPoll, *p_WSARecv, *p_WSARecvFrom,
    *p_WSASend, *p_WSASendTo, *p_WSASocketW, *p_freeaddrinfo, *p_getaddrinfo,
    *p_inet_ntop, *p_inet_pton;
void w7_ws2_init(void) {
  HMODULE h = LoadLibraryW(L"ws2_32.dll");
  if (!h) return;
  p_FreeAddrInfoW = (void *)GetProcAddress(h, "FreeAddrInfoW");
  p_GetAddrInfoW = (void *)GetProcAddress(h, "GetAddrInfoW");
  p_GetNameInfoW = (void *)GetProcAddress(h, "GetNameInfoW");
  p_WSADuplicateSocketW = (void *)GetProcAddress(h, "WSADuplicateSocketW");
  p_WSAGetOverlappedResult = (void *)GetProcAddress(h, "WSAGetOverlappedResult");
  p_WSAIoctl = (void *)GetProcAddress(h, "WSAIoctl");
  p_WSAPoll = (void *)GetProcAddress(h, "WSAPoll");
  p_WSARecv = (void *)GetProcAddress(h, "WSARecv");
  p_WSARecvFrom = (void *)GetProcAddress(h, "WSARecvFrom");
  p_WSASend = (void *)GetProcAddress(h, "WSASend");
  p_WSASendTo = (void *)GetProcAddress(h, "WSASendTo");
  p_WSASocketW = (void *)GetProcAddress(h, "WSASocketW");
  p_freeaddrinfo = (void *)GetProcAddress(h, "freeaddrinfo");
  p_getaddrinfo = (void *)GetProcAddress(h, "getaddrinfo");
  p_inet_ntop = (void *)GetProcAddress(h, "inet_ntop");
  p_inet_pton = (void *)GetProcAddress(h, "inet_pton");
}
#define W7_WSFWD(n) \
  __declspec(dllexport) __attribute__((naked)) void w7_##n(void) { \
    __asm__ __volatile__( \
      "push %rcx\n\tpush %rdx\n\tpush %r8\n\tpush %r9\n\t" \
      "cmpq $0, p_" #n "(%rip)\n\tjne 1f\n\t" \
      "subq $0x28, %rsp\n\tcall w7_ws2_init\n\taddq $0x28, %rsp\n\t" \
      "1:\n\tpop %r9\n\tpop %r8\n\tpop %rdx\n\tpop %rcx\n\tjmp *p_" #n "(%rip)\n\t"); }
W7_WSFWD(FreeAddrInfoW)
W7_WSFWD(GetAddrInfoW)
W7_WSFWD(GetNameInfoW)
W7_WSFWD(WSADuplicateSocketW)
W7_WSFWD(WSARecvFrom)
W7_WSFWD(WSASendTo)
W7_WSFWD(freeaddrinfo)
W7_WSFWD(getaddrinfo)
W7_WSFWD(inet_ntop)
W7_WSFWD(inet_pton)

extern void w7logv(const char *tag, long long a, int hexa, long long b, int hexb, long long c, int hexc);
typedef unsigned long long w7_sock_t;
static int w7_wsaerr(void) {
  static int (WINAPI *p)(void) = NULL;
  if (!p) { HMODULE h = GetModuleHandleW(L"ws2_32.dll"); if (!h) h = LoadLibraryW(L"ws2_32.dll"); if (h) p = (int (WINAPI *)(void))GetProcAddress(h, "WSAGetLastError"); }
  return p ? p() : 0;
}
typedef int (WINAPI *WSAGetOverlappedResult_t)(w7_sock_t, void *, unsigned long *, int, unsigned long *);
__declspec(dllexport) int WINAPI w7_WSAGetOverlappedResult(w7_sock_t s, void *ov, unsigned long *cb, int wait, unsigned long *flags) {
  if (!p_WSAGetOverlappedResult) w7_ws2_init();
  int r = ((WSAGetOverlappedResult_t)p_WSAGetOverlappedResult)(s, ov, cb, wait, flags);
  w7logv("WSAGetOverlappedResult s r wait", (long long)s, 1, r, 0, wait, 0);
  w7logv("WSAGetOverlappedResult cb err", (long long)(cb ? *cb : 0), 0, w7_wsaerr(), 0, (long long)(flags ? *flags : 0), 1);
  return r;
}
typedef int (WINAPI *WSARecv_t)(w7_sock_t, void *, unsigned long, unsigned long *, unsigned long *, void *, void *);
__declspec(dllexport) int WINAPI w7_WSARecv(w7_sock_t s, void *bufs, unsigned long cnt, unsigned long *recvd, unsigned long *flags, void *ov, void *cr) {
  if (!p_WSARecv) w7_ws2_init();
  int r = ((WSARecv_t)p_WSARecv)(s, bufs, cnt, recvd, flags, ov, cr);
  w7logv("WSARecv s r err", (long long)s, 1, r, 0, w7_wsaerr(), 0);
  w7logv("WSARecv ov recvd", (long long)(size_t)ov, 1, (long long)(recvd ? *recvd : 0), 0, (long long)(cnt), 0);
  return r;
}
typedef int (WINAPI *WSASend_t)(w7_sock_t, void *, unsigned long, unsigned long *, unsigned long, void *, void *);
__declspec(dllexport) int WINAPI w7_WSASend(w7_sock_t s, void *bufs, unsigned long cnt, unsigned long *sent, unsigned long flags, void *ov, void *cr) {
  if (!p_WSASend) w7_ws2_init();
  int r = ((WSASend_t)p_WSASend)(s, bufs, cnt, sent, flags, ov, cr);
  w7logv("WSASend s r err", (long long)s, 1, r, 0, w7_wsaerr(), 0);
  w7logv("WSASend ov sent", (long long)(size_t)ov, 1, (long long)(sent ? *sent : 0), 0, (long long)cnt, 0);
  return r;
}
typedef int (WINAPI *WSAPoll_t)(void *, unsigned long, int);
__declspec(dllexport) int WINAPI w7_WSAPoll(void *fds, unsigned long n, int timeout) {
  if (!p_WSAPoll) w7_ws2_init();
  int r = ((WSAPoll_t)p_WSAPoll)(fds, n, timeout);
  w7logv("WSAPoll n r timeout", (long long)n, 0, r, 0, timeout, 0);
  return r;
}
typedef int (WINAPI *WSAIoctl_t)(w7_sock_t, unsigned long, void *, unsigned long, void *, unsigned long, unsigned long *, void *, void *);
__declspec(dllexport) int WINAPI w7_WSAIoctl(w7_sock_t s, unsigned long code, void *in, unsigned long inlen, void *out, unsigned long outlen, unsigned long *ret, void *ov, void *cr) {
  if (!p_WSAIoctl) w7_ws2_init();
  int r = ((WSAIoctl_t)p_WSAIoctl)(s, code, in, inlen, out, outlen, ret, ov, cr);
  w7logv("WSAIoctl code r err", (long long)code, 1, r, 0, (long long)GetLastError(), 0);
  return r;
}
typedef w7_sock_t (WINAPI *WSASocketW_t)(int, int, int, void *, unsigned, unsigned long);
__declspec(dllexport) w7_sock_t WINAPI w7_WSASocketW(int af, int type, int proto, void *info, unsigned g, unsigned long flags) {
  if (!p_WSASocketW) w7_ws2_init();
  w7_sock_t s = ((WSASocketW_t)p_WSASocketW)(af, type, proto, info, g, flags);
  w7logv("WSASocketW af flags err", af, 0, (long long)flags, 1, (long long)GetLastError(), 0);
  w7logv("WSASocketW s type proto", (long long)s, 1, type, 0, proto, 0);
  return s;
}
__declspec(dllexport) int WINAPI w7_GetHostNameW(PWSTR name, int namelen) {
  typedef int (WINAPI *gethostname_t)(char *, int);
  static gethostname_t p = NULL;
  if (!p) { HMODULE h = LoadLibraryW(L"ws2_32.dll"); if (h) p = (gethostname_t)GetProcAddress(h, "gethostname"); }
  if (!p || !name || namelen <= 0) return -1;
  char buf[256];
  if (p(buf, sizeof(buf)) != 0) return -1;
  int n = MultiByteToWideChar(CP_ACP, 0, buf, -1, name, namelen);
  return n == 0 ? -1 : 0;
}

/* ------------------------------------------------------------------ */
/* Delay-loaded Win8+ APIs that the desktop shell (opencode-desktop.dll) */
/* imports through the delay-load table; resolved lazily, so these must */
/* exist by name or the delay-load helper raises 0xC06D007F.            */
/* ------------------------------------------------------------------ */

/* comctl32!TaskDialogIndirect (only exported by comctl32 v6) */
__declspec(dllexport) long WINAPI w7_TaskDialogIndirect(const void *cfg, int *btn, int *radio, int *verify) {
  typedef long (WINAPI *TDI_t)(const void *, int *, int *, int *);
  static TDI_t p = NULL; static int r = 0;
  w7log("w7_TaskDialogIndirect\n");
  if (!r) { r = 1; HMODULE m = GetModuleHandleW(L"comctl32.dll"); if (!m) m = LoadLibraryW(L"comctl32.dll"); if (m) p = (TDI_t)GetProcAddress(m, "TaskDialogIndirect"); }
  if (!p) { HMODULE m = LoadLibraryW(L"comctl32.dll"); if (m) p = (TDI_t)GetProcAddress(m, "TaskDialogIndirect"); }
  if (!p) return (long)0x80004005L; /* E_FAIL */
  return p(cfg, btn, radio, verify);
}

/* uiautomationcore: 9 of 10 exist on Win7, UiaDisconnectProvider is Win8+ */
static void *w7_uia(const char *name) {
  static HMODULE m; static int r;
  if (!r) { r = 1; m = GetModuleHandleW(L"uiautomationcore.dll"); if (!m) m = LoadLibraryW(L"uiautomationcore.dll"); }
  return m ? (void *)GetProcAddress(m, name) : NULL;
}
typedef intptr_t (WINAPI *uiaN_t)();

__declspec(dllexport) intptr_t WINAPI w7_UiaClientsAreListening(void) {
  uiaN_t p = (uiaN_t)w7_uia("UiaClientsAreListening");
  w7log("w7_UiaClientsAreListening\n");
  return p ? p() : 0;
}
__declspec(dllexport) intptr_t WINAPI w7_UiaDisconnectProvider(void *provider) {
  uiaN_t p = (uiaN_t)w7_uia("UiaDisconnectProvider");
  w7log("w7_UiaDisconnectProvider\n");
  if (p) return p(provider);
  (void)provider;
  return 0; /* S_OK: nothing to disconnect on Win7 */
}
__declspec(dllexport) intptr_t WINAPI w7_UiaGetReservedMixedAttributeValue(void **v) {
  uiaN_t p = (uiaN_t)w7_uia("UiaGetReservedMixedAttributeValue");
  w7log("w7_UiaGetReservedMixedAttributeValue\n");
  if (p) return p(v);
  if (v) *v = NULL;
  return (intptr_t)0x80004001L; /* E_NOTIMPL */
}
__declspec(dllexport) intptr_t WINAPI w7_UiaGetReservedNotSupportedValue(void **v) {
  uiaN_t p = (uiaN_t)w7_uia("UiaGetReservedNotSupportedValue");
  w7log("w7_UiaGetReservedNotSupportedValue\n");
  if (p) return p(v);
  if (v) *v = NULL;
  return (intptr_t)0x80004001L;
}
__declspec(dllexport) intptr_t WINAPI w7_UiaHostProviderFromHwnd(void *hwnd, void **pp) {
  uiaN_t p = (uiaN_t)w7_uia("UiaHostProviderFromHwnd");
  w7log("w7_UiaHostProviderFromHwnd\n");
  if (p) return p(hwnd, pp);
  if (pp) *pp = NULL;
  return (intptr_t)0x80070005L; /* E_ACCESSDENIED */
}
__declspec(dllexport) intptr_t WINAPI w7_UiaLookupId(int type, const void *guid) {
  uiaN_t p = (uiaN_t)w7_uia("UiaLookupId");
  if (p) return p(type, guid);
  return 0;
}
__declspec(dllexport) intptr_t WINAPI w7_UiaRaiseAutomationEvent(void *provider, int id) {
  uiaN_t p = (uiaN_t)w7_uia("UiaRaiseAutomationEvent");
  if (p) return p(provider, id);
  return (intptr_t)0x80040201L; /* UIA_E_ELEMENTNOTAVAILABLE */
}
__declspec(dllexport) intptr_t WINAPI w7_UiaRaiseAutomationPropertyChangedEvent(void *provider, int id, void *oldv, void *newv) {
  uiaN_t p = (uiaN_t)w7_uia("UiaRaiseAutomationPropertyChangedEvent");
  if (p) return p(provider, id, oldv, newv);
  return (intptr_t)0x80040201L;
}
__declspec(dllexport) intptr_t WINAPI w7_UiaRaiseStructureChangedEvent(void *provider, int type, void *runtimeid, int n) {
  uiaN_t p = (uiaN_t)w7_uia("UiaRaiseStructureChangedEvent");
  if (p) return p(provider, type, runtimeid, n);
  return (intptr_t)0x80040201L;
}
__declspec(dllexport) intptr_t WINAPI w7_UiaReturnRawElementProvider(void *hwnd, void *wparam, void *lparam, void *el) {
  uiaN_t p = (uiaN_t)w7_uia("UiaReturnRawElementProvider");
  if (p) return p(hwnd, wparam, lparam, el);
  return 0;
}

