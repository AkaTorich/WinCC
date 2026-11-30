// tlhelp32.h of WinCC: a snapshot of the processes, threads, modules and heaps (kernel32).
//   HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
//   PROCESSENTRY32W pe = { sizeof(pe) };
//   for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) ...
//   CloseHandle(snap);
// dwSize must be set to sizeof before the first call. The A structures and functions carry
// names in the code page of the program (UTF-8 with WinCC's manifest), the W ones in UTF-16.
#pragma once
#include <windows.h>

#define MAX_MODULE_NAME32 255

#define TH32CS_SNAPHEAPLIST 0x00000001
#define TH32CS_SNAPPROCESS 0x00000002
#define TH32CS_SNAPTHREAD 0x00000004
#define TH32CS_SNAPMODULE 0x00000008
#define TH32CS_SNAPMODULE32 0x00000010
#define TH32CS_SNAPALL (TH32CS_SNAPHEAPLIST | TH32CS_SNAPPROCESS | TH32CS_SNAPTHREAD | TH32CS_SNAPMODULE)
#define TH32CS_INHERIT 0x80000000

#define HF32_DEFAULT 1
#define HF32_SHARED 2
#define LF32_FIXED 0x00000001
#define LF32_FREE 0x00000002
#define LF32_MOVEABLE 0x00000004

typedef struct tagPROCESSENTRY32W {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ProcessID;                // the number of the process
    ULONG_PTR th32DefaultHeapID;
    DWORD th32ModuleID;
    DWORD cntThreads;
    DWORD th32ParentProcessID;          // who started it
    LONG pcPriClassBase;
    DWORD dwFlags;
    WCHAR szExeFile[MAX_PATH];          // the name of the exe, without a folder
} PROCESSENTRY32W, *PPROCESSENTRY32W, *LPPROCESSENTRY32W;

typedef struct tagPROCESSENTRY32 {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ProcessID;
    ULONG_PTR th32DefaultHeapID;
    DWORD th32ModuleID;
    DWORD cntThreads;
    DWORD th32ParentProcessID;
    LONG pcPriClassBase;
    DWORD dwFlags;
    CHAR szExeFile[MAX_PATH];
} PROCESSENTRY32, *PPROCESSENTRY32, *LPPROCESSENTRY32;

typedef struct tagTHREADENTRY32 {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ThreadID;
    DWORD th32OwnerProcessID;           // the process the thread belongs to
    LONG tpBasePri;
    LONG tpDeltaPri;
    DWORD dwFlags;
} THREADENTRY32, *PTHREADENTRY32, *LPTHREADENTRY32;

typedef struct tagMODULEENTRY32W {
    DWORD dwSize;
    DWORD th32ModuleID;
    DWORD th32ProcessID;
    DWORD GlblcntUsage;
    DWORD ProccntUsage;
    BYTE *modBaseAddr;                  // where the module is in the process
    DWORD modBaseSize;
    HMODULE hModule;
    WCHAR szModule[MAX_MODULE_NAME32 + 1];
    WCHAR szExePath[MAX_PATH];
} MODULEENTRY32W, *PMODULEENTRY32W, *LPMODULEENTRY32W;

typedef struct tagMODULEENTRY32 {
    DWORD dwSize;
    DWORD th32ModuleID;
    DWORD th32ProcessID;
    DWORD GlblcntUsage;
    DWORD ProccntUsage;
    BYTE *modBaseAddr;
    DWORD modBaseSize;
    HMODULE hModule;
    char szModule[MAX_MODULE_NAME32 + 1];
    char szExePath[MAX_PATH];
} MODULEENTRY32, *PMODULEENTRY32, *LPMODULEENTRY32;

typedef struct tagHEAPLIST32 {
    SIZE_T dwSize;
    DWORD th32ProcessID;
    ULONG_PTR th32HeapID;
    DWORD dwFlags;
} HEAPLIST32, *PHEAPLIST32, *LPHEAPLIST32;

typedef struct tagHEAPENTRY32 {
    SIZE_T dwSize;
    HANDLE hHandle;
    ULONG_PTR dwAddress;
    SIZE_T dwBlockSize;
    DWORD dwFlags;
    DWORD dwLockCount;
    DWORD dwResvd;
    DWORD th32ProcessID;
    ULONG_PTR th32HeapID;
} HEAPENTRY32, *PHEAPENTRY32, *LPHEAPENTRY32;

HANDLE WINAPI CreateToolhelp32Snapshot(DWORD flags, DWORD process_id);   // 0 -- this process (modules, heaps)
BOOL WINAPI Process32First(HANDLE snap, LPPROCESSENTRY32 pe);
BOOL WINAPI Process32Next(HANDLE snap, LPPROCESSENTRY32 pe);
BOOL WINAPI Process32FirstW(HANDLE snap, LPPROCESSENTRY32W pe);
BOOL WINAPI Process32NextW(HANDLE snap, LPPROCESSENTRY32W pe);
BOOL WINAPI Thread32First(HANDLE snap, LPTHREADENTRY32 te);
BOOL WINAPI Thread32Next(HANDLE snap, LPTHREADENTRY32 te);
BOOL WINAPI Module32First(HANDLE snap, LPMODULEENTRY32 me);
BOOL WINAPI Module32Next(HANDLE snap, LPMODULEENTRY32 me);
BOOL WINAPI Module32FirstW(HANDLE snap, LPMODULEENTRY32W me);
BOOL WINAPI Module32NextW(HANDLE snap, LPMODULEENTRY32W me);
BOOL WINAPI Heap32ListFirst(HANDLE snap, LPHEAPLIST32 hl);
BOOL WINAPI Heap32ListNext(HANDLE snap, LPHEAPLIST32 hl);
BOOL WINAPI Heap32First(LPHEAPENTRY32 he, DWORD process_id, ULONG_PTR heap_id);
BOOL WINAPI Heap32Next(LPHEAPENTRY32 he);
BOOL WINAPI Toolhelp32ReadProcessMemory(DWORD process_id, LPCVOID base, LPVOID buffer, SIZE_T size, SIZE_T *read);

// with UNICODE the plain names are the W ones, as in the SDK
#ifdef UNICODE
#define Process32First Process32FirstW
#define Process32Next Process32NextW
#define PROCESSENTRY32 PROCESSENTRY32W
#define PPROCESSENTRY32 PPROCESSENTRY32W
#define LPPROCESSENTRY32 LPPROCESSENTRY32W
#define Module32First Module32FirstW
#define Module32Next Module32NextW
#define MODULEENTRY32 MODULEENTRY32W
#define PMODULEENTRY32 PMODULEENTRY32W
#define LPMODULEENTRY32 LPMODULEENTRY32W
#endif
