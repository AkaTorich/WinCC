// shlwapi.h of WinCC: the light helpers of the shell (shlwapi.dll) -- paths (join, split, check,
// shorten), URLs (parts, escapes, file <-> URL), strings (search and compare without case,
// numbers, sizes "1.5 MB"), the registry by one call, file types. Paths given to the Path...
// functions that write must have room for MAX_PATH characters.
#pragma once
#include <windows.h>
#pragma comment(lib, "shlwapi")

#define LWSTDAPI_(t) t WINAPI

// ---- paths ----
BOOL WINAPI PathFileExistsA(LPCSTR path);
BOOL WINAPI PathFileExistsW(LPCWSTR path);
BOOL WINAPI PathIsDirectoryA(LPCSTR path);
BOOL WINAPI PathIsDirectoryW(LPCWSTR path);
BOOL WINAPI PathIsDirectoryEmptyA(LPCSTR path);
BOOL WINAPI PathIsDirectoryEmptyW(LPCWSTR path);
BOOL WINAPI PathIsRelativeA(LPCSTR path);
BOOL WINAPI PathIsRelativeW(LPCWSTR path);
BOOL WINAPI PathIsRootA(LPCSTR path);
BOOL WINAPI PathIsRootW(LPCWSTR path);
BOOL WINAPI PathIsUNCA(LPCSTR path);
BOOL WINAPI PathIsUNCW(LPCWSTR path);
BOOL WINAPI PathIsNetworkPathA(LPCSTR path);
BOOL WINAPI PathIsNetworkPathW(LPCWSTR path);
BOOL WINAPI PathIsURLA(LPCSTR path);
BOOL WINAPI PathIsURLW(LPCWSTR path);
BOOL WINAPI PathIsSameRootA(LPCSTR a, LPCSTR b);
BOOL WINAPI PathIsSameRootW(LPCWSTR a, LPCWSTR b);
BOOL WINAPI PathIsPrefixA(LPCSTR prefix, LPCSTR path);
BOOL WINAPI PathIsPrefixW(LPCWSTR prefix, LPCWSTR path);
BOOL WINAPI PathIsFileSpecA(LPCSTR path);
BOOL WINAPI PathIsFileSpecW(LPCWSTR path);
BOOL WINAPI PathMatchSpecA(LPCSTR file, LPCSTR spec);              // "*.c"
BOOL WINAPI PathMatchSpecW(LPCWSTR file, LPCWSTR spec);
LPSTR WINAPI PathCombineA(LPSTR out, LPCSTR dir, LPCSTR file);      // out: MAX_PATH
LPWSTR WINAPI PathCombineW(LPWSTR out, LPCWSTR dir, LPCWSTR file);
BOOL WINAPI PathAppendA(LPSTR path, LPCSTR more);
BOOL WINAPI PathAppendW(LPWSTR path, LPCWSTR more);
LPSTR WINAPI PathAddBackslashA(LPSTR path);
LPWSTR WINAPI PathAddBackslashW(LPWSTR path);
LPSTR WINAPI PathRemoveBackslashA(LPSTR path);
LPWSTR WINAPI PathRemoveBackslashW(LPWSTR path);
BOOL WINAPI PathRemoveFileSpecA(LPSTR path);                        // C:\a\b.txt -> C:\a
BOOL WINAPI PathRemoveFileSpecW(LPWSTR path);
void WINAPI PathStripPathA(LPSTR path);                             // C:\a\b.txt -> b.txt
void WINAPI PathStripPathW(LPWSTR path);
BOOL WINAPI PathStripToRootA(LPSTR path);                           // C:\a\b.txt -> C:\
BOOL WINAPI PathStripToRootW(LPWSTR path);
LPSTR WINAPI PathFindFileNameA(LPCSTR path);
LPWSTR WINAPI PathFindFileNameW(LPCWSTR path);
LPSTR WINAPI PathFindExtensionA(LPCSTR path);                       // ".txt" or the end of the string
LPWSTR WINAPI PathFindExtensionW(LPCWSTR path);
LPSTR WINAPI PathFindNextComponentA(LPCSTR path);
LPWSTR WINAPI PathFindNextComponentW(LPCWSTR path);
BOOL WINAPI PathFindOnPathA(LPSTR file, LPCSTR *dirs);              // dirs: 0 -- the folders of PATH
BOOL WINAPI PathFindOnPathW(LPWSTR file, LPCWSTR *dirs);
LPSTR WINAPI PathGetArgsA(LPCSTR path);
LPWSTR WINAPI PathGetArgsW(LPCWSTR path);
void WINAPI PathRemoveArgsA(LPSTR path);
void WINAPI PathRemoveArgsW(LPWSTR path);
BOOL WINAPI PathRenameExtensionA(LPSTR path, LPCSTR ext);
BOOL WINAPI PathRenameExtensionW(LPWSTR path, LPCWSTR ext);
void WINAPI PathRemoveExtensionA(LPSTR path);
void WINAPI PathRemoveExtensionW(LPWSTR path);
BOOL WINAPI PathAddExtensionA(LPSTR path, LPCSTR ext);
BOOL WINAPI PathAddExtensionW(LPWSTR path, LPCWSTR ext);
BOOL WINAPI PathCanonicalizeA(LPSTR out, LPCSTR path);              // removes . and ..
BOOL WINAPI PathCanonicalizeW(LPWSTR out, LPCWSTR path);
BOOL WINAPI PathRelativePathToA(LPSTR out, LPCSTR from, DWORD from_attr, LPCSTR to, DWORD to_attr);
BOOL WINAPI PathRelativePathToW(LPWSTR out, LPCWSTR from, DWORD from_attr, LPCWSTR to, DWORD to_attr);
int WINAPI PathCommonPrefixA(LPCSTR a, LPCSTR b, LPSTR out);
int WINAPI PathCommonPrefixW(LPCWSTR a, LPCWSTR b, LPWSTR out);
LPSTR WINAPI PathSkipRootA(LPCSTR path);
LPWSTR WINAPI PathSkipRootW(LPCWSTR path);
int WINAPI PathGetDriveNumberA(LPCSTR path);                        // 0 -- A:, 2 -- C:, -1 -- none
int WINAPI PathGetDriveNumberW(LPCWSTR path);
LPSTR WINAPI PathBuildRootA(LPSTR root, int drive);
LPWSTR WINAPI PathBuildRootW(LPWSTR root, int drive);
void WINAPI PathQuoteSpacesA(LPSTR path);
void WINAPI PathQuoteSpacesW(LPWSTR path);
void WINAPI PathUnquoteSpacesA(LPSTR path);
void WINAPI PathUnquoteSpacesW(LPWSTR path);
BOOL WINAPI PathCompactPathExA(LPSTR out, LPCSTR path, UINT max_chars, DWORD flags);   // C:\...\file.txt
BOOL WINAPI PathCompactPathExW(LPWSTR out, LPCWSTR path, UINT max_chars, DWORD flags);
BOOL WINAPI PathCompactPathA(HDC dc, LPSTR path, UINT width);
BOOL WINAPI PathCompactPathW(HDC dc, LPWSTR path, UINT width);
BOOL WINAPI PathSearchAndQualifyA(LPCSTR path, LPSTR out, UINT size);
BOOL WINAPI PathSearchAndQualifyW(LPCWSTR path, LPWSTR out, UINT size);
BOOL WINAPI PathUnExpandEnvStringsA(LPCSTR path, LPSTR out, UINT size);   // C:\Users\me -> %USERPROFILE%
BOOL WINAPI PathUnExpandEnvStringsW(LPCWSTR path, LPWSTR out, UINT size);
void WINAPI PathUndecorateA(LPSTR path);
void WINAPI PathUndecorateW(LPWSTR path);
LPCSTR WINAPI PathFindSuffixArrayA(LPCSTR path, const LPCSTR *suffixes, int count);
LPCWSTR WINAPI PathFindSuffixArrayW(LPCWSTR path, const LPCWSTR *suffixes, int count);

