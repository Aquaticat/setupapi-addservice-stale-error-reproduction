/* Freestanding PE probe for ReactOS SetupAPI AddService=,2 handling. */

typedef unsigned short WCHAR;
typedef void *HANDLE;
typedef unsigned long DWORD;
typedef int BOOL;
typedef unsigned long long UINT_PTR;

__declspec(dllimport) HANDLE __stdcall SetupOpenInfFileW(
    const WCHAR *name, const WCHAR *cls, DWORD style, DWORD *error);
__declspec(dllimport) BOOL __stdcall SetupInstallServicesFromInfSectionExW(
    HANDLE hinf, const WCHAR *section, DWORD flags,
    void *set, void *data, void *r1, void *r2);
__declspec(dllimport) BOOL __stdcall SetupFindFirstLineW(
    HANDLE hinf, const WCHAR *section, const WCHAR *key, void *context);
__declspec(dllimport) BOOL __stdcall SetupGetStringFieldW(
    void *context, DWORD index, WCHAR *buffer, DWORD size, DWORD *required);
__declspec(dllimport) BOOL __stdcall SetupGetIntField(
    void *context, DWORD index, int *result);
__declspec(dllimport) DWORD __stdcall SetupGetFieldCount(void *context);
__declspec(dllimport) BOOL __stdcall SetupDiGetActualSectionToInstallW(
    HANDLE hinf, const WCHAR *section, WCHAR *out, DWORD size,
    DWORD *required, WCHAR **ext);
__declspec(dllimport) BOOL __stdcall SetupCloseInfFile(HANDLE hinf);
__declspec(dllimport) HANDLE __stdcall CreateFileW(
    const WCHAR *name, DWORD access, DWORD share, void *sa,
    DWORD disp, DWORD attrs, HANDLE templ);
__declspec(dllimport) BOOL __stdcall WriteFile(
    HANDLE h, const void *buf, DWORD len, DWORD *written, void *ov);
__declspec(dllimport) BOOL __stdcall CloseHandle(HANDLE h);
__declspec(dllimport) void __stdcall ExitProcess(DWORD code);
__declspec(dllimport) HANDLE __stdcall GetStdHandle(DWORD which);
__declspec(dllimport) DWORD __stdcall GetLastError(void);
__declspec(dllimport) void __stdcall SetLastError(DWORD err);
__declspec(dllimport) HANDLE __stdcall GetModuleHandleW(const WCHAR *name);
__declspec(dllimport) DWORD __stdcall GetModuleFileNameW(HANDLE module, WCHAR *name, DWORD size);

static void write_text(HANDLE h, const char *text)
{
    DWORD len = 0;
    DWORD written = 0;
    while (text[len] != 0) len++;
    WriteFile(h, text, len, &written, 0);
}

static void write_num(HANDLE h, unsigned long value)
{
    char buf[16];
    int i = 0;
    if (value == 0) { write_text(h, "0"); return; }
    while (value > 0) { buf[i++] = (char)('0' + value % 10); value /= 10; }
    while (i > 0) {
        char one = buf[--i];
        DWORD written = 0;
        WriteFile(h, &one, 1, &written, 0);
    }
}

static void write_wstr(HANDLE f, const WCHAR *s)
{
    char line[256];
    int n;
    for (n = 0; s[n] != 0 && n < 250; n++) line[n] = (char)(s[n] & 0xff);
    line[n] = 0;
    write_text(f, line);
}

static void try_install(HANDLE f, HANDLE hinf, const WCHAR *section)
{
    BOOL ret;
    DWORD err;
    SetLastError(0xdeadbeef);
    ret = SetupInstallServicesFromInfSectionExW(hinf, section, 0, 0, 0, 0, 0);
    err = GetLastError();
    write_text(f, "install "); write_wstr(f, section);
    write_text(f, "="); write_num(f, ret);
    write_text(f, " err="); write_num(f, err); write_text(f, "\r\n");
}

void main(void)
{
    HANDLE out = GetStdHandle((DWORD)-11);
    HANDLE f;
    HANDLE hinf;
    HANDLE setupapi;
    DWORD err;
    BOOL ret;
    DWORD count;
    unsigned char ctx[128];
    WCHAR wbuf[256];
    DWORD req = 0;
    WCHAR *ext = 0;
    int ival = -1;
    int i;

    f = CreateFileW(L"C:\\mvm\\result.txt", 0x40000000, 0, 0, 2, 0, 0);
    if (f == (HANDLE)-1) f = out;

    setupapi = GetModuleHandleW(L"setupapi.dll");
    wbuf[0] = 0;
    GetModuleFileNameW(setupapi, wbuf, 256);
    write_text(f, "setupapi=");
    write_wstr(f, wbuf);
    write_text(f, "\r\n");

    SetLastError(0xdeadbeef);
    hinf = SetupOpenInfFileW(L"C:\\mvm\\t.inf", 0, 2, 0);
    err = GetLastError();
    write_text(f, "open=");
    write_num(f, (unsigned long)(UINT_PTR)hinf);
    write_text(f, " err="); write_num(f, err); write_text(f, "\r\n");
    if (hinf == (HANDLE)-1) goto done;

    ret = SetupFindFirstLineW(hinf, L"Test.Services", L"AddService", ctx);
    err = GetLastError();
    write_text(f, "find="); write_num(f, ret);
    write_text(f, " err="); write_num(f, err); write_text(f, "\r\n");
    if (ret) {
        count = SetupGetFieldCount(ctx);
        write_text(f, "count="); write_num(f, count); write_text(f, "\r\n");
        for (i = 1; i <= 3; i++) {
            SetLastError(0xdeadbeef);
            ret = SetupGetStringFieldW(ctx, i, wbuf, 256, &req);
            err = GetLastError();
            write_text(f, "field "); write_num(f, i);
            write_text(f, " ret="); write_num(f, ret);
            write_text(f, " err="); write_num(f, err);
            write_text(f, " req="); write_num(f, req);
            write_text(f, " text='");
            if (ret) write_wstr(f, wbuf);
            write_text(f, "'\r\n");
        }
        ret = SetupGetIntField(ctx, 2, &ival);
        err = GetLastError();
        write_text(f, "int2 ret="); write_num(f, ret);
        write_text(f, " err="); write_num(f, err);
        write_text(f, " val="); write_num(f, (unsigned long)ival);
        write_text(f, "\r\n");
    }

    try_install(f, hinf, L"Test.Services");
    try_install(f, hinf, L"Spaced.Services");
    try_install(f, hinf, L"Hex.Services");
    try_install(f, hinf, L"Empty.Services");
    try_install(f, hinf, L"Missing.Services");
    try_install(f, hinf, L"Trailing.Services");
    try_install(f, hinf, L"BadFlags.Services");
    try_install(f, hinf, L"Good.Services");

    SetLastError(0xdeadbeef);
    wbuf[0] = 0;
    ret = SetupDiGetActualSectionToInstallW(
        hinf, L"Good", wbuf, 256, &req, &ext);
    err = GetLastError();
    write_text(f, "actual ret="); write_num(f, ret);
    write_text(f, " err="); write_num(f, err);
    write_text(f, " text='");
    if (ret) write_wstr(f, wbuf);
    write_text(f, "'\r\n");

    SetupCloseInfFile(hinf);
done:
    if (f != out) CloseHandle(f);
    ExitProcess(0);
}
