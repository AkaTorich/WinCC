// urlmon.h of WinCC: downloading by a URL in one call (urlmon.dll) -- into a file or into the
// Internet Explorer cache, the type of data by its first bytes, the browser's User-Agent.
//   HRESULT hr = URLDownloadToFileW(0, L"https://example.com/a.zip", L"C:\\temp\\a.zip", 0, 0);
//   if (hr == S_OK) ... downloaded
// The progress callback (IBindStatusCallback) is a COM object: 0 -- no progress, the call waits.
#pragma once
#include <windows.h>
#pragma comment(lib, "urlmon")

typedef struct IBindStatusCallback IBindStatusCallback, *LPBINDSTATUSCALLBACK;
typedef struct IUnknown IUnknown, *LPUNKNOWN;
typedef struct IStream IStream, *LPSTREAM;

#define INET_E_INVALID_URL ((HRESULT)0x800C0002L)
#define INET_E_NO_SESSION ((HRESULT)0x800C0003L)
#define INET_E_CANNOT_CONNECT ((HRESULT)0x800C0004L)
#define INET_E_RESOURCE_NOT_FOUND ((HRESULT)0x800C0005L)
#define INET_E_OBJECT_NOT_FOUND ((HRESULT)0x800C0006L)
#define INET_E_DATA_NOT_AVAILABLE ((HRESULT)0x800C0007L)
#define INET_E_DOWNLOAD_FAILURE ((HRESULT)0x800C0008L)
#define INET_E_AUTHENTICATION_REQUIRED ((HRESULT)0x800C0009L)
#define INET_E_NO_VALID_MEDIA ((HRESULT)0x800C000AL)
#define INET_E_CONNECTION_TIMEOUT ((HRESULT)0x800C000BL)
#define INET_E_INVALID_REQUEST ((HRESULT)0x800C000CL)
#define INET_E_UNKNOWN_PROTOCOL ((HRESULT)0x800C000DL)
#define INET_E_SECURITY_PROBLEM ((HRESULT)0x800C000EL)
#define INET_E_CANNOT_LOAD_DATA ((HRESULT)0x800C000FL)
#define INET_E_REDIRECT_FAILED ((HRESULT)0x800C0014L)
#define INET_E_REDIRECT_TO_DIR ((HRESULT)0x800C0015L)

// FindMimeFromData
#define FMFD_DEFAULT 0x00000000
#define FMFD_URLASFILENAME 0x00000001
#define FMFD_ENABLEMIMESNIFFING 0x00000002
#define FMFD_IGNOREMIMETEXTPLAIN 0x00000004
#define FMFD_RETURNUPDATEDIMGMIMES 0x00000020

// UrlMkSetSessionOption / UrlMkGetSessionOption
#define URLMON_OPTION_USERAGENT 0x10000001
#define URLMON_OPTION_USERAGENT_REFRESH 0x10000002
#define URLMON_OPTION_URL_ENCODING 0x10000004

HRESULT WINAPI URLDownloadToFileA(LPUNKNOWN caller, LPCSTR url, LPCSTR file, DWORD reserved, LPBINDSTATUSCALLBACK cb);
HRESULT WINAPI URLDownloadToFileW(LPUNKNOWN caller, LPCWSTR url, LPCWSTR file, DWORD reserved, LPBINDSTATUSCALLBACK cb);
HRESULT WINAPI URLDownloadToCacheFileA(LPUNKNOWN caller, LPCSTR url, LPSTR file, DWORD chars, DWORD reserved, LPBINDSTATUSCALLBACK cb);
HRESULT WINAPI URLDownloadToCacheFileW(LPUNKNOWN caller, LPCWSTR url, LPWSTR file, DWORD chars, DWORD reserved, LPBINDSTATUSCALLBACK cb);
HRESULT WINAPI URLOpenBlockingStreamA(LPUNKNOWN caller, LPCSTR url, LPSTREAM *stream, DWORD reserved, LPBINDSTATUSCALLBACK cb);
HRESULT WINAPI URLOpenBlockingStreamW(LPUNKNOWN caller, LPCWSTR url, LPSTREAM *stream, DWORD reserved, LPBINDSTATUSCALLBACK cb);
// the MIME type ("image/png", "text/html"...) by the URL's name and the first bytes; *mime is freed by CoTaskMemFree
HRESULT WINAPI FindMimeFromData(LPVOID bc, LPCWSTR url, LPVOID buffer, DWORD size, LPCWSTR proposed, DWORD flags,
                                LPWSTR *mime, DWORD reserved);
HRESULT WINAPI ObtainUserAgentString(DWORD option, LPSTR out, DWORD *size);
HRESULT WINAPI UrlMkSetSessionOption(DWORD option, LPVOID buffer, DWORD size, DWORD reserved);
HRESULT WINAPI UrlMkGetSessionOption(DWORD option, LPVOID buffer, DWORD size, DWORD *returned, DWORD reserved);
HRESULT WINAPI IsValidURL(LPVOID bc, LPCWSTR url, DWORD reserved);

#define URLDownloadToFile __AW(URLDownloadToFile)
#define URLDownloadToCacheFile __AW(URLDownloadToCacheFile)
#define URLOpenBlockingStream __AW(URLOpenBlockingStream)
