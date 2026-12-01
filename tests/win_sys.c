// tlhelp32.h, psapi.h, wtsapi32.h, shlwapi.h, strsafe.h, memory.h, urlmon.h, wininet.h and wincrypt.h
// on a live system: every group is called and its answer compared with what kernel32 says or with
// published values; WinINet and URLMon talk to a small HTTP server of the test itself (127.0.0.1).
// Returns the number of failed checks.
#include <winsock2.h>
#include <Ws2tcpip.h>
#include <windows.h>
#include <WinUser.h>
#include <tlhelp32.h>
#include <wtsapi32.h>
#include <urlmon.h>
#include <wininet.h>
#include <shlwapi.h>
#include <wincrypt.h>
#include <psapi.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <stdio.h>
#include <process.h>
#include <strsafe.h>
#include <string.h>
#include <stdlib.h>
#include <memory.h>
#include <time.h>

static int g_bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); g_bad++; } } while (0)

static int hex_eq(const BYTE *b, const char *hex)
{
    for (int i = 0; hex[2 * i]; i++) {
        unsigned v;
        sscanf(hex + 2 * i, "%2x", &v);
        if (b[i] != (BYTE)v) return 0;
    }
    return 1;
}

static void toolhelp_and_psapi(void)
{
    DWORD pid = GetCurrentProcessId(), tid = GetCurrentThreadId();
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(0, self, MAX_PATH);
    const wchar_t *exe = PathFindFileNameW(self);

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS | TH32CS_SNAPTHREAD, 0);
    CHECK(snap != INVALID_HANDLE_VALUE);
    PROCESSENTRY32W pe = { sizeof(pe) };
    int found = 0, count = 0;
    for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe), count++)
        if (pe.th32ProcessID == pid) { found = 1; CHECK(!_wcsicmp(pe.szExeFile, exe) && pe.cntThreads >= 1); }
    CHECK(found && count > 5);
    THREADENTRY32 te = { sizeof(te) };
    found = 0;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
        if (te.th32ThreadID == tid) { found = 1; CHECK(te.th32OwnerProcessID == pid); }
    CHECK(found);
    CloseHandle(snap);
    PROCESSENTRY32 pa = { sizeof(pa) };        // the A structure: the same list
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    CHECK(Process32First(snap, &pa) && pa.dwSize == sizeof(pa));
    CloseHandle(snap);

    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
    MODULEENTRY32W me = { sizeof(me) };
    found = 0;
    for (BOOL ok = Module32FirstW(snap, &me); ok; ok = Module32NextW(snap, &me))
        if (!_wcsicmp(me.szModule, L"kernel32.dll")) { found = 1; CHECK(me.hModule == k32 && me.modBaseAddr == (BYTE *)k32 && me.modBaseSize > 0); }
    CHECK(found);
    CloseHandle(snap);

    DWORD ids[4096], got = 0;
    CHECK(EnumProcesses(ids, sizeof(ids), &got) && got % 4 == 0);
    found = 0;
    for (DWORD i = 0; i < got / 4; i++) if (ids[i] == pid) found = 1;
    CHECK(found);
    wchar_t name[MAX_PATH];
    CHECK(GetModuleBaseNameW(GetCurrentProcess(), 0, name, MAX_PATH) && !_wcsicmp(name, exe));
    CHECK(GetModuleFileNameExW(GetCurrentProcess(), 0, name, MAX_PATH) && !_wcsicmp(name, self));
    CHECK(GetProcessImageFileNameW(GetCurrentProcess(), name, MAX_PATH) && !wcsncmp(name, L"\\Device\\", 8));
    CHECK(GetMappedFileNameW(GetCurrentProcess(), (LPVOID)k32, name, MAX_PATH) && StrStrIW(name, L"kernel32.dll"));
    MODULEINFO mi;
    CHECK(GetModuleInformation(GetCurrentProcess(), k32, &mi, sizeof(mi)) && mi.lpBaseOfDll == k32 && mi.SizeOfImage > 0);
    HMODULE mods[512];
    CHECK(EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &got) && got >= 3 * sizeof(HMODULE));
    PROCESS_MEMORY_COUNTERS_EX pmc = { sizeof(pmc) };
    CHECK(GetProcessMemoryInfo(GetCurrentProcess(), (PPROCESS_MEMORY_COUNTERS)&pmc, sizeof(pmc)));
    CHECK(pmc.WorkingSetSize > 0 && pmc.PeakWorkingSetSize >= pmc.WorkingSetSize && pmc.PrivateUsage > 0);
    PERFORMANCE_INFORMATION pi = { sizeof(pi) };
    CHECK(GetPerformanceInfo(&pi, sizeof(pi)) && pi.PageSize == 4096 && pi.ProcessCount > 5 && pi.PhysicalTotal > 0);
}

