// strsafe.h of WinCC: the safe string functions of Microsoft -- copy, append, print and measure
// into a buffer of a known size, never past it, always ending with a zero. Like Microsoft's,
// they live in this header (no DLL); the A ones take char (UTF-8 in WinCC), the W ones wchar_t.
//   Cch: the size in characters; Cb: in bytes.
//   S_OK -- done; STRSAFE_E_INSUFFICIENT_BUFFER -- did not fit: cut and ended with a zero;
//   STRSAFE_E_INVALID_PARAMETER -- size 0 or over STRSAFE_MAX_CCH, or the buffer has no zero.
#pragma once
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

#define STRSAFE_MAX_CCH 2147483647
#define STRSAFE_MAX_LENGTH (STRSAFE_MAX_CCH - 1)
#define STRSAFE_E_INSUFFICIENT_BUFFER ((HRESULT)0x8007007AL)
#define STRSAFE_E_INVALID_PARAMETER ((HRESULT)0x80070057L)
#define STRSAFE_E_END_OF_FILE ((HRESULT)0x80070026L)

// the flags of the ...Ex functions; the low byte is the byte to fill with
#define STRSAFE_IGNORE_NULLS 0x00000100         // a NULL source is an empty string
#define STRSAFE_FILL_BEHIND_NULL 0x00000200     // fill what is left after the zero
#define STRSAFE_FILL_ON_FAILURE 0x00000400      // on failure fill the whole buffer (and end it with a zero)
#define STRSAFE_NULL_ON_FAILURE 0x00000800      // on failure leave an empty string
#define STRSAFE_NO_TRUNCATION 0x00001000        // what does not fit is not written at all
#define STRSAFE_FILL_BYTE(b) ((unsigned long)((b) & 0xFF) | STRSAFE_FILL_BEHIND_NULL)
#define STRSAFE_FAILURE_BYTE(b) ((unsigned long)((b) & 0xFF) | STRSAFE_FILL_ON_FAILURE)

typedef char *STRSAFE_LPSTR;
typedef const char *STRSAFE_LPCSTR;
typedef wchar_t *STRSAFE_LPWSTR;
typedef const wchar_t *STRSAFE_LPCWSTR;

