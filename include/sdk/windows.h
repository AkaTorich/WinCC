// windows.h: the one of MinGW-w64 (all of Windows), then what WinCC adds to it.
#include "../../mingw/include/windows.h"

#ifndef __WCC_WINDOWS_ADDED
#define __WCC_WINDOWS_ADDED

// GDI reads the text of ...A functions in the system's code page, not in the program's UTF-8:
// these take it through the library (runtime\wingdi.c), which gives GDI the same text in UTF-16.
// #define WINCC_GDI_ANSI before windows.h keeps the system's own.
#ifndef WINCC_GDI_ANSI
BOOL wcc_TextOutA(HDC dc, int x, int y, LPCSTR text, int n);
BOOL wcc_ExtTextOutA(HDC dc, int x, int y, UINT opts, const RECT *r, LPCSTR text, UINT n, const INT *dx);
int wcc_DrawTextA(HDC dc, LPCSTR text, int n, LPRECT r, UINT format);
int wcc_DrawTextExA(HDC dc, LPSTR text, int n, LPRECT r, UINT format, LPDRAWTEXTPARAMS params);
BOOL wcc_GetTextExtentPoint32A(HDC dc, LPCSTR text, int n, LPSIZE size);
LONG wcc_TabbedTextOutA(HDC dc, int x, int y, LPCSTR text, int n, int ntabs, const INT *tabs, int origin);
HFONT wcc_CreateFontA(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD underline, DWORD strike,
                      DWORD charset, DWORD out_prec, DWORD clip_prec, DWORD quality, DWORD pitch, LPCSTR face);
HFONT wcc_CreateFontIndirectA(const LOGFONTA *lf);
int wcc_GetTextFaceA(HDC dc, int cap, LPSTR face);
BOOL wcc_GetTextExtentExPointA(HDC dc, LPCSTR text, int n, int max, LPINT fit, LPINT dx, LPSIZE size);
BOOL wcc_GetTextExtentPointA(HDC dc, LPCSTR text, int n, LPSIZE size);
#define TextOutA wcc_TextOutA
#define ExtTextOutA wcc_ExtTextOutA
#define DrawTextA wcc_DrawTextA
#define DrawTextExA wcc_DrawTextExA
#define GetTextExtentPoint32A wcc_GetTextExtentPoint32A
#define TabbedTextOutA wcc_TabbedTextOutA
#define CreateFontA wcc_CreateFontA
#define CreateFontIndirectA wcc_CreateFontIndirectA
#define GetTextFaceA wcc_GetTextFaceA
#define GetTextExtentExPointA wcc_GetTextExtentExPointA
#define GetTextExtentPointA wcc_GetTextExtentPointA
#endif

#endif