static void sessions(void)
{
    DWORD mine = 0;
    CHECK(ProcessIdToSessionId(GetCurrentProcessId(), &mine));
    CHECK(WTSGetActiveConsoleSessionId() != 0xFFFFFFFF);
    PWTS_SESSION_INFOW s = 0;
    DWORD n = 0;
    CHECK(WTSEnumerateSessionsW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &s, &n) && n >= 1);
    int found = 0;
    for (DWORD i = 0; i < n; i++) if (s[i].SessionId == mine) { found = 1; CHECK(s[i].pWinStationName != 0); }
    CHECK(found);
    WTSFreeMemory(s);
    LPWSTR user = 0;
    DWORD bytes = 0;
    wchar_t env[256];
    CHECK(WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSUserName, &user, &bytes));
    CHECK(GetEnvironmentVariableW(L"USERNAME", env, 256) && !_wcsicmp(user, env));
    WTSFreeMemory(user);
    PWTS_PROCESS_INFOW pr = 0;
    CHECK(WTSEnumerateProcessesW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &pr, &n));
    found = 0;
    for (DWORD i = 0; i < n; i++) if (pr[i].ProcessId == GetCurrentProcessId()) { found = 1; CHECK(pr[i].SessionId == mine); }
    CHECK(found);
    WTSFreeMemory(pr);
}

static void paths_and_strings(void)
{
    wchar_t p[MAX_PATH], q[MAX_PATH];
    CHECK(PathCombineW(p, L"C:\\Windows", L"System32\\..\\notepad.exe") && !_wcsicmp(p, L"C:\\Windows\\notepad.exe"));
    CHECK(PathFileExistsW(p) && !PathIsDirectoryW(p) && PathIsDirectoryW(L"C:\\Windows"));
    CHECK(!wcscmp(PathFindFileNameW(p), L"notepad.exe") && !wcscmp(PathFindExtensionW(p), L".exe"));
    CHECK(PathMatchSpecW(p, L"*.exe") && !PathMatchSpecW(p, L"*.dll"));
    wcscpy(q, p);
    CHECK(PathRemoveFileSpecW(q) && !_wcsicmp(q, L"C:\\Windows"));
    CHECK(PathRenameExtensionW(p, L".txt") && !_wcsicmp(p, L"C:\\Windows\\notepad.txt"));
    CHECK(PathRelativePathToW(q, L"C:\\a\\b", FILE_ATTRIBUTE_DIRECTORY, L"C:\\a\\c\\d.txt", 0) && !wcscmp(q, L"..\\c\\d.txt"));
    CHECK(PathCanonicalizeW(q, L"C:\\a\\.\\b\\..\\c") && !wcscmp(q, L"C:\\a\\c"));
    CHECK(!PathIsRelativeW(L"C:\\a") && PathIsRelativeW(L"a\\b") && PathGetDriveNumberW(L"D:\\x") == 3);
    DWORD n = MAX_PATH;
    CHECK(UrlCreateFromPathW(L"C:\\a b\\c.txt", q, &n, 0) == S_OK && !wcscmp(q, L"file:///C:/a%20b/c.txt"));
    n = MAX_PATH;
    CHECK(PathCreateFromUrlW(q, p, &n, 0) == S_OK && !wcscmp(p, L"C:\\a b\\c.txt"));
    n = MAX_PATH;
    CHECK(UrlGetPartW(L"https://user@example.com:8080/x?y=1", q, &n, URL_PART_HOSTNAME, 0) == S_OK && !wcscmp(q, L"example.com"));
    CHECK(UrlIsW(L"file:///C:/x", URLIS_FILEURL) && PathIsURLW(L"http://a/b"));
    CHECK(StrStrIW(L"Hello World", L"WORLD") && StrCmpLogicalW(L"file2", L"file10") < 0 && StrCmpIW(L"abc", L"ABC") == 0);
    int v = 0;
    CHECK(StrToIntExW(L"0x1F", STIF_SUPPORT_HEX, &v) && v == 31 && StrToIntW(L"-42") == -42);
    wcscpy(q, L"  trim me  ");
    CHECK(StrTrimW(q, L" ") && !wcscmp(q, L"trim me"));
    CHECK(StrFormatByteSizeW(1536, q, 64) && q[0] == L'1');
    char a[64];
    CHECK(StrFormatByteSizeA(1536, a, 64) && a[0] == '1' && StrStrIA("Hello World", "WORLD"));
    wchar_t *dup = StrDupW(L"copy");
    CHECK(dup && !wcscmp(dup, L"copy"));
    LocalFree(dup);
    WORD h, l, s;
    ColorRGBToHLS(RGB(200, 40, 40), &h, &l, &s);
    COLORREF back = ColorHLSToRGB(h, l, s);
    CHECK(abs((int)GetRValue(back) - 200) <= 2 && abs((int)GetGValue(back) - 40) <= 2);
    BYTE hash1[16], hash2[16];
    CHECK(HashData((LPBYTE)"abc", 3, hash1, 16) == S_OK && HashData((LPBYTE)"abc", 3, hash2, 16) == S_OK && !memcmp(hash1, hash2, 16));

    // the registry by one call: the same as RegGetValue
    wchar_t name1[256], name2[256];
    DWORD size1 = sizeof(name1), size2 = sizeof(name2), type = 0;
    CHECK(SHGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"ProductName", &type, name1, &size1) == 0);
    CHECK(RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"ProductName", RRF_RT_REG_SZ, 0, name2, &size2) == 0);
    CHECK(type == REG_SZ && !wcscmp(name1, name2));
    n = MAX_PATH;
    CHECK(AssocQueryStringW(0, ASSOCSTR_CONTENTTYPE, L".txt", 0, q, &n) == S_OK && !wcscmp(q, L"text/plain"));

    // strsafe: never past the buffer, always a zero at the end
    char small[6];
    CHECK(StringCchCopyA(small, 6, "hello") == S_OK && !strcmp(small, "hello"));
    CHECK(StringCchCopyA(small, 6, "hello world") == STRSAFE_E_INSUFFICIENT_BUFFER && !strcmp(small, "hello"));
    CHECK(StringCchCopyA(small, 0, "x") == STRSAFE_E_INVALID_PARAMETER);
    CHECK(StringCchCopyA(small, 6, "ab") == S_OK && StringCchCatA(small, 6, "cd") == S_OK && !strcmp(small, "abcd"));
    CHECK(StringCchCatA(small, 6, "efg") == STRSAFE_E_INSUFFICIENT_BUFFER && !strcmp(small, "abcde"));
    CHECK(StringCchPrintfA(small, 6, "%d", 42) == S_OK && !strcmp(small, "42"));
    CHECK(StringCchPrintfA(small, 6, "%d", 1234567) == STRSAFE_E_INSUFFICIENT_BUFFER && !strcmp(small, "12345"));
    size_t len = 0;
    CHECK(StringCchLengthA("abc", 10, &len) == S_OK && len == 3);
    CHECK(StringCchLengthA("abcdef", 3, &len) == STRSAFE_E_INVALID_PARAMETER && len == 0);
    wchar_t ws[6];
    CHECK(StringCchCopyW(ws, 6, L"привет мир") == STRSAFE_E_INSUFFICIENT_BUFFER && !wcscmp(ws, L"приве"));
    CHECK(StringCbPrintfW(ws, sizeof(ws), L"%ls%d", L"ab", 12) == S_OK && !wcscmp(ws, L"ab12"));
    CHECK(StringCchPrintfW(ws, 6, L"%d", 1234567) == STRSAFE_E_INSUFFICIENT_BUFFER && !wcscmp(ws, L"12345"));
    char *end = 0;
    size_t left = 0;
    CHECK(StringCchCopyExA(small, 6, "abc", &end, &left, 0) == S_OK && end == small + 3 && left == 3);
    CHECK(StringCchCopyExA(small, 6, "too long", 0, 0, STRSAFE_NO_TRUNCATION) == STRSAFE_E_INSUFFICIENT_BUFFER && small[0] == 0);
    CHECK(StringCchCopyExA(small, 6, 0, 0, 0, STRSAFE_IGNORE_NULLS) == S_OK && small[0] == 0);
    CHECK(_memicmp("HeLLo", "hello", 5) == 0 && _memicmp("abc", "abd", 3) < 0);
}