// ---- one body for both widths: CH the character, S the name suffix (A or W) ----
#define STRSAFE_BODY(CH, S, VPRINT)                                                                 \
static HRESULT StringCchLength##S(const CH *s, size_t cchMax, size_t *pcch)                         \
{                                                                                                  \
    size_t n = 0;                                                                                  \
    if (pcch) *pcch = 0;                                                                           \
    if (!s || cchMax > STRSAFE_MAX_CCH) return STRSAFE_E_INVALID_PARAMETER;                        \
    while (n < cchMax && s[n]) n++;                                                                \
    if (n == cchMax) return STRSAFE_E_INVALID_PARAMETER;                                           \
    if (pcch) *pcch = n;                                                                           \
    return S_OK;                                                                                   \
}                                                                                                  \
static HRESULT StringCbLength##S(const CH *s, size_t cbMax, size_t *pcb)                            \
{                                                                                                  \
    size_t n = 0;                                                                                  \
    HRESULT hr = StringCchLength##S(s, cbMax / sizeof(CH), &n);                                    \
    if (pcb) *pcb = SUCCEEDED(hr) ? n * sizeof(CH) : 0;                                            \
    return hr;                                                                                     \
}                                                                                                  \
/* the end of an ...Ex call: where the zero is, what is left, the fill bytes */                    \
static HRESULT StringEx_Finish##S(CH *d, size_t cch, size_t used, HRESULT hr, CH *before,          \
                                  size_t before_len, CH **end, size_t *left, unsigned long flags)  \
{                                                                                                  \
    if (FAILED(hr) && cch) {                                                                       \
        if (flags & STRSAFE_FILL_ON_FAILURE) {                                                     \
            memset(d, (int)(flags & 0xFF), cch * sizeof(CH)); d[cch - 1] = 0; used = cch - 1;      \
        }                                                                                          \
        if (flags & (STRSAFE_NULL_ON_FAILURE | STRSAFE_NO_TRUNCATION)) {                           \
            if ((flags & STRSAFE_NO_TRUNCATION) && before) { before[before_len] = 0; used = (size_t)(before - d) + before_len; } \
            else { d[0] = 0; used = 0; }                                                           \
        }                                                                                          \
    }                                                                                              \
    if (SUCCEEDED(hr) && (flags & STRSAFE_FILL_BEHIND_NULL) && used + 1 < cch)                     \
        memset(d + used + 1, (int)(flags & 0xFF), (cch - used - 1) * sizeof(CH));                 \
    if (end) *end = d + used;                                                                      \
    if (left) *left = cch - used;                                                                  \
    return hr;                                                                                     \
}                                                                                                  \
/* copy at most n characters of s into d[cch]: d always ends with a zero */                        \
static HRESULT StringCopy_##S(CH *d, size_t cch, const CH *s, size_t n, size_t *used)              \
{                                                                                                  \
    size_t i = 0;                                                                                  \
    while (i < n && s[i] && i + 1 < cch) { d[i] = s[i]; i++; }                                     \
    d[i] = 0;                                                                                      \
    *used = i;                                                                                     \
    return (i < n && s[i]) ? STRSAFE_E_INSUFFICIENT_BUFFER : S_OK;                                 \
}                                                                                                  \
static HRESULT StringCchCopyNEx##S(CH *d, size_t cch, const CH *s, size_t n, CH **end,             \
                                   size_t *left, unsigned long flags)                              \
{                                                                                                  \
    size_t used = 0;                                                                               \
    if (!d || cch == 0 || cch > STRSAFE_MAX_CCH) return STRSAFE_E_INVALID_PARAMETER;               \
    if (!s) { static const CH empty[1] = { 0 }; if (!(flags & STRSAFE_IGNORE_NULLS)) { d[0] = 0;   \
        return StringEx_Finish##S(d, cch, 0, STRSAFE_E_INVALID_PARAMETER, 0, 0, end, left, flags); } s = empty; } \
    HRESULT hr = StringCopy_##S(d, cch, s, n, &used);                                              \
    return StringEx_Finish##S(d, cch, used, hr, d, 0, end, left, flags);                           \
}                                                                                                  \
static HRESULT StringCchCopyEx##S(CH *d, size_t cch, const CH *s, CH **end, size_t *left,          \
                                  unsigned long flags)                                             \
{ return StringCchCopyNEx##S(d, cch, s, STRSAFE_MAX_CCH, end, left, flags); }                      \
static HRESULT StringCchCopy##S(CH *d, size_t cch, const CH *s)                                    \
{ return StringCchCopyNEx##S(d, cch, s, STRSAFE_MAX_CCH, 0, 0, 0); }                               \
static HRESULT StringCchCopyN##S(CH *d, size_t cch, const CH *s, size_t n)                         \
{ return StringCchCopyNEx##S(d, cch, s, n, 0, 0, 0); }                                             \
static HRESULT StringCbCopy##S(CH *d, size_t cb, const CH *s)                                      \
{ return StringCchCopyNEx##S(d, cb / sizeof(CH), s, STRSAFE_MAX_CCH, 0, 0, 0); }                   \
static HRESULT StringCbCopyN##S(CH *d, size_t cb, const CH *s, size_t cbSrc)                       \
{ return StringCchCopyNEx##S(d, cb / sizeof(CH), s, cbSrc / sizeof(CH), 0, 0, 0); }                \
static HRESULT StringCbCopyEx##S(CH *d, size_t cb, const CH *s, CH **end, size_t *left,            \
                                 unsigned long flags)                                              \
{                                                                                                  \
    size_t l = 0;                                                                                  \
    HRESULT hr = StringCchCopyNEx##S(d, cb / sizeof(CH), s, STRSAFE_MAX_CCH, end, &l, flags);      \
    if (left) *left = l * sizeof(CH) + cb % sizeof(CH);                                            \
    return hr;                                                                                     \
}                                                                                                  \
static HRESULT StringCchCatNEx##S(CH *d, size_t cch, const CH *s, size_t n, CH **end,              \
                                  size_t *left, unsigned long flags)                               \
{                                                                                                  \
    size_t len = 0, used = 0;                                                                      \
    if (!d || cch == 0 || cch > STRSAFE_MAX_CCH) return STRSAFE_E_INVALID_PARAMETER;               \
    while (len < cch && d[len]) len++;                                                             \
    if (len == cch) return STRSAFE_E_INVALID_PARAMETER;                                            \
    if (!s) { static const CH empty[1] = { 0 }; if (!(flags & STRSAFE_IGNORE_NULLS))               \
        return StringEx_Finish##S(d, cch, len, STRSAFE_E_INVALID_PARAMETER, d, len, end, left, flags); s = empty; } \
    HRESULT hr = StringCopy_##S(d + len, cch - len, s, n, &used);                                  \
    return StringEx_Finish##S(d, cch, len + used, hr, d, len, end, left, flags);                   \
}                                                                                                  \
static HRESULT StringCchCatEx##S(CH *d, size_t cch, const CH *s, CH **end, size_t *left,           \
                                 unsigned long flags)                                              \
{ return StringCchCatNEx##S(d, cch, s, STRSAFE_MAX_CCH, end, left, flags); }                       \
static HRESULT StringCchCat##S(CH *d, size_t cch, const CH *s)                                     \
{ return StringCchCatNEx##S(d, cch, s, STRSAFE_MAX_CCH, 0, 0, 0); }                                \
static HRESULT StringCchCatN##S(CH *d, size_t cch, const CH *s, size_t n)                          \
{ return StringCchCatNEx##S(d, cch, s, n, 0, 0, 0); }                                              \
static HRESULT StringCbCat##S(CH *d, size_t cb, const CH *s)                                       \
{ return StringCchCatNEx##S(d, cb / sizeof(CH), s, STRSAFE_MAX_CCH, 0, 0, 0); }                    \
static HRESULT StringCbCatN##S(CH *d, size_t cb, const CH *s, size_t cbSrc)                        \
{ return StringCchCatNEx##S(d, cb / sizeof(CH), s, cbSrc / sizeof(CH), 0, 0, 0); }                 \
static HRESULT StringCchVPrintfEx##S(CH *d, size_t cch, CH **end, size_t *left, unsigned long flags, \
                                     const CH *fmt, va_list ap)                                    \
{                                                                                                  \
    if (!d || cch == 0 || cch > STRSAFE_MAX_CCH) return STRSAFE_E_INVALID_PARAMETER;               \
    if (!fmt) { d[0] = 0; return StringEx_Finish##S(d, cch, 0, STRSAFE_E_INVALID_PARAMETER, 0, 0, end, left, flags); } \
    int r = VPRINT(d, cch, fmt, ap);                                                               \
    HRESULT hr = S_OK;                                                                             \
    size_t used;                                                                                   \
    if (r < 0 || (size_t)r >= cch) { d[cch - 1] = 0; hr = STRSAFE_E_INSUFFICIENT_BUFFER; used = 0; \
        while (used < cch - 1 && d[used]) used++; }                                                \
    else used = (size_t)r;                                                                         \
    return StringEx_Finish##S(d, cch, used, hr, d, 0, end, left, flags);                           \
}                                                                                                  \
static HRESULT StringCchVPrintf##S(CH *d, size_t cch, const CH *fmt, va_list ap)                   \
{ return StringCchVPrintfEx##S(d, cch, 0, 0, 0, fmt, ap); }                                        \
static HRESULT StringCbVPrintf##S(CH *d, size_t cb, const CH *fmt, va_list ap)                     \
{ return StringCchVPrintfEx##S(d, cb / sizeof(CH), 0, 0, 0, fmt, ap); }                            \
static HRESULT StringCchPrintf##S(CH *d, size_t cch, const CH *fmt, ...)                           \
{                                                                                                  \
    va_list ap; va_start(ap, fmt);                                                                 \
    HRESULT hr = StringCchVPrintfEx##S(d, cch, 0, 0, 0, fmt, ap);                                  \
    va_end(ap); return hr;                                                                         \
}                                                                                                  \
static HRESULT StringCbPrintf##S(CH *d, size_t cb, const CH *fmt, ...)                             \
{                                                                                                  \
    va_list ap; va_start(ap, fmt);                                                                 \
    HRESULT hr = StringCchVPrintfEx##S(d, cb / sizeof(CH), 0, 0, 0, fmt, ap);                      \
    va_end(ap); return hr;                                                                         \
}                                                                                                  \
static HRESULT StringCchPrintfEx##S(CH *d, size_t cch, CH **end, size_t *left, unsigned long flags, \
                                    const CH *fmt, ...)                                            \
{                                                                                                  \
    va_list ap; va_start(ap, fmt);                                                                 \
    HRESULT hr = StringCchVPrintfEx##S(d, cch, end, left, flags, fmt, ap);                         \
    va_end(ap); return hr;                                                                         \
}

// printing into a buffer of n characters: C99 vsnprintf ends with a zero and says the full length;
// for wchar_t the same through vswprintf, which gives -1 when it does not fit
static int StringSafe_PrintA(char *d, size_t n, const char *fmt, va_list ap) { return vsnprintf(d, n, fmt, ap); }
static int StringSafe_PrintW(wchar_t *d, size_t n, const wchar_t *fmt, va_list ap) { return vswprintf(d, n, fmt, ap); }

STRSAFE_BODY(char, A, StringSafe_PrintA)
STRSAFE_BODY(wchar_t, W, StringSafe_PrintW)

#define StringCchLength __AW(StringCchLength)
#define StringCbLength __AW(StringCbLength)
#define StringCchCopy __AW(StringCchCopy)
#define StringCchCopyN __AW(StringCchCopyN)
#define StringCchCopyEx __AW(StringCchCopyEx)
#define StringCchCopyNEx __AW(StringCchCopyNEx)
#define StringCbCopy __AW(StringCbCopy)
#define StringCbCopyN __AW(StringCbCopyN)
#define StringCbCopyEx __AW(StringCbCopyEx)
#define StringCchCat __AW(StringCchCat)
#define StringCchCatN __AW(StringCchCatN)
#define StringCchCatEx __AW(StringCchCatEx)
#define StringCchCatNEx __AW(StringCchCatNEx)
#define StringCbCat __AW(StringCbCat)
#define StringCbCatN __AW(StringCbCatN)
#define StringCchPrintf __AW(StringCchPrintf)
#define StringCchPrintfEx __AW(StringCchPrintfEx)
#define StringCbPrintf __AW(StringCbPrintf)
#define StringCchVPrintf __AW(StringCchVPrintf)
#define StringCchVPrintfEx __AW(StringCchVPrintfEx)
#define StringCbVPrintf __AW(StringCbVPrintf)
