/* Minimal freestanding CRT replacement for win7compat.dll (no mingw CRT startup). */
#include <windows.h>
#include <stddef.h>

void *memset(void *d, int c, size_t n) { unsigned char *p = (unsigned char *)d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { unsigned char *p = (unsigned char *)d; const unsigned char *q = (const unsigned char *)s; while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, size_t n) { unsigned char *p = (unsigned char *)d; const unsigned char *q = (const unsigned char *)s; if (p < q) { while (n--) *p++ = *q++; } else { p += n; q += n; while (n--) *--p = *--q; } return d; }
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b; while (n--) { if (*p != *q) return (int)*p - (int)*q; p++; q++; } return 0; }
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return (size_t)(p - s); }
size_t wcslen(const wchar_t *s) { const wchar_t *p = s; while (*p) p++; return (size_t)(p - s); }
wchar_t *wcscpy(wchar_t *d, const wchar_t *s) { wchar_t *p = d; while ((*p++ = *s++) != 0) {} return d; }
wchar_t *wcscat(wchar_t *d, const wchar_t *s) { wcscpy(d + wcslen(d), s); return d; }
int wcscmp(const wchar_t *a, const wchar_t *b) { while (*a && *a == *b) { a++; b++; } return (int)*a - (int)*b; }
int _wcsicmp(const wchar_t *a, const wchar_t *b) {
    while (*a && *b) { wchar_t x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x != y) return (int)x - (int)y; a++; b++; }
    return (int)*a - (int)*b;
}

/* zig's windows-gnu link expects these CRT symbols even when unused. */
unsigned long _tls_index = 0;

/* DLL entry point: nothing to initialize, no TLS callbacks, no CRT atexit. */
void w7_install_afd_fix(void);
BOOL WINAPI DllMainCRTStartup(HINSTANCE h, DWORD reason, LPVOID reserved) {
    (void)h; (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) w7_install_afd_fix();
    return TRUE;
}
#ifdef W7_NOLOG
void w7log(const char *s) { (void)s; }
void w7logv(const char *tag, long long a, int hexa, long long b, int hexb, long long c, int hexc) { (void)tag;(void)a;(void)hexa;(void)b;(void)hexb;(void)c;(void)hexc; }
#else
void w7log(const char *s);
static char *w7_app(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *w7_num(char *p, long long v, int hex) {
    char tmp[32]; int n = 0; unsigned long long u;
    if (v < 0) { *p++ = '-'; u = (unsigned long long)(-v); } else u = (unsigned long long)v;
    if (hex) { *p++ = '0'; *p++ = 'x'; }
    unsigned base = hex ? 16 : 10;
    if (u == 0) tmp[n++] = '0';
    while (u) { unsigned d = (unsigned)(u % base); tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); u /= base; }
    while (n) *p++ = tmp[--n];
    return p;
}
void w7logv(const char *tag, long long a, int hexa, long long b, int hexb, long long c, int hexc) {
    char buf[160], *p = buf;
    p = w7_app(p, tag);
    p = w7_app(p, " ");
    p = w7_num(p, a, hexa); *p++ = ' ';
    p = w7_num(p, b, hexb); *p++ = ' ';
    p = w7_num(p, c, hexc);
    p = w7_app(p, "\n");
    *p = 0;
    w7log(buf);
}
void w7log(const char *s) {
    HANDLE h = CreateFileA("C:\\oc\\w7shim.log", FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) { DWORD n = 0; WriteFile(h, s, (DWORD)strlen(s), &n, NULL); CloseHandle(h); }
}
#endif