// ---- URLs ----
#define URL_UNESCAPE 0x10000000
#define URL_ESCAPE_UNSAFE 0x20000000
#define URL_PLUGGABLE_PROTOCOL 0x40000000
#define URL_WININET_COMPATIBILITY 0x80000000
#define URL_DONT_ESCAPE_EXTRA_INFO 0x02000000
#define URL_DONT_UNESCAPE_EXTRA_INFO URL_DONT_ESCAPE_EXTRA_INFO
#define URL_BROWSER_MODE URL_DONT_ESCAPE_EXTRA_INFO
#define URL_ESCAPE_SPACES_ONLY 0x04000000
#define URL_DONT_SIMPLIFY 0x08000000
#define URL_NO_META URL_DONT_SIMPLIFY
#define URL_UNESCAPE_INPLACE 0x00100000
#define URL_CONVERT_IF_DOSPATH 0x00200000
#define URL_UNESCAPE_HIGH_ANSI_ONLY 0x00400000
#define URL_INTERNAL_PATH 0x00800000
#define URL_FILE_USE_PATHURL 0x00010000
#define URL_ESCAPE_PERCENT 0x00001000
#define URL_ESCAPE_SEGMENT_ONLY 0x00002000
#define URL_ESCAPE_AS_UTF8 0x00040000
#define URL_PARTFLAG_KEEPSCHEME 0x00000001

