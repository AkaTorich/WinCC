// wtsapi32.h of WinCC: the sessions of users on this computer (and on a terminal server) --
// who is logged in, where, in what state; their processes; messages to a session; notices
// of logon, logoff, lock and unlock to a window. What WTS... returns is freed by WTSFreeMemory.
//   PWTS_SESSION_INFOW s; DWORD n;
//   if (WTSEnumerateSessionsW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &s, &n)) { ...; WTSFreeMemory(s); }
#pragma once
#include <windows.h>
#pragma comment(lib, "wtsapi32")

#define WTS_CURRENT_SERVER ((HANDLE)NULL)
#define WTS_CURRENT_SERVER_HANDLE ((HANDLE)NULL)
#define WTS_CURRENT_SERVER_NAME (NULL)
#define WTS_CURRENT_SESSION ((DWORD)-1)
#define WTS_ANY_SESSION ((DWORD)-2)

#define NOTIFY_FOR_ALL_SESSIONS 1
#define NOTIFY_FOR_THIS_SESSION 0

// WM_WTSSESSION_CHANGE (to a window after WTSRegisterSessionNotification): wParam says what happened
#ifndef WM_WTSSESSION_CHANGE
#define WM_WTSSESSION_CHANGE 0x02B1
#endif
#define WTS_CONSOLE_CONNECT 0x1
#define WTS_CONSOLE_DISCONNECT 0x2
#define WTS_REMOTE_CONNECT 0x3
#define WTS_REMOTE_DISCONNECT 0x4
#define WTS_SESSION_LOGON 0x5
#define WTS_SESSION_LOGOFF 0x6
#define WTS_SESSION_LOCK 0x7
#define WTS_SESSION_UNLOCK 0x8
#define WTS_SESSION_REMOTE_CONTROL 0x9
#define WTS_SESSION_CREATE 0xA
#define WTS_SESSION_TERMINATE 0xB

#define WTS_WSD_LOGOFF 0x00000001
#define WTS_WSD_SHUTDOWN 0x00000002
#define WTS_WSD_REBOOT 0x00000004
#define WTS_WSD_POWEROFF 0x00000008
#define WTS_WSD_FASTREBOOT 0x00000010

#define WTS_PROTOCOL_TYPE_CONSOLE 0
#define WTS_PROTOCOL_TYPE_ICA 1
#define WTS_PROTOCOL_TYPE_RDP 2

typedef enum _WTS_CONNECTSTATE_CLASS {
    WTSActive,              // someone works in it
    WTSConnected,
    WTSConnectQuery,
    WTSShadow,
    WTSDisconnected,        // logged in, but nobody at the screen
    WTSIdle,
    WTSListen,
    WTSReset,
    WTSDown,
    WTSInit
} WTS_CONNECTSTATE_CLASS;

typedef enum _WTS_INFO_CLASS {
    WTSInitialProgram,
    WTSApplicationName,
    WTSWorkingDirectory,
    WTSOEMId,
    WTSSessionId,
    WTSUserName,            // text
    WTSWinStationName,
    WTSDomainName,          // text
    WTSConnectState,        // INT: WTS_CONNECTSTATE_CLASS
    WTSClientBuildNumber,
    WTSClientName,          // text: the computer the user came from
    WTSClientDirectory,
    WTSClientProductId,
    WTSClientHardwareId,
    WTSClientAddress,       // WTS_CLIENT_ADDRESS
    WTSClientDisplay,
    WTSClientProtocolType,  // USHORT: WTS_PROTOCOL_TYPE_...
    WTSIdleTime,
    WTSLogonTime,
    WTSIncomingBytes,
    WTSOutgoingBytes,
    WTSIncomingFrames,
    WTSOutgoingFrames,
    WTSClientInfo,
    WTSSessionInfo,
    WTSSessionInfoEx,
    WTSConfigInfo,
    WTSValidationInfo,
    WTSSessionAddressV4,
    WTSIsRemoteSession      // BOOL
} WTS_INFO_CLASS;

typedef struct _WTS_SESSION_INFOW {
    DWORD SessionId;
    LPWSTR pWinStationName;     // "Console", "RDP-Tcp#0", "Services"
    WTS_CONNECTSTATE_CLASS State;
} WTS_SESSION_INFOW, *PWTS_SESSION_INFOW;

typedef struct _WTS_SESSION_INFOA {
    DWORD SessionId;
    LPSTR pWinStationName;
    WTS_CONNECTSTATE_CLASS State;
} WTS_SESSION_INFOA, *PWTS_SESSION_INFOA;

typedef struct _WTS_PROCESS_INFOW {
    DWORD SessionId;
    DWORD ProcessId;
    LPWSTR pProcessName;
    PSID pUserSid;
} WTS_PROCESS_INFOW, *PWTS_PROCESS_INFOW;

typedef struct _WTS_PROCESS_INFOA {
    DWORD SessionId;
    DWORD ProcessId;
    LPSTR pProcessName;
    PSID pUserSid;
} WTS_PROCESS_INFOA, *PWTS_PROCESS_INFOA;

