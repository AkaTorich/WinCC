// The structures of tlhelp32.h, psapi.h, wtsapi32.h, wininet.h and wincrypt.h: built by MSVC
// with the real headers and by WinCC with its own, the two lists must be the same (abi.ps1).
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <wtsapi32.h>
#include <wininet.h>
#include <wincrypt.h>
#include <stdio.h>
#include <stddef.h>

#define S(t) printf("%-52s %4d\n", #t, (int)sizeof(t))
#define O(t, m) printf("%-52s %4d\n", #t "." #m, (int)offsetof(t, m))

int main(void)
{
    S(PROCESSENTRY32W); O(PROCESSENTRY32W, th32ProcessID); O(PROCESSENTRY32W, th32DefaultHeapID);
    O(PROCESSENTRY32W, cntThreads); O(PROCESSENTRY32W, th32ParentProcessID); O(PROCESSENTRY32W, szExeFile);
    S(PROCESSENTRY32); O(PROCESSENTRY32, szExeFile);
    S(THREADENTRY32); O(THREADENTRY32, th32OwnerProcessID); O(THREADENTRY32, tpDeltaPri);
    S(MODULEENTRY32W); O(MODULEENTRY32W, modBaseAddr); O(MODULEENTRY32W, hModule); O(MODULEENTRY32W, szModule);
    O(MODULEENTRY32W, szExePath);
    S(MODULEENTRY32); O(MODULEENTRY32, szExePath);
    S(HEAPLIST32); O(HEAPLIST32, th32HeapID); S(HEAPENTRY32); O(HEAPENTRY32, dwBlockSize); O(HEAPENTRY32, th32HeapID);

    S(MODULEINFO); O(MODULEINFO, EntryPoint);
    S(PROCESS_MEMORY_COUNTERS); O(PROCESS_MEMORY_COUNTERS, WorkingSetSize); O(PROCESS_MEMORY_COUNTERS, PeakPagefileUsage);
    S(PROCESS_MEMORY_COUNTERS_EX); O(PROCESS_MEMORY_COUNTERS_EX, PrivateUsage);
    S(PERFORMANCE_INFORMATION); O(PERFORMANCE_INFORMATION, PageSize); O(PERFORMANCE_INFORMATION, ThreadCount);
    S(PSAPI_WS_WATCH_INFORMATION); S(ENUM_PAGE_FILE_INFORMATION); O(ENUM_PAGE_FILE_INFORMATION, PeakUsage);

    S(WTS_SESSION_INFOW); O(WTS_SESSION_INFOW, pWinStationName); O(WTS_SESSION_INFOW, State);
    S(WTS_SESSION_INFOA); S(WTS_PROCESS_INFOW); O(WTS_PROCESS_INFOW, pUserSid); S(WTS_PROCESS_INFOA);
    S(WTS_CLIENT_ADDRESS); O(WTS_CLIENT_ADDRESS, Address); S(WTS_CLIENT_DISPLAY);

    S(URL_COMPONENTSA); O(URL_COMPONENTSA, nScheme); O(URL_COMPONENTSA, lpszHostName); O(URL_COMPONENTSA, nPort);
    O(URL_COMPONENTSA, lpszUserName); O(URL_COMPONENTSA, lpszUrlPath); O(URL_COMPONENTSA, dwExtraInfoLength);
    S(URL_COMPONENTSW); O(URL_COMPONENTSW, dwExtraInfoLength);
    S(INTERNET_BUFFERSA); O(INTERNET_BUFFERSA, lpvBuffer); O(INTERNET_BUFFERSA, dwOffsetHigh); S(INTERNET_BUFFERSW);
    S(INTERNET_PROXY_INFO); O(INTERNET_PROXY_INFO, lpszProxyBypass);
    S(INTERNET_ASYNC_RESULT); O(INTERNET_ASYNC_RESULT, dwError); S(INTERNET_SCHEME);

    S(ALG_ID); S(HCRYPTPROV); S(HCERTSTORE);
    S(BLOBHEADER); O(BLOBHEADER, aiKeyAlg); S(RSAPUBKEY); S(HMAC_INFO); O(HMAC_INFO, cbOuterString);
    S(PROV_ENUMALGS); O(PROV_ENUMALGS, szName);
    S(DATA_BLOB); O(DATA_BLOB, pbData); S(CRYPT_BIT_BLOB); O(CRYPT_BIT_BLOB, cUnusedBits);
    S(CRYPT_ALGORITHM_IDENTIFIER); O(CRYPT_ALGORITHM_IDENTIFIER, Parameters);
    S(CERT_PUBLIC_KEY_INFO); O(CERT_PUBLIC_KEY_INFO, PublicKey);
    S(CERT_EXTENSION); O(CERT_EXTENSION, fCritical); O(CERT_EXTENSION, Value);
    S(CERT_INFO); O(CERT_INFO, SerialNumber); O(CERT_INFO, Issuer); O(CERT_INFO, NotBefore); O(CERT_INFO, NotAfter);
    O(CERT_INFO, Subject); O(CERT_INFO, SubjectPublicKeyInfo); O(CERT_INFO, cExtension); O(CERT_INFO, rgExtension);
    S(CERT_CONTEXT); O(CERT_CONTEXT, pCertInfo); O(CERT_CONTEXT, hCertStore);
    S(CRYPTPROTECT_PROMPTSTRUCT); O(CRYPTPROTECT_PROMPTSTRUCT, szPrompt);
    S(CRYPT_DECODE_PARA); O(CRYPT_DECODE_PARA, pfnFree);
    return 0;
}