typedef enum {
    URL_PART_NONE = 0, URL_PART_SCHEME = 1, URL_PART_HOSTNAME, URL_PART_USERNAME, URL_PART_PASSWORD,
    URL_PART_PORT, URL_PART_QUERY
} URL_PART;

typedef enum { URLIS_URL, URLIS_OPAQUE, URLIS_NOHISTORY, URLIS_FILEURL, URLIS_APPLIABLE, URLIS_DIRECTORY, URLIS_HASQUERY } URLIS;

HRESULT WINAPI UrlEscapeA(LPCSTR url, LPSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlEscapeW(LPCWSTR url, LPWSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlUnescapeA(LPSTR url, LPSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlUnescapeW(LPWSTR url, LPWSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlCanonicalizeA(LPCSTR url, LPSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlCanonicalizeW(LPCWSTR url, LPWSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlCombineA(LPCSTR base, LPCSTR relative, LPSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlCombineW(LPCWSTR base, LPCWSTR relative, LPWSTR out, LPDWORD size, DWORD flags);
HRESULT WINAPI UrlGetPartA(LPCSTR url, LPSTR out, LPDWORD size, DWORD part, DWORD flags);
HRESULT WINAPI UrlGetPartW(LPCWSTR url, LPWSTR out, LPDWORD size, DWORD part, DWORD flags);
BOOL WINAPI UrlIsA(LPCSTR url, URLIS what);
BOOL WINAPI UrlIsW(LPCWSTR url, URLIS what);
HRESULT WINAPI UrlCreateFromPathA(LPCSTR path, LPSTR url, LPDWORD size, DWORD reserved);   // C:\a b -> file:///C:/a%20b
HRESULT WINAPI UrlCreateFromPathW(LPCWSTR path, LPWSTR url, LPDWORD size, DWORD reserved);
HRESULT WINAPI PathCreateFromUrlA(LPCSTR url, LPSTR path, LPDWORD size, DWORD reserved);
HRESULT WINAPI PathCreateFromUrlW(LPCWSTR url, LPWSTR path, LPDWORD size, DWORD reserved);
LPCSTR WINAPI UrlGetLocationA(LPCSTR url);
LPCWSTR WINAPI UrlGetLocationW(LPCWSTR url);
int WINAPI UrlCompareA(LPCSTR a, LPCSTR b, BOOL ignore_slash);
int WINAPI UrlCompareW(LPCWSTR a, LPCWSTR b, BOOL ignore_slash);
HRESULT WINAPI HashData(LPBYTE data, DWORD size, LPBYTE hash, DWORD hash_size);
HRESULT WINAPI UrlHashA(LPCSTR url, LPBYTE hash, DWORD hash_size);
HRESULT WINAPI UrlHashW(LPCWSTR url, LPBYTE hash, DWORD hash_size);

// ---- strings ----
#define STIF_DEFAULT 0x00000000L
#define STIF_SUPPORT_HEX 0x00000001L       // StrToIntEx: "0x1F" too

LPSTR WINAPI StrStrA(LPCSTR text, LPCSTR what);
LPWSTR WINAPI StrStrW(LPCWSTR text, LPCWSTR what);
LPSTR WINAPI StrStrIA(LPCSTR text, LPCSTR what);                    // without regard to case
LPWSTR WINAPI StrStrIW(LPCWSTR text, LPCWSTR what);
LPSTR WINAPI StrRStrIA(LPCSTR text, LPCSTR end, LPCSTR what);
LPWSTR WINAPI StrRStrIW(LPCWSTR text, LPCWSTR end, LPCWSTR what);
LPSTR WINAPI StrChrA(LPCSTR text, WORD c);
LPWSTR WINAPI StrChrW(LPCWSTR text, WCHAR c);
LPSTR WINAPI StrChrIA(LPCSTR text, WORD c);
LPWSTR WINAPI StrChrIW(LPCWSTR text, WCHAR c);
LPSTR WINAPI StrRChrA(LPCSTR text, LPCSTR end, WORD c);
LPWSTR WINAPI StrRChrW(LPCWSTR text, LPCWSTR end, WCHAR c);
LPSTR WINAPI StrPBrkA(LPCSTR text, LPCSTR set);
LPWSTR WINAPI StrPBrkW(LPCWSTR text, LPCWSTR set);
int WINAPI StrSpnA(LPCSTR text, LPCSTR set);
int WINAPI StrSpnW(LPCWSTR text, LPCWSTR set);
int WINAPI StrCSpnA(LPCSTR text, LPCSTR set);
int WINAPI StrCSpnW(LPCWSTR text, LPCWSTR set);
int WINAPI StrCSpnIA(LPCSTR text, LPCSTR set);
int WINAPI StrCSpnIW(LPCWSTR text, LPCWSTR set);
int WINAPI StrCmpW(LPCWSTR a, LPCWSTR b);
int WINAPI StrCmpIW(LPCWSTR a, LPCWSTR b);
int WINAPI StrCmpNA(LPCSTR a, LPCSTR b, int n);
int WINAPI StrCmpNW(LPCWSTR a, LPCWSTR b, int n);
int WINAPI StrCmpNIA(LPCSTR a, LPCSTR b, int n);
int WINAPI StrCmpNIW(LPCWSTR a, LPCWSTR b, int n);
int WINAPI StrCmpLogicalW(LPCWSTR a, LPCWSTR b);                    // as Explorer sorts: "file2" before "file10"
BOOL WINAPI StrIsIntlEqualA(BOOL case_sensitive, LPCSTR a, LPCSTR b, int n);
BOOL WINAPI StrIsIntlEqualW(BOOL case_sensitive, LPCWSTR a, LPCWSTR b, int n);
LPWSTR WINAPI StrCpyW(LPWSTR d, LPCWSTR s);
LPWSTR WINAPI StrCpyNW(LPWSTR d, LPCWSTR s, int n);
LPWSTR WINAPI StrCatW(LPWSTR d, LPCWSTR s);
LPSTR WINAPI StrNCatA(LPSTR d, LPCSTR s, int n);
LPWSTR WINAPI StrNCatW(LPWSTR d, LPCWSTR s, int n);
LPSTR WINAPI StrCatBuffA(LPSTR d, LPCSTR s, int size);
LPWSTR WINAPI StrCatBuffW(LPWSTR d, LPCWSTR s, int size);
LPSTR WINAPI StrDupA(LPCSTR s);                                     // freed by LocalFree
LPWSTR WINAPI StrDupW(LPCWSTR s);
int WINAPI StrToIntA(LPCSTR s);
int WINAPI StrToIntW(LPCWSTR s);
BOOL WINAPI StrToIntExA(LPCSTR s, DWORD flags, int *out);
BOOL WINAPI StrToIntExW(LPCWSTR s, DWORD flags, int *out);
BOOL WINAPI StrToInt64ExA(LPCSTR s, DWORD flags, LONGLONG *out);
BOOL WINAPI StrToInt64ExW(LPCWSTR s, DWORD flags, LONGLONG *out);
BOOL WINAPI StrTrimA(LPSTR s, LPCSTR chars);                        // chars removed at both ends
BOOL WINAPI StrTrimW(LPWSTR s, LPCWSTR chars);
LPSTR WINAPI StrFormatByteSizeA(DWORD size, LPSTR out, UINT chars);   // 1536 -> "1.50 KB"
LPWSTR WINAPI StrFormatByteSizeW(LONGLONG size, LPWSTR out, UINT chars);
LPSTR WINAPI StrFormatByteSize64A(LONGLONG size, LPSTR out, UINT chars);
LPSTR WINAPI StrFormatKBSizeA(LONGLONG size, LPSTR out, UINT chars);  // "1,024 KB"
LPWSTR WINAPI StrFormatKBSizeW(LONGLONG size, LPWSTR out, UINT chars);
int WINAPI StrFromTimeIntervalA(LPSTR out, UINT chars, DWORD ms, int digits);
int WINAPI StrFromTimeIntervalW(LPWSTR out, UINT chars, DWORD ms, int digits);
HRESULT WINAPI SHStrDupA(LPCSTR s, LPWSTR *out);                    // freed by CoTaskMemFree
HRESULT WINAPI SHStrDupW(LPCWSTR s, LPWSTR *out);
int WINAPIV wnsprintfA(LPSTR out, int size, LPCSTR format, ...);
int WINAPIV wnsprintfW(LPWSTR out, int size, LPCWSTR format, ...);
int WINAPI wvnsprintfA(LPSTR out, int size, LPCSTR format, va_list args);
int WINAPI wvnsprintfW(LPWSTR out, int size, LPCWSTR format, va_list args);
BOOL WINAPI IsCharSpaceA(CHAR c);
BOOL WINAPI IsCharSpaceW(WCHAR c);
BOOL WINAPI ChrCmpIA(WORD a, WORD b);
BOOL WINAPI ChrCmpIW(WCHAR a, WCHAR b);

// ---- the registry by one call ----
#define SRRF_RT_REG_NONE 0x00000001
#define SRRF_RT_REG_SZ 0x00000002
#define SRRF_RT_REG_EXPAND_SZ 0x00000004
#define SRRF_RT_REG_BINARY 0x00000008
#define SRRF_RT_REG_DWORD 0x00000010
#define SRRF_RT_REG_MULTI_SZ 0x00000020
#define SRRF_RT_REG_QWORD 0x00000040
#define SRRF_RT_ANY 0x0000FFFF
#define SRRF_NOEXPAND 0x10000000
#define SRRF_ZEROONFAILURE 0x20000000

LSTATUS WINAPI SHGetValueA(HKEY key, LPCSTR sub, LPCSTR value, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHGetValueW(HKEY key, LPCWSTR sub, LPCWSTR value, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHSetValueA(HKEY key, LPCSTR sub, LPCSTR value, DWORD type, LPCVOID data, DWORD size);
LSTATUS WINAPI SHSetValueW(HKEY key, LPCWSTR sub, LPCWSTR value, DWORD type, LPCVOID data, DWORD size);
LSTATUS WINAPI SHRegGetValueA(HKEY key, LPCSTR sub, LPCSTR value, DWORD flags, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHRegGetValueW(HKEY key, LPCWSTR sub, LPCWSTR value, DWORD flags, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHQueryValueExA(HKEY key, LPCSTR value, DWORD *reserved, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHQueryValueExW(HKEY key, LPCWSTR value, DWORD *reserved, DWORD *type, void *data, DWORD *size);
LSTATUS WINAPI SHDeleteValueA(HKEY key, LPCSTR sub, LPCSTR value);
LSTATUS WINAPI SHDeleteValueW(HKEY key, LPCWSTR sub, LPCWSTR value);
LSTATUS WINAPI SHDeleteKeyA(HKEY key, LPCSTR sub);                  // with everything under it
LSTATUS WINAPI SHDeleteKeyW(HKEY key, LPCWSTR sub);
LSTATUS WINAPI SHDeleteEmptyKeyA(HKEY key, LPCSTR sub);
LSTATUS WINAPI SHDeleteEmptyKeyW(HKEY key, LPCWSTR sub);
LSTATUS WINAPI SHCopyKeyA(HKEY from, LPCSTR sub, HKEY to, DWORD reserved);
LSTATUS WINAPI SHCopyKeyW(HKEY from, LPCWSTR sub, HKEY to, DWORD reserved);
LSTATUS WINAPI SHEnumKeyExA(HKEY key, DWORD index, LPSTR name, LPDWORD size);
LSTATUS WINAPI SHEnumKeyExW(HKEY key, DWORD index, LPWSTR name, LPDWORD size);
LSTATUS WINAPI SHEnumValueA(HKEY key, DWORD index, LPSTR name, LPDWORD name_size, LPDWORD type, void *data, LPDWORD size);
LSTATUS WINAPI SHEnumValueW(HKEY key, DWORD index, LPWSTR name, LPDWORD name_size, LPDWORD type, void *data, LPDWORD size);
LSTATUS WINAPI SHQueryInfoKeyA(HKEY key, LPDWORD subkeys, LPDWORD max_subkey, LPDWORD values, LPDWORD max_value);
LSTATUS WINAPI SHQueryInfoKeyW(HKEY key, LPDWORD subkeys, LPDWORD max_subkey, LPDWORD values, LPDWORD max_value);

// ---- file types: which program opens .txt ----
typedef enum {
    ASSOCF_NONE = 0x00000000, ASSOCF_INIT_NOREMAPCLSID = 0x00000001, ASSOCF_INIT_BYEXENAME = 0x00000002,
    ASSOCF_OPEN_BYEXENAME = 0x00000002, ASSOCF_INIT_DEFAULTTOSTAR = 0x00000004, ASSOCF_INIT_DEFAULTTOFOLDER = 0x00000008,
    ASSOCF_NOUSERSETTINGS = 0x00000010, ASSOCF_NOTRUNCATE = 0x00000020, ASSOCF_VERIFY = 0x00000040,
    ASSOCF_REMAPRUNDLL = 0x00000080, ASSOCF_NOFIXUPS = 0x00000100, ASSOCF_IGNOREBASECLASS = 0x00000200,
    ASSOCF_INIT_IGNOREUNKNOWN = 0x00000400, ASSOCF_INIT_FIXED_PROGID = 0x00000800, ASSOCF_IS_PROTOCOL = 0x00001000,
    ASSOCF_INIT_FOR_FILE = 0x00002000
} ASSOCF_VALUES;
typedef DWORD ASSOCF;

typedef enum {
    ASSOCSTR_COMMAND = 1,                   // "C:\Windows\notepad.exe" "%1"
    ASSOCSTR_EXECUTABLE,                    // C:\Windows\notepad.exe
    ASSOCSTR_FRIENDLYDOCNAME,               // "Text Document"
    ASSOCSTR_FRIENDLYAPPNAME,               // "Notepad"
    ASSOCSTR_NOOPEN,
    ASSOCSTR_SHELLNEWVALUE,
    ASSOCSTR_DDECOMMAND,
    ASSOCSTR_DDEIFEXEC,
    ASSOCSTR_DDEAPPLICATION,
    ASSOCSTR_DDETOPIC,
    ASSOCSTR_INFOTIP,
    ASSOCSTR_QUICKTIP,
    ASSOCSTR_TILEINFO,
    ASSOCSTR_CONTENTTYPE,                   // "text/plain"
    ASSOCSTR_DEFAULTICON,
    ASSOCSTR_SHELLEXTENSION,
    ASSOCSTR_DROPTARGET,
    ASSOCSTR_DELEGATEEXECUTE,
    ASSOCSTR_SUPPORTED_URI_PROTOCOLS,
    ASSOCSTR_PROGID,
    ASSOCSTR_APPID,
    ASSOCSTR_APPPUBLISHER,
    ASSOCSTR_APPICONREFERENCE,
    ASSOCSTR_MAX
} ASSOCSTR;

HRESULT WINAPI AssocQueryStringA(ASSOCF flags, ASSOCSTR what, LPCSTR assoc, LPCSTR extra, LPSTR out, DWORD *chars);
HRESULT WINAPI AssocQueryStringW(ASSOCF flags, ASSOCSTR what, LPCWSTR assoc, LPCWSTR extra, LPWSTR out, DWORD *chars);
BOOL WINAPI AssocIsDangerous(LPCWSTR type);                         // ".exe", ".bat"... -- TRUE

// ---- colors, the OS, the rest ----
void WINAPI ColorRGBToHLS(COLORREF rgb, WORD *hue, WORD *lum, WORD *sat);     // 0..240 each
COLORREF WINAPI ColorHLSToRGB(WORD hue, WORD lum, WORD sat);
COLORREF WINAPI ColorAdjustLuma(COLORREF rgb, int n, BOOL scale);   // lighter (n > 0) or darker
DWORD WINAPI SHAnsiToUnicode(LPCSTR s, LPWSTR out, int chars);
DWORD WINAPI SHUnicodeToAnsi(LPCWSTR s, LPSTR out, int chars);
HRESULT WINAPI SHAutoComplete(HWND edit, DWORD flags);              // the file system and URLs in an edit box
#define SHACF_DEFAULT 0x00000000
#define SHACF_FILESYSTEM 0x00000001
#define SHACF_URLHISTORY 0x00000002
#define SHACF_URLMRU 0x00000004
#define SHACF_URLALL (SHACF_URLHISTORY | SHACF_URLMRU)
#define SHACF_USETAB 0x00000008
#define SHACF_FILESYS_ONLY 0x00000010
#define SHACF_FILESYS_DIRS 0x00000020

#define PathFileExists __AW(PathFileExists)
#define PathIsDirectory __AW(PathIsDirectory)
#define PathIsDirectoryEmpty __AW(PathIsDirectoryEmpty)
#define PathIsRelative __AW(PathIsRelative)
#define PathIsRoot __AW(PathIsRoot)
#define PathIsUNC __AW(PathIsUNC)
#define PathIsNetworkPath __AW(PathIsNetworkPath)
#define PathIsURL __AW(PathIsURL)
#define PathIsSameRoot __AW(PathIsSameRoot)
#define PathIsPrefix __AW(PathIsPrefix)
#define PathIsFileSpec __AW(PathIsFileSpec)
#define PathMatchSpec __AW(PathMatchSpec)
#define PathCombine __AW(PathCombine)
#define PathAppend __AW(PathAppend)
#define PathAddBackslash __AW(PathAddBackslash)
#define PathRemoveBackslash __AW(PathRemoveBackslash)
#define PathRemoveFileSpec __AW(PathRemoveFileSpec)
#define PathStripPath __AW(PathStripPath)
#define PathStripToRoot __AW(PathStripToRoot)
#define PathFindFileName __AW(PathFindFileName)
#define PathFindExtension __AW(PathFindExtension)
#define PathFindNextComponent __AW(PathFindNextComponent)
#define PathFindOnPath __AW(PathFindOnPath)
#define PathGetArgs __AW(PathGetArgs)
#define PathRemoveArgs __AW(PathRemoveArgs)
#define PathRenameExtension __AW(PathRenameExtension)
#define PathRemoveExtension __AW(PathRemoveExtension)
#define PathAddExtension __AW(PathAddExtension)
#define PathCanonicalize __AW(PathCanonicalize)
#define PathRelativePathTo __AW(PathRelativePathTo)
#define PathCommonPrefix __AW(PathCommonPrefix)
#define PathSkipRoot __AW(PathSkipRoot)
#define PathGetDriveNumber __AW(PathGetDriveNumber)
#define PathBuildRoot __AW(PathBuildRoot)
#define PathQuoteSpaces __AW(PathQuoteSpaces)
#define PathUnquoteSpaces __AW(PathUnquoteSpaces)
#define PathCompactPathEx __AW(PathCompactPathEx)
#define PathCompactPath __AW(PathCompactPath)
#define PathSearchAndQualify __AW(PathSearchAndQualify)
#define PathUnExpandEnvStrings __AW(PathUnExpandEnvStrings)
#define PathUndecorate __AW(PathUndecorate)
#define PathFindSuffixArray __AW(PathFindSuffixArray)
#define UrlEscape __AW(UrlEscape)
#define UrlUnescape __AW(UrlUnescape)
#define UrlCanonicalize __AW(UrlCanonicalize)
#define UrlCombine __AW(UrlCombine)
#define UrlGetPart __AW(UrlGetPart)
#define UrlIs __AW(UrlIs)
#define UrlCreateFromPath __AW(UrlCreateFromPath)
#define PathCreateFromUrl __AW(PathCreateFromUrl)
#define UrlGetLocation __AW(UrlGetLocation)
#define UrlCompare __AW(UrlCompare)
#define UrlHash __AW(UrlHash)
#define StrStr __AW(StrStr)
#define StrStrI __AW(StrStrI)
#define StrRStrI __AW(StrRStrI)
#define StrChr __AW(StrChr)
#define StrChrI __AW(StrChrI)
#define StrRChr __AW(StrRChr)
#define StrPBrk __AW(StrPBrk)
#define StrSpn __AW(StrSpn)
#define StrCSpn __AW(StrCSpn)
#define StrCSpnI __AW(StrCSpnI)
#define StrCmpN __AW(StrCmpN)
#define StrCmpNI __AW(StrCmpNI)
#define StrIsIntlEqual __AW(StrIsIntlEqual)
#define StrNCat __AW(StrNCat)
#define StrCatBuff __AW(StrCatBuff)
#define StrDup __AW(StrDup)
#define StrToInt __AW(StrToInt)
#define StrToIntEx __AW(StrToIntEx)
#define StrToInt64Ex __AW(StrToInt64Ex)
#define StrTrim __AW(StrTrim)
#define StrFormatKBSize __AW(StrFormatKBSize)
#define StrFromTimeInterval __AW(StrFromTimeInterval)
#define SHStrDup __AW(SHStrDup)
#define wnsprintf __AW(wnsprintf)
#define wvnsprintf __AW(wvnsprintf)
#define IsCharSpace __AW(IsCharSpace)
#define ChrCmpI __AW(ChrCmpI)
#define SHGetValue __AW(SHGetValue)
#define SHSetValue __AW(SHSetValue)
#define SHRegGetValue __AW(SHRegGetValue)
#define SHQueryValueEx __AW(SHQueryValueEx)
#define SHDeleteValue __AW(SHDeleteValue)
#define SHDeleteKey __AW(SHDeleteKey)
#define SHDeleteEmptyKey __AW(SHDeleteEmptyKey)
#define SHCopyKey __AW(SHCopyKey)
#define SHEnumKeyEx __AW(SHEnumKeyEx)
#define SHEnumValue __AW(SHEnumValue)
#define SHQueryInfoKey __AW(SHQueryInfoKey)
#define AssocQueryString __AW(AssocQueryString)
// the ones whose A and W differ in more than the letters, as in the SDK
#ifdef UNICODE
#define StrCmp StrCmpW
#define StrCmpI StrCmpIW
#define StrCpy StrCpyW
#define StrCpyN StrCpyNW
#define StrCat StrCatW
#define StrFormatByteSize StrFormatByteSizeW
#define StrCmpLogical StrCmpLogicalW
#else
#define StrCmp lstrcmpA
#define StrCmpI lstrcmpiA
#define StrCpy lstrcpyA
#define StrCpyN lstrcpynA
#define StrCat lstrcatA
#define StrFormatByteSize StrFormatByteSizeA
#endif
