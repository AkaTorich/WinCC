// intrin.c: the intrinsics as functions with Microsoft's prototypes (include\sdk\wcc_intrin.h declares
// them): the headers of Windows declare _rotl8, __readgsqword... and name them through macros.
// Each is made of its asm macro of include\intrin.h. Part of the library: what nobody calls stays out.
#define __WCC_INTRIN_BODIES
#include <intrin.h>

// ---- the processor ----
void (__cpuidex)(int a[4], int b, int c) { __cpuidex(a, b, c); }
void (__cpuid)(int a[4], int b) { __cpuidex(a, b, 0); }
unsigned long long (__rdtsc)(void) { return __rdtsc(); }
unsigned long long (__rdtscp)(unsigned int *a) { return __rdtscp(a); }
unsigned long long (_xgetbv)(unsigned int a) { return _xgetbv(a); }
void (__debugbreak)(void) { __debugbreak(); }
void (__nop)(void) { __nop(); }
void (_mm_pause)(void) { _mm_pause(); }
void (_mm_mfence)(void) { _mm_mfence(); }
void (_mm_lfence)(void) { _mm_lfence(); }
void (_mm_sfence)(void) { _mm_sfence(); }
void (__faststorefence)(void) { __faststorefence(); }
void (_ReadWriteBarrier)(void) { }
void (_ReadBarrier)(void) { }
void (_WriteBarrier)(void) { }
unsigned int (_mm_getcsr)(void) { return _mm_getcsr(); }
void (_mm_setcsr)(unsigned int a) { _mm_setcsr(a); }
unsigned long long (__readgsqword)(unsigned long a) { return __readgsqword(a); }
unsigned long (__readgsdword)(unsigned long a) { return __readgsdword(a); }
unsigned short (__readgsword)(unsigned long a) { return __readgsword(a); }
unsigned char (__readgsbyte)(unsigned long a) { return __readgsbyte(a); }

// ---- bits ----
unsigned char (_BitScanForward)(unsigned long *a, unsigned long b) { return _BitScanForward(a, b); }
unsigned char (_BitScanReverse)(unsigned long *a, unsigned long b) { return _BitScanReverse(a, b); }
unsigned char (_BitScanForward64)(unsigned long *a, unsigned long long b) { return _BitScanForward64(a, b); }
unsigned char (_BitScanReverse64)(unsigned long *a, unsigned long long b) { return _BitScanReverse64(a, b); }
unsigned short (__popcnt16)(unsigned short a) { return __popcnt16(a); }
unsigned int (__popcnt)(unsigned int a) { return __popcnt(a); }
unsigned long long (__popcnt64)(unsigned long long a) { return __popcnt64(a); }
unsigned short (__lzcnt16)(unsigned short a) { return __lzcnt16(a); }
unsigned int (__lzcnt)(unsigned int a) { return __lzcnt(a); }
unsigned long long (__lzcnt64)(unsigned long long a) { return __lzcnt64(a); }
unsigned int (_tzcnt_u32)(unsigned int a) { return _tzcnt_u32(a); }
unsigned long long (_tzcnt_u64)(unsigned long long a) { return _tzcnt_u64(a); }
#undef _lzcnt_u32
#undef _lzcnt_u64
unsigned int (_lzcnt_u32)(unsigned int a) { return __lzcnt(a); }
unsigned long long (_lzcnt_u64)(unsigned long long a) { return __lzcnt64(a); }
unsigned short (_byteswap_ushort)(unsigned short a) { return _byteswap_ushort(a); }
unsigned long (_byteswap_ulong)(unsigned long a) { return _byteswap_ulong(a); }
unsigned long long (_byteswap_uint64)(unsigned long long a) { return _byteswap_uint64(a); }
unsigned char (_rotl8)(unsigned char a, unsigned char b) { return _rotl8(a, b); }
unsigned char (_rotr8)(unsigned char a, unsigned char b) { return _rotr8(a, b); }
unsigned short (_rotl16)(unsigned short a, unsigned char b) { return _rotl16(a, b); }
unsigned short (_rotr16)(unsigned short a, unsigned char b) { return _rotr16(a, b); }
unsigned int (_rotl)(unsigned int a, int b) { return _rotl(a, b); }
unsigned int (_rotr)(unsigned int a, int b) { return _rotr(a, b); }
unsigned long (_lrotl)(unsigned long a, int b) { return _lrotl(a, b); }
unsigned long (_lrotr)(unsigned long a, int b) { return _lrotr(a, b); }
unsigned long long (_rotl64)(unsigned long long a, int b) { return _rotl64(a, b); }
unsigned long long (_rotr64)(unsigned long long a, int b) { return _rotr64(a, b); }
unsigned char (_bittest)(long const *a, long b) { return _bittest(a, b); }
unsigned char (_bittest64)(long long const *a, long long b) { return _bittest64(a, b); }
unsigned char (_bittestandset)(long *a, long b) { return _bittestandset(a, b); }
unsigned char (_bittestandreset)(long *a, long b) { return _bittestandreset(a, b); }
unsigned char (_bittestandcomplement)(long *a, long b) { return _bittestandcomplement(a, b); }
unsigned char (_bittestandset64)(long long *a, long long b) { return _bittestandset64(a, b); }
unsigned char (_bittestandreset64)(long long *a, long long b) { return _bittestandreset64(a, b); }
unsigned char (_bittestandcomplement64)(long long *a, long long b) { return _bittestandcomplement64(a, b); }
unsigned char (_interlockedbittestandset)(long volatile *a, long b) {
    long m = 1L << (b & 31); return (unsigned char)((__wcc_ilop(long, (long *)a + (b >> 5), m, |) & m) != 0); }