typedef struct _WTS_CLIENT_ADDRESS {
    DWORD AddressFamily;        // AF_INET, AF_INET6...
    BYTE Address[20];
} WTS_CLIENT_ADDRESS, *PWTS_CLIENT_ADDRESS;

typedef struct _WTS_CLIENT_DISPLAY {
    DWORD HorizontalResolution;
    DWORD VerticalResolution;
    DWORD ColorDepth;
} WTS_CLIENT_DISPLAY, *PWTS_CLIENT_DISPLAY;

typedef enum _WTS_TYPE_CLASS { WTSTypeProcessInfoLevel0, WTSTypeProcessInfoLevel1, WTSTypeSessionInfoLevel1 } WTS_TYPE_CLASS;

HANDLE WINAPI WTSOpenServerW(LPWSTR server);
HANDLE WINAPI WTSOpenServerA(LPSTR server);
void WINAPI WTSCloseServer(HANDLE server);
BOOL WINAPI WTSEnumerateSessionsW(HANDLE server, DWORD reserved, DWORD version, PWTS_SESSION_INFOW *sessions, DWORD *count);
BOOL WINAPI WTSEnumerateSessionsA(HANDLE server, DWORD reserved, DWORD version, PWTS_SESSION_INFOA *sessions, DWORD *count);
BOOL WINAPI WTSEnumerateProcessesW(HANDLE server, DWORD reserved, DWORD version, PWTS_PROCESS_INFOW *processes, DWORD *count);
BOOL WINAPI WTSEnumerateProcessesA(HANDLE server, DWORD reserved, DWORD version, PWTS_PROCESS_INFOA *processes, DWORD *count);
BOOL WINAPI WTSQuerySessionInformationW(HANDLE server, DWORD session, WTS_INFO_CLASS what, LPWSTR *buffer, DWORD *bytes);
BOOL WINAPI WTSQuerySessionInformationA(HANDLE server, DWORD session, WTS_INFO_CLASS what, LPSTR *buffer, DWORD *bytes);
BOOL WINAPI WTSQueryUserToken(ULONG session, PHANDLE token);       // only for a service (LocalSystem)
void WINAPI WTSFreeMemory(PVOID memory);
BOOL WINAPI WTSFreeMemoryExW(WTS_TYPE_CLASS type, PVOID memory, ULONG count);
BOOL WINAPI WTSFreeMemoryExA(WTS_TYPE_CLASS type, PVOID memory, ULONG count);
BOOL WINAPI WTSSendMessageW(HANDLE server, DWORD session, LPWSTR title, DWORD title_bytes, LPWSTR text, DWORD text_bytes,
                            DWORD style, DWORD timeout, DWORD *response, BOOL wait);
BOOL WINAPI WTSSendMessageA(HANDLE server, DWORD session, LPSTR title, DWORD title_bytes, LPSTR text, DWORD text_bytes,
                            DWORD style, DWORD timeout, DWORD *response, BOOL wait);
BOOL WINAPI WTSDisconnectSession(HANDLE server, DWORD session, BOOL wait);
BOOL WINAPI WTSLogoffSession(HANDLE server, DWORD session, BOOL wait);
BOOL WINAPI WTSTerminateProcess(HANDLE server, DWORD process_id, DWORD exit_code);
BOOL WINAPI WTSShutdownSystem(HANDLE server, DWORD flags);
BOOL WINAPI WTSWaitSystemEvent(HANDLE server, DWORD mask, DWORD *flags);
BOOL WINAPI WTSRegisterSessionNotification(HWND window, DWORD flags);
BOOL WINAPI WTSUnRegisterSessionNotification(HWND window);
BOOL WINAPI WTSRegisterSessionNotificationEx(HANDLE server, HWND window, DWORD flags);
BOOL WINAPI WTSUnRegisterSessionNotificationEx(HANDLE server, HWND window);
DWORD WINAPI WTSGetActiveConsoleSessionId(void);                    // kernel32: the session at the screen
BOOL WINAPI ProcessIdToSessionId(DWORD process_id, DWORD *session);  // kernel32

#define WTSOpenServer __AW(WTSOpenServer)
#define WTSEnumerateSessions __AW(WTSEnumerateSessions)
#define WTSEnumerateProcesses __AW(WTSEnumerateProcesses)
#define WTSQuerySessionInformation __AW(WTSQuerySessionInformation)
#define WTSFreeMemoryEx __AW(WTSFreeMemoryEx)
#define WTSSendMessage __AW(WTSSendMessage)
#define WTS_SESSION_INFO __AW(WTS_SESSION_INFO)
#define PWTS_SESSION_INFO __AW(PWTS_SESSION_INFO)
#define WTS_PROCESS_INFO __AW(WTS_PROCESS_INFO)
#define PWTS_PROCESS_INFO __AW(PWTS_PROCESS_INFO)