// ---- a small HTTP server for WinINet and URLMon: GET /hello, POST /echo ----
static SOCKET g_listen;
static unsigned short g_port;

static unsigned __stdcall serve(void *arg)
{
    (void)arg;
    for (;;) {
        SOCKET c = accept(g_listen, 0, 0);
        if (c == INVALID_SOCKET) return 0;
        char req[8192];
        int n = 0, r;
        char *body = 0;
        while (n < (int)sizeof(req) - 1 && (r = recv(c, req + n, (int)sizeof(req) - 1 - n, 0)) > 0) {
            n += r;
            req[n] = 0;
            body = strstr(req, "\r\n\r\n");
            if (body) {
                char *cl = StrStrIA(req, "Content-Length:");
                int want = cl ? atoi(cl + 15) : 0;
                if (n - (int)(body + 4 - req) >= want) break;
            }
        }
        char reply[1024];
        if (!strncmp(req, "POST /echo", 10)) {
            int got = body ? n - (int)(body + 4 - req) : 0;
            char text[64];
            sprintf(text, "got %d bytes", got);
            sprintf(reply, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s", (int)strlen(text), text);
        } else if (!strncmp(req, "GET /hello", 10)) {
            sprintf(reply, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nX-Test: wincc\r\nContent-Length: 13\r\n"
                           "Cache-Control: no-cache\r\nConnection: close\r\n\r\nhello wininet");
        } else {
            sprintf(reply, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        }
        send(c, reply, (int)strlen(reply), 0);
        shutdown(c, SD_SEND);
        closesocket(c);
    }
}

static void start_server(void)
{
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    g_listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    bind(g_listen, (struct sockaddr *)&a, sizeof(a));
    int len = sizeof(a);
    getsockname(g_listen, (struct sockaddr *)&a, &len);
    g_port = ntohs(a.sin_port);
    listen(g_listen, 16);
    CloseHandle((HANDLE)_beginthreadex(0, 0, serve, 0, 0, 0));
}

static void internet(void)
{
    char url[128];
    sprintf(url, "http://127.0.0.1:%u/hello", g_port);

    // the parts of a URL, canonical and combined forms
    URL_COMPONENTSA uc;
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.dwHostNameLength = uc.dwUrlPathLength = uc.dwExtraInfoLength = uc.dwUserNameLength = 1;
    CHECK(InternetCrackUrlA("https://bob@example.com:8443/a/b.html?x=1#top", 0, 0, &uc));
    CHECK(uc.nScheme == INTERNET_SCHEME_HTTPS && uc.nPort == 8443 && uc.dwHostNameLength == 11 && !strncmp(uc.lpszHostName, "example.com", 11));
    CHECK(uc.dwUrlPathLength == 9 && !strncmp(uc.lpszUrlPath, "/a/b.html", 9) && uc.dwUserNameLength == 3);
    CHECK(uc.dwExtraInfoLength == 8 && !strncmp(uc.lpszExtraInfo, "?x=1#top", 8));
    char buf[512];
    DWORD n = sizeof(buf);
    CHECK(InternetCanonicalizeUrlA("http://a/b/../c d", buf, &n, 0) && !strcmp(buf, "http://a/c%20d"));
    n = sizeof(buf);
    CHECK(InternetCombineUrlA("http://a/b/c.html", "../d.html", buf, &n, 0) && !strcmp(buf, "http://a/d.html"));
    SYSTEMTIME st = { 2026, 11, 1, 30, 12, 0, 0, 0 }, st2;
    CHECK(InternetTimeFromSystemTimeA(&st, INTERNET_RFC1123_FORMAT, buf, sizeof(buf)) && !strcmp(buf, "Mon, 30 Nov 2026 12:00:00 GMT"));
    CHECK(InternetTimeToSystemTimeA(buf, &st2, 0) && st2.wYear == 2026 && st2.wDay == 30);

    // a GET through InternetOpenUrl
    HINTERNET net = InternetOpenA("WinCC test", INTERNET_OPEN_TYPE_DIRECT, 0, 0, 0);
    CHECK(net != 0);
    HINTERNET h = InternetOpenUrlA(net, url, 0, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
    CHECK(h != 0);
    if (h) {
        DWORD code = 0, size = sizeof(code);
        CHECK(HttpQueryInfoA(h, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &code, &size, 0) && code == HTTP_STATUS_OK);
        strcpy(buf, "X-Test");
        size = sizeof(buf);
        CHECK(HttpQueryInfoA(h, HTTP_QUERY_CUSTOM, buf, &size, 0) && !strcmp(buf, "wincc"));
        char body[64] = { 0 };
        DWORD got = 0, total = 0;
        while (InternetReadFile(h, body + total, sizeof(body) - 1 - total, &got) && got) total += got;
        CHECK(total == 13 && !strcmp(body, "hello wininet"));
        InternetCloseHandle(h);
    }

    // a POST through InternetConnect and HttpOpenRequest
    HINTERNET con = InternetConnectA(net, "127.0.0.1", g_port, 0, 0, INTERNET_SERVICE_HTTP, 0, 0);
    HINTERNET req = con ? HttpOpenRequestA(con, "POST", "/echo", 0, 0, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0) : 0;
    CHECK(req != 0);
    if (req) {
        const char *hdr = "Content-Type: application/octet-stream\r\n";
        char data[1000];
        memset(data, 'z', sizeof(data));
        CHECK(HttpSendRequestA(req, hdr, (DWORD)-1, data, sizeof(data)));
        char body[64] = { 0 };
        DWORD got = 0;
        CHECK(InternetReadFile(req, body, sizeof(body) - 1, &got) && !strcmp(body, "got 1000 bytes"));
        InternetCloseHandle(req);
    }
    if (con) InternetCloseHandle(con);
    InternetCloseHandle(net);

    // URLMon: the same page into a file; the type of data by its first bytes; the browser's agent
    wchar_t wurl[128], file[MAX_PATH], dir[MAX_PATH];
    swprintf(wurl, 128, L"http://127.0.0.1:%u/hello", g_port);
    GetTempPathW(MAX_PATH, dir);
    swprintf(file, MAX_PATH, L"%lswincc_urlmon_%lu.txt", dir, GetCurrentProcessId());
    DeleteUrlCacheEntryW(wurl);
    CHECK(URLDownloadToFileW(0, wurl, file, 0, 0) == S_OK);
    HANDLE f = CreateFileW(file, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    char body[64] = { 0 };
    DWORD got = 0;
    CHECK(f != INVALID_HANDLE_VALUE && ReadFile(f, body, sizeof(body) - 1, &got, 0) && !strcmp(body, "hello wininet"));
    CloseHandle(f);
    DeleteFileW(file);
    BYTE png[] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0, 0, 0, 13, 'I', 'H', 'D', 'R' };
    LPWSTR mime = 0;
    // Windows names PNG by its old name, image/x-png, unless asked for the new one
    CHECK(FindMimeFromData(0, 0, png, sizeof(png), 0, FMFD_DEFAULT, &mime, 0) == S_OK && mime && !wcscmp(mime, L"image/x-png"));
    if (mime) CoTaskMemFree(mime);
    mime = 0;
    CHECK(FindMimeFromData(0, 0, png, sizeof(png), 0, FMFD_RETURNUPDATEDIMGMIMES, &mime, 0) == S_OK && mime && !wcscmp(mime, L"image/png"));
    if (mime) CoTaskMemFree(mime);
    DWORD agent_size = sizeof(buf);
    CHECK(ObtainUserAgentString(0, buf, &agent_size) == S_OK && !strncmp(buf, "Mozilla/", 8));
}

static void crypto(void)
{
    HCRYPTPROV prov = 0;
    CHECK(CryptAcquireContextW(&prov, 0, 0, PROV_RSA_AES, CRYPT_VERIFYCONTEXT));
    BYTE out[64];
    DWORD n;
    // hashes against the published values
    struct { ALG_ID alg; DWORD size; const char *want; } hashes[] = {
        { CALG_MD5, 16, "900150983cd24fb0d6963f7d28e17f72" },
        { CALG_SHA1, 20, "a9993e364706816aba3e25717850c26c9cd0d89d" },
        { CALG_SHA_256, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" },
    };
    for (int i = 0; i < 3; i++) {
        HCRYPTHASH h = 0;
        CHECK(CryptCreateHash(prov, hashes[i].alg, 0, 0, &h) && CryptHashData(h, (const BYTE *)"abc", 3, 0));
        n = sizeof(out);
        CHECK(CryptGetHashParam(h, HP_HASHVAL, out, &n, 0) && n == hashes[i].size && hex_eq(out, hashes[i].want));
        CryptDestroyHash(h);
    }
    // HMAC-SHA256 (RFC 4231, case 2): the key as a raw blob
    struct { BLOBHEADER hdr; DWORD len; BYTE key[32]; } blob;
    blob.hdr.bType = PLAINTEXTKEYBLOB; blob.hdr.bVersion = CUR_BLOB_VERSION; blob.hdr.reserved = 0; blob.hdr.aiKeyAlg = CALG_RC2;
    blob.len = 4;
    memcpy(blob.key, "Jefe", 4);
    HCRYPTKEY key = 0;
    CHECK(CryptImportKey(prov, (BYTE *)&blob, sizeof(BLOBHEADER) + 4 + 4, 0, CRYPT_IPSEC_HMAC_KEY, &key));
    HCRYPTHASH mac = 0;
    HMAC_INFO info = { CALG_SHA_256, 0, 0, 0, 0 };
    CHECK(CryptCreateHash(prov, CALG_HMAC, key, 0, &mac) && CryptSetHashParam(mac, HP_HMAC_INFO, (BYTE *)&info, 0));
    CHECK(CryptHashData(mac, (const BYTE *)"what do ya want for nothing?", 28, 0));
    n = sizeof(out);
    CHECK(CryptGetHashParam(mac, HP_HASHVAL, out, &n, 0) && n == 32 &&
          hex_eq(out, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"));
    CryptDestroyHash(mac);
    CryptDestroyKey(key);
    // AES-256-CBC (SP 800-38A F.2.5), one block without padding
    blob.hdr.aiKeyAlg = CALG_AES_256;
    blob.len = 32;
    const char *k = "603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4";
    for (int i = 0; i < 32; i++) { unsigned v; sscanf(k + 2 * i, "%2x", &v); blob.key[i] = (BYTE)v; }
    CHECK(CryptImportKey(prov, (BYTE *)&blob, sizeof(blob), 0, 0, &key));
    BYTE iv[16];
    for (int i = 0; i < 16; i++) iv[i] = (BYTE)i;
    DWORD mode = CRYPT_MODE_CBC;
    CHECK(CryptSetKeyParam(key, KP_IV, iv, 0) && CryptSetKeyParam(key, KP_MODE, (BYTE *)&mode, 0));
    const char *pt = "6bc1bee22e409f96e93d7e117393172a";
    BYTE data[32];
    for (int i = 0; i < 16; i++) { unsigned v; sscanf(pt + 2 * i, "%2x", &v); data[i] = (BYTE)v; }
    n = 16;
    CHECK(CryptEncrypt(key, 0, FALSE, 0, data, &n, sizeof(data)) && n == 16 && hex_eq(data, "f58c4c04d6e5f1ba779eabfb5f7bfbd6"));
    CryptDestroyKey(key);
    BYTE r1[16], r2[16];
    CHECK(CryptGenRandom(prov, 16, r1) && CryptGenRandom(prov, 16, r2) && memcmp(r1, r2, 16));
    CryptReleaseContext(prov, 0);

    // Base64 and hex
    char text[64];
    n = sizeof(text);
    CHECK(CryptBinaryToStringA((const BYTE *)"abc", 3, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, text, &n) && !strcmp(text, "YWJj"));
    n = sizeof(out);
    CHECK(CryptStringToBinaryA("YWJj", 0, CRYPT_STRING_BASE64, out, &n, 0, 0) && n == 3 && !memcmp(out, "abc", 3));
    n = sizeof(text);
    CHECK(CryptBinaryToStringA((const BYTE *)"\x01\xAB", 2, CRYPT_STRING_HEXRAW | CRYPT_STRING_NOCRLF, text, &n) && !strcmp(text, "01ab"));

    // DPAPI: sealed to this user, opened back
    DATA_BLOB in = { 6, (BYTE *)"secret" }, sealed = { 0, 0 }, opened = { 0, 0 };
    CHECK(CryptProtectData(&in, L"test", 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &sealed) && sealed.cbData > 6);
    CHECK(CryptUnprotectData(&sealed, 0, 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &opened) && opened.cbData == 6 && !memcmp(opened.pbData, "secret", 6));
    LocalFree(sealed.pbData);
    LocalFree(opened.pbData);
    BYTE mem[16];
    memcpy(mem, "sixteen bytes!!!", 16);
    CHECK(CryptProtectMemory(mem, 16, CRYPTPROTECTMEMORY_SAME_PROCESS) && memcmp(mem, "sixteen bytes!!!", 16));
    CHECK(CryptUnprotectMemory(mem, 16, CRYPTPROTECTMEMORY_SAME_PROCESS) && !memcmp(mem, "sixteen bytes!!!", 16));

    // the root certificates of this computer
    HCERTSTORE store = CertOpenSystemStoreW(0, L"ROOT");
    CHECK(store != 0);
    int certs = 0, named = 0, hashed = 0, copied = 0;
    PCCERT_CONTEXT c = 0;
    while ((c = CertEnumCertificatesInStore(store, c)) != 0) {
        certs++;
        wchar_t name[256];
        if (CertGetNameStringW(c, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, 0, name, 256) > 1) named++;
        BYTE prop[20], calc[20];
        DWORD ps = 20, cs = 20;
        if (CertGetCertificateContextProperty(c, CERT_SHA1_HASH_PROP_ID, prop, &ps) &&
            CryptHashCertificate(0, CALG_SHA1, 0, c->pbCertEncoded, c->cbCertEncoded, calc, &cs) && !memcmp(prop, calc, 20))
            hashed++;
        PCCERT_CONTEXT dup = CertCreateCertificateContext(X509_ASN_ENCODING, c->pbCertEncoded, c->cbCertEncoded);
        if (dup && dup->pCertInfo->cExtension == c->pCertInfo->cExtension &&
            CompareFileTime(&dup->pCertInfo->NotAfter, &c->pCertInfo->NotAfter) == 0) copied++;
        if (dup) CertFreeCertificateContext(dup);
    }
    CHECK(certs > 5 && named == certs && hashed == certs && copied == certs);
    CertCloseStore(store, 0);
}

// winsvc (windows.h): the services of this computer, read only -- nothing is created, started or stopped
static SERVICE_STATUS g_status;            // as a service keeps it
static SERVICE_STATUS_HANDLE g_handle;

static void WINAPI service_main(DWORD argc, LPWSTR *argv) { (void)argc; (void)argv; }

static void services(void)
{
    SC_HANDLE scm = OpenSCManagerW(0, 0, SC_MANAGER_CONNECT | SC_MANAGER_ENUMERATE_SERVICE);
    CHECK(scm != 0);
    SC_HANDLE svc = OpenServiceW(scm, L"EventLog", SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    CHECK(svc != 0);
    SERVICE_STATUS_PROCESS sp;
    DWORD need = 0;
    CHECK(QueryServiceStatusEx(svc, SC_STATUS_PROCESS_INFO, (LPBYTE)&sp, sizeof(sp), &need));
    CHECK(sp.dwCurrentState == SERVICE_RUNNING && sp.dwProcessId != 0 && (sp.dwServiceType & SERVICE_WIN32));
    CHECK(QueryServiceStatus(svc, &g_status) && g_status.dwCurrentState == SERVICE_RUNNING);
    CHECK(!QueryServiceConfigW(svc, 0, 0, &need) && GetLastError() == ERROR_INSUFFICIENT_BUFFER && need > sizeof(QUERY_SERVICE_CONFIGW));
    LPQUERY_SERVICE_CONFIGW cfg = malloc(need);
    CHECK(QueryServiceConfigW(svc, cfg, need, &need));
    CHECK(cfg->dwStartType == SERVICE_AUTO_START && StrStrIW(cfg->lpBinaryPathName, L"svchost.exe") && cfg->lpDisplayName[0]);
    BYTE desc[2048];
    CHECK(QueryServiceConfig2W(svc, SERVICE_CONFIG_DESCRIPTION, desc, sizeof(desc), &need));
    CHECK(((LPSERVICE_DESCRIPTIONW)desc)->lpDescription && ((LPSERVICE_DESCRIPTIONW)desc)->lpDescription[0]);
    wchar_t name[256];
    DWORD chars = 256;
    CHECK(GetServiceDisplayNameW(scm, L"EventLog", name, &chars) && !wcscmp(name, cfg->lpDisplayName));
    chars = 256;
    CHECK(GetServiceKeyNameW(scm, cfg->lpDisplayName, name, &chars) && !_wcsicmp(name, L"EventLog"));
    free(cfg);
    CloseServiceHandle(svc);

    // the whole list: EventLog in it, in the same process
    DWORD count = 0, resume = 0;
    EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL, 0, 0, &need, &count, &resume, 0);
    BYTE *list = malloc(need + 4096);
    resume = 0;
    CHECK(EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL, list, need + 4096, &need, &count, &resume, 0));
    int found = 0;
    LPENUM_SERVICE_STATUS_PROCESSW e = (LPENUM_SERVICE_STATUS_PROCESSW)list;
    for (DWORD i = 0; i < count; i++)
        if (!_wcsicmp(e[i].lpServiceName, L"EventLog")) { found = 1; CHECK(e[i].ServiceStatusProcess.dwProcessId == sp.dwProcessId); }
    CHECK(found && count > 20);
    free(list);
    CHECK(!OpenServiceW(scm, L"WinCC no such service", SERVICE_QUERY_STATUS) && GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST);
    CloseServiceHandle(scm);

    // a program started by hand, not by Windows as a service: the dispatcher says so
    SERVICE_TABLE_ENTRYW table[] = { { L"WinCCTest", service_main }, { 0, 0 } };
    CHECK(!StartServiceCtrlDispatcherW(table) && GetLastError() == ERROR_FAILED_SERVICE_CONTROLLER_CONNECT);
    CHECK(g_handle == 0);
}

// iphlpapi.h and icmpapi.h: the network of this computer; its own TCP connection and UDP port are
// looked for in the tables, 127.0.0.1 and ::1 are pinged
static void network(void)
{
    DWORD pid = GetCurrentProcessId();
    ULONG size = 0;
    CHECK(GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_GATEWAYS, 0, 0, &size) == ERROR_BUFFER_OVERFLOW && size > 0);
    PIP_ADAPTER_ADDRESSES all = malloc(size);
    CHECK(GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_GATEWAYS, 0, all, &size) == NO_ERROR);
    int adapters = 0, up_with_ip = 0, loopback = 0;
    IF_INDEX loop_index = 0;
    for (PIP_ADAPTER_ADDRESSES a = all; a; a = a->Next) {
        adapters++;
        CHECK(a->Length >= 376 && a->FriendlyName && a->AdapterName && a->AdapterName[0] == '{');
        if (a->OperStatus == IfOperStatusUp && a->FirstUnicastAddress) up_with_ip++;
        for (PIP_ADAPTER_UNICAST_ADDRESS u = a->FirstUnicastAddress; u; u = u->Next) {
            CHECK(u->Address.lpSockaddr && (u->Address.lpSockaddr->sa_family == AF_INET || u->Address.lpSockaddr->sa_family == AF_INET6));
            if (u->Address.lpSockaddr->sa_family == AF_INET &&
                ((sockaddr_in *)u->Address.lpSockaddr)->sin_addr.s_addr == htonl(INADDR_LOOPBACK)) {
                loopback = 1;
                loop_index = a->IfIndex;
                CHECK(a->IfType == IF_TYPE_SOFTWARE_LOOPBACK && u->OnLinkPrefixLength == 8);
            }
        }
    }
    CHECK(adapters > 0 && up_with_ip > 0 && loopback);
    free(all);

    size = 0;
    GetAdaptersInfo(0, &size);
    if (size) {
        PIP_ADAPTER_INFO info = malloc(size);
        CHECK(GetAdaptersInfo(info, &size) == NO_ERROR && info->Description[0]);
        free(info);
    }
    size = 0;
    GetNetworkParams(0, &size);
    PFIXED_INFO fi = malloc(size);
    char host[256];
    CHECK(GetNetworkParams(fi, &size) == NO_ERROR && gethostname(host, sizeof(host)) == 0 && !_stricmp(fi->HostName, host));
    free(fi);
    DWORD count = 0;
    CHECK(GetNumberOfInterfaces(&count) == NO_ERROR && count > 0);
    MIB_IFROW row;
    memset(&row, 0, sizeof(row));
    row.dwIndex = loop_index;
    CHECK(GetIfEntry(&row) == NO_ERROR && row.dwType == IF_TYPE_SOFTWARE_LOOPBACK);
    char ifname[256];
    CHECK(if_indextoname(loop_index, ifname) && if_nametoindex(ifname) == loop_index);
    DWORD best = 0;
    CHECK(GetBestInterface(htonl(INADDR_LOOPBACK), &best) == NO_ERROR && best == loop_index);

    size = 0;
    GetIpAddrTable(0, &size, FALSE);
    PMIB_IPADDRTABLE at = malloc(size);
    CHECK(GetIpAddrTable(at, &size, TRUE) == NO_ERROR);
    int has_loop = 0;
    for (DWORD i = 0; i < at->dwNumEntries; i++)
        if (at->table[i].dwAddr == htonl(INADDR_LOOPBACK)) { has_loop = 1; CHECK(at->table[i].dwIndex == loop_index && at->table[i].dwMask == htonl(0xFF000000)); }
    CHECK(has_loop);
    free(at);
    size = 0;
    GetIpForwardTable(0, &size, FALSE);
    PMIB_IPFORWARDTABLE ft = malloc(size);
    CHECK(GetIpForwardTable(ft, &size, TRUE) == NO_ERROR && ft->dwNumEntries > 0);
    int loop_route = 0;
    for (DWORD i = 0; i < ft->dwNumEntries; i++)
        if (ft->table[i].dwForwardDest == htonl(0x7F000000) && ft->table[i].dwForwardMask == htonl(0xFF000000)) loop_route = 1;
    CHECK(loop_route);
    free(ft);
    size = 0;
    DWORD r = GetIpNetTable(0, &size, FALSE);
    CHECK(r == ERROR_INSUFFICIENT_BUFFER || r == ERROR_NO_DATA);

    // its own TCP connection (a listener and both ends) and UDP port
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP), cs = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKET us = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in a = { 0 };
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int alen = sizeof(a);
    bind(ls, (sockaddr *)&a, sizeof(a));
    listen(ls, 1);
    getsockname(ls, (sockaddr *)&a, &alen);
    USHORT tport = a.sin_port;
    CHECK(connect(cs, (sockaddr *)&a, sizeof(a)) == 0);
    SOCKET as = accept(ls, 0, 0);
    a.sin_port = 0;
    bind(us, (sockaddr *)&a, sizeof(a));
    alen = sizeof(a);
    getsockname(us, (sockaddr *)&a, &alen);
    USHORT uport = a.sin_port;

    DWORD dsize = 0;
    GetExtendedTcpTable(0, &dsize, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0);
    PMIB_TCPTABLE_OWNER_PID tt = malloc(dsize + 4096);
    dsize += 4096;
    CHECK(GetExtendedTcpTable(tt, &dsize, TRUE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR);
    int listening = 0, established = 0;
    for (DWORD i = 0; i < tt->dwNumEntries; i++) {
        MIB_TCPROW_OWNER_PID *t = &tt->table[i];
        if (t->dwOwningPid != pid) continue;
        if (t->dwState == MIB_TCP_STATE_LISTEN && (USHORT)t->dwLocalPort == tport) listening = 1;
        if (t->dwState == MIB_TCP_STATE_ESTAB && ((USHORT)t->dwLocalPort == tport || (USHORT)t->dwRemotePort == tport)) established++;
    }
    CHECK(listening && established == 2);
    free(tt);
    dsize = 0;
    GetExtendedUdpTable(0, &dsize, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
    PMIB_UDPTABLE_OWNER_PID ut = malloc(dsize + 4096);
    dsize += 4096;
    CHECK(GetExtendedUdpTable(ut, &dsize, TRUE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR);
    int udp_found = 0;
    for (DWORD i = 0; i < ut->dwNumEntries; i++)
        if (ut->table[i].dwOwningPid == pid && (USHORT)ut->table[i].dwLocalPort == uport && ut->table[i].dwLocalAddr == htonl(INADDR_LOOPBACK)) udp_found = 1;
    CHECK(udp_found);
    free(ut);
    size = 0;
    GetTcpTable(0, &size, FALSE);
    PMIB_TCPTABLE plain = malloc(size + 4096);
    size += 4096;
    CHECK(GetTcpTable(plain, &size, TRUE) == NO_ERROR);
    int plain_listen = 0;
    for (DWORD i = 0; i < plain->dwNumEntries; i++)
        if (plain->table[i].dwState == MIB_TCP_STATE_LISTEN && (USHORT)plain->table[i].dwLocalPort == tport) plain_listen = 1;
    CHECK(plain_listen);
    free(plain);
    MIB_TCPSTATS ts;
    MIB_IPSTATS is;
    MIB_UDPSTATS us_stats;
    CHECK(GetTcpStatistics(&ts) == NO_ERROR && ts.dwNumConns >= 2 && ts.dwCurrEstab >= 2);
    CHECK(GetIpStatistics(&is) == NO_ERROR && is.dwNumIf > 0 && is.dwNumAddr > 0);
    CHECK(GetUdpStatistics(&us_stats) == NO_ERROR && us_stats.dwNumAddrs > 0);
    closesocket(as); closesocket(cs); closesocket(ls); closesocket(us);

    // ping 127.0.0.1 and ::1
    HANDLE icmp = IcmpCreateFile();
    CHECK(icmp != INVALID_HANDLE_VALUE);
    char data[] = "WinCC ping";
    BYTE reply[sizeof(ICMP_ECHO_REPLY) + sizeof(data) + 8 + 64];
    IPAddr to;
    inet_pton(AF_INET, "127.0.0.1", &to);
    DWORD n = IcmpSendEcho(icmp, to, data, sizeof(data), 0, reply, sizeof(reply), 2000);
    PICMP_ECHO_REPLY er = (PICMP_ECHO_REPLY)reply;
    CHECK(n == 1 && er->Status == IP_SUCCESS && er->Address == to && er->DataSize == sizeof(data) && !memcmp(er->Data, data, sizeof(data)));
    IcmpCloseHandle(icmp);
    HANDLE icmp6 = Icmp6CreateFile();
    CHECK(icmp6 != INVALID_HANDLE_VALUE);
    sockaddr_in6 src6 = { 0 }, dst6 = { 0 };
    src6.sin6_family = dst6.sin6_family = AF_INET6;
    inet_pton(AF_INET6, "::1", &src6.sin6_addr);
    inet_pton(AF_INET6, "::1", &dst6.sin6_addr);
    BYTE reply6[sizeof(ICMPV6_ECHO_REPLY) + sizeof(data) + 8 + 64];
    n = Icmp6SendEcho2(icmp6, 0, 0, 0, &src6, &dst6, data, sizeof(data), 0, reply6, sizeof(reply6), 2000);
    CHECK(n == 1 && Icmp6ParseReplies(reply6, sizeof(reply6)) == 1 && ((PICMPV6_ECHO_REPLY)reply6)->Status == IP_SUCCESS);
    IcmpCloseHandle(icmp6);
}

int main(void)
{
    start_server();
    services();
    network();
    toolhelp_and_psapi();
    sessions();
    paths_and_strings();
    internet();
    crypto();
    closesocket(g_listen);
    if (g_bad) printf("failed: %d\n", g_bad);
    return g_bad;
}