unsigned char (_interlockedbittestandreset)(long volatile *a, long b) {
    long m = 1L << (b & 31); return (unsigned char)((__wcc_ilop(long, (long *)a + (b >> 5), ~m, &) & m) != 0); }

// ---- 128-bit arithmetic ----
unsigned long long (_umul128)(unsigned long long a, unsigned long long b, unsigned long long *c) { return _umul128(a, b, c); }
long long (_mul128)(long long a, long long b, long long *c) { return _mul128(a, b, c); }
unsigned long long (__umulh)(unsigned long long a, unsigned long long b) { return __umulh(a, b); }
long long (__mulh)(long long a, long long b) { return __mulh(a, b); }
unsigned char (_addcarry_u64)(unsigned char a, unsigned long long b, unsigned long long c, unsigned long long *d) { return _addcarry_u64(a, b, c, d); }
unsigned char (_subborrow_u64)(unsigned char a, unsigned long long b, unsigned long long c, unsigned long long *d) { return _subborrow_u64(a, b, c, d); }
unsigned char (_addcarry_u32)(unsigned char a, unsigned int b, unsigned int c, unsigned int *d) { return _addcarry_u32(a, b, c, d); }
unsigned long long (__shiftleft128)(unsigned long long a, unsigned long long b, unsigned char c) { return __shiftleft128(a, b, c); }
unsigned long long (__shiftright128)(unsigned long long a, unsigned long long b, unsigned char c) { return __shiftright128(a, b, c); }

// ---- memory by rep movs/stos ----
void (__stosb)(unsigned char *a, unsigned char b, unsigned long long c) { __stosb(a, b, c); }
void (__stosd)(unsigned long *a, unsigned long b, unsigned long long c) { __stosd(a, b, c); }
void (__stosq)(unsigned long long *a, unsigned long long b, unsigned long long c) { __stosq(a, b, c); }
void (__movsb)(unsigned char *a, unsigned char const *b, unsigned long long c) { __movsb(a, b, c); }
void (__movsq)(unsigned long long *a, unsigned long long const *b, unsigned long long c) { __movsq(a, b, c); }

// ---- Interlocked ----
long (_InterlockedIncrement)(long volatile *a) { return __builtin_atomic_fetch_add((long *)a, 1) + 1; }
long (_InterlockedDecrement)(long volatile *a) { return __builtin_atomic_fetch_add((long *)a, -1) - 1; }
long (_InterlockedExchange)(long volatile *a, long b) { return __builtin_atomic_exchange((long *)a, b); }
long (_InterlockedExchangeAdd)(long volatile *a, long b) { return __builtin_atomic_fetch_add((long *)a, b); }
long (_InterlockedCompareExchange)(long volatile *a, long b, long c) { __builtin_atomic_cas((long *)a, &c, b); return c; }
long long (_InterlockedIncrement64)(long long volatile *a) { return __builtin_atomic_fetch_add((long long *)a, 1) + 1; }
long long (_InterlockedDecrement64)(long long volatile *a) { return __builtin_atomic_fetch_add((long long *)a, -1) - 1; }
long long (_InterlockedExchange64)(long long volatile *a, long long b) { return __builtin_atomic_exchange((long long *)a, b); }
long long (_InterlockedExchangeAdd64)(long long volatile *a, long long b) { return __builtin_atomic_fetch_add((long long *)a, b); }
long long (_InterlockedAdd64)(long long volatile *a, long long b) { return __builtin_atomic_fetch_add((long long *)a, b) + b; }
long long (_InterlockedCompareExchange64)(long long volatile *a, long long b, long long c) { __builtin_atomic_cas((long long *)a, &c, b); return c; }
long (_InterlockedAnd)(long volatile *a, long b) { return _InterlockedAnd(a, b); }
long (_InterlockedOr)(long volatile *a, long b) { return _InterlockedOr(a, b); }
long (_InterlockedXor)(long volatile *a, long b) { return _InterlockedXor(a, b); }
long long (_InterlockedAnd64)(long long volatile *a, long long b) { return _InterlockedAnd64(a, b); }
long long (_InterlockedOr64)(long long volatile *a, long long b) { return _InterlockedOr64(a, b); }
long long (_InterlockedXor64)(long long volatile *a, long long b) { return _InterlockedXor64(a, b); }
char (_InterlockedAnd8)(char volatile *a, char b) { return _InterlockedAnd8(a, b); }
char (_InterlockedOr8)(char volatile *a, char b) { return _InterlockedOr8(a, b); }
void *(_InterlockedExchangePointer)(void *volatile *a, void *b) { return _InterlockedExchangePointer(a, b); }
void *(_InterlockedCompareExchangePointer)(void *volatile *a, void *b, void *c) { return _InterlockedCompareExchangePointer(a, b, c); }
short (_InterlockedCompareExchange16)(short volatile *a, short b, short c) { return _InterlockedCompareExchange16(a, b, c); }
short (_InterlockedIncrement16)(short volatile *a) { return _InterlockedIncrement16(a); }
short (_InterlockedDecrement16)(short volatile *a) { return _InterlockedDecrement16(a); }

