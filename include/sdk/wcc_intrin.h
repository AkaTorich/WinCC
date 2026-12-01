// wcc_intrin.h: the intrinsics are functions with Microsoft's prototypes -- winnt.h of MinGW declares
// them and names them through macros (#define MultiplyHigh __mulh), which the asm macros of
// intrin.h would break. The macros go; the functions are in WinCC's library (runtime\intrin.c).
#pragma once

// the asm macros of intrin.h go first: the names below are functions
#undef __cpuidex
#undef __cpuid
#undef __rdtsc
#undef __rdtscp
#undef _xgetbv
#undef __debugbreak
#undef __nop
#undef _mm_pause
#undef _mm_mfence
#undef _mm_lfence
#undef _mm_sfence
#undef __faststorefence
#undef _ReadWriteBarrier
#undef _ReadBarrier
#undef _WriteBarrier
#undef _mm_getcsr
#undef _mm_setcsr
#undef __readgsqword
#undef __readgsdword
#undef __readgsword
#undef __readgsbyte
#undef _BitScanForward
#undef _BitScanReverse
#undef _BitScanForward64
#undef _BitScanReverse64
#undef __popcnt16
#undef __popcnt
#undef __popcnt64
#undef __lzcnt16
#undef __lzcnt
#undef __lzcnt64
#undef _tzcnt_u32
#undef _tzcnt_u64
#undef _lzcnt_u32
#undef _lzcnt_u64
#undef _byteswap_ushort
#undef _byteswap_ulong
#undef _byteswap_uint64
#undef _rotl8
#undef _rotr8
#undef _rotl16
#undef _rotr16
#undef _rotl
#undef _rotr
#undef _lrotl
#undef _lrotr
#undef _rotl64
#undef _rotr64
#undef _bittest
#undef _bittest64
#undef _bittestandset
#undef _bittestandreset
#undef _bittestandcomplement
#undef _bittestandset64
#undef _bittestandreset64
#undef _bittestandcomplement64
#undef _umul128
#undef _mul128
#undef __umulh
#undef __mulh
#undef _addcarry_u64
#undef _subborrow_u64
#undef _addcarry_u32
#undef __shiftleft128
#undef __shiftright128
#undef __stosb
#undef __stosd
#undef __stosq
#undef __movsb
#undef __movsq
#undef _InterlockedAnd
#undef _InterlockedOr
#undef _InterlockedXor
#undef _InterlockedAnd64
#undef _InterlockedOr64
#undef _InterlockedXor64
#undef _InterlockedAnd8
#undef _InterlockedOr8
#undef _InterlockedExchangePointer
#undef _InterlockedCompareExchangePointer
#undef _InterlockedCompareExchange16
#undef _InterlockedIncrement16
#undef _InterlockedDecrement16

#define __WCC_I extern

// ---- the processor ----
__WCC_I void (__cpuidex)(int a[4], int b, int c);
__WCC_I void (__cpuid)(int a[4], int b);
__WCC_I unsigned long long (__rdtsc)(void);
__WCC_I unsigned long long (__rdtscp)(unsigned int *a);
__WCC_I unsigned long long (_xgetbv)(unsigned int a);
__WCC_I void (__debugbreak)(void);
__WCC_I void (__nop)(void);
__WCC_I void (_mm_pause)(void);
__WCC_I void (_mm_mfence)(void);
__WCC_I void (_mm_lfence)(void);
__WCC_I void (_mm_sfence)(void);
__WCC_I void (__faststorefence)(void);
__WCC_I void (_ReadWriteBarrier)(void);
__WCC_I void (_ReadBarrier)(void);
__WCC_I void (_WriteBarrier)(void);
__WCC_I unsigned int (_mm_getcsr)(void);
__WCC_I void (_mm_setcsr)(unsigned int a);
__WCC_I unsigned long long (__readgsqword)(unsigned long a);
__WCC_I unsigned long (__readgsdword)(unsigned long a);
__WCC_I unsigned short (__readgsword)(unsigned long a);
__WCC_I unsigned char (__readgsbyte)(unsigned long a);

// ---- bits ----
__WCC_I unsigned char (_BitScanForward)(unsigned long *a, unsigned long b);
__WCC_I unsigned char (_BitScanReverse)(unsigned long *a, unsigned long b);
__WCC_I unsigned char (_BitScanForward64)(unsigned long *a, unsigned long long b);
__WCC_I unsigned char (_BitScanReverse64)(unsigned long *a, unsigned long long b);
__WCC_I unsigned short (__popcnt16)(unsigned short a);
__WCC_I unsigned int (__popcnt)(unsigned int a);
__WCC_I unsigned long long (__popcnt64)(unsigned long long a);
__WCC_I unsigned short (__lzcnt16)(unsigned short a);
__WCC_I unsigned int (__lzcnt)(unsigned int a);
__WCC_I unsigned long long (__lzcnt64)(unsigned long long a);
__WCC_I unsigned int (_tzcnt_u32)(unsigned int a);
__WCC_I unsigned long long (_tzcnt_u64)(unsigned long long a);
__WCC_I unsigned int (_lzcnt_u32)(unsigned int a);
__WCC_I unsigned long long (_lzcnt_u64)(unsigned long long a);
__WCC_I unsigned short (_byteswap_ushort)(unsigned short a);
__WCC_I unsigned long (_byteswap_ulong)(unsigned long a);
__WCC_I unsigned long long (_byteswap_uint64)(unsigned long long a);
__WCC_I unsigned char (_rotl8)(unsigned char a, unsigned char b);
__WCC_I unsigned char (_rotr8)(unsigned char a, unsigned char b);
__WCC_I unsigned short (_rotl16)(unsigned short a, unsigned char b);
__WCC_I unsigned short (_rotr16)(unsigned short a, unsigned char b);
__WCC_I unsigned int (_rotl)(unsigned int a, int b);
__WCC_I unsigned int (_rotr)(unsigned int a, int b);
__WCC_I unsigned long (_lrotl)(unsigned long a, int b);
__WCC_I unsigned long (_lrotr)(unsigned long a, int b);
__WCC_I unsigned long long (_rotl64)(unsigned long long a, int b);
__WCC_I unsigned long long (_rotr64)(unsigned long long a, int b);
__WCC_I unsigned char (_bittest)(long const *a, long b);
__WCC_I unsigned char (_bittest64)(long long const *a, long long b);
__WCC_I unsigned char (_bittestandset)(long *a, long b);
__WCC_I unsigned char (_bittestandreset)(long *a, long b);
__WCC_I unsigned char (_bittestandcomplement)(long *a, long b);
__WCC_I unsigned char (_bittestandset64)(long long *a, long long b);
__WCC_I unsigned char (_bittestandreset64)(long long *a, long long b);
__WCC_I unsigned char (_bittestandcomplement64)(long long *a, long long b);
__WCC_I unsigned char (_interlockedbittestandset)(long volatile *a, long b);
__WCC_I unsigned char (_interlockedbittestandreset)(long volatile *a, long b);

// ---- 128-bit arithmetic ----
__WCC_I unsigned long long (_umul128)(unsigned long long a, unsigned long long b, unsigned long long *c);
__WCC_I long long (_mul128)(long long a, long long b, long long *c);
__WCC_I unsigned long long (__umulh)(unsigned long long a, unsigned long long b);
__WCC_I long long (__mulh)(long long a, long long b);
__WCC_I unsigned char (_addcarry_u64)(unsigned char a, unsigned long long b, unsigned long long c, unsigned long long *d);
__WCC_I unsigned char (_subborrow_u64)(unsigned char a, unsigned long long b, unsigned long long c, unsigned long long *d);
__WCC_I unsigned char (_addcarry_u32)(unsigned char a, unsigned int b, unsigned int c, unsigned int *d);
__WCC_I unsigned long long (__shiftleft128)(unsigned long long a, unsigned long long b, unsigned char c);
__WCC_I unsigned long long (__shiftright128)(unsigned long long a, unsigned long long b, unsigned char c);

// ---- memory by rep movs/stos ----
__WCC_I void (__stosb)(unsigned char *a, unsigned char b, unsigned long long c);
__WCC_I void (__stosd)(unsigned long *a, unsigned long b, unsigned long long c);
__WCC_I void (__stosq)(unsigned long long *a, unsigned long long b, unsigned long long c);
__WCC_I void (__movsb)(unsigned char *a, unsigned char const *b, unsigned long long c);
__WCC_I void (__movsq)(unsigned long long *a, unsigned long long const *b, unsigned long long c);

// ---- Interlocked ----
__WCC_I long (_InterlockedIncrement)(long volatile *a);
__WCC_I long (_InterlockedDecrement)(long volatile *a);
__WCC_I long (_InterlockedExchange)(long volatile *a, long b);
__WCC_I long (_InterlockedExchangeAdd)(long volatile *a, long b);
__WCC_I long (_InterlockedCompareExchange)(long volatile *a, long b, long c);
__WCC_I long long (_InterlockedIncrement64)(long long volatile *a);
__WCC_I long long (_InterlockedDecrement64)(long long volatile *a);
__WCC_I long long (_InterlockedExchange64)(long long volatile *a, long long b);
__WCC_I long long (_InterlockedExchangeAdd64)(long long volatile *a, long long b);
__WCC_I long long (_InterlockedAdd64)(long long volatile *a, long long b);
__WCC_I long long (_InterlockedCompareExchange64)(long long volatile *a, long long b, long long c);
__WCC_I long (_InterlockedAnd)(long volatile *a, long b);
__WCC_I long (_InterlockedOr)(long volatile *a, long b);
__WCC_I long (_InterlockedXor)(long volatile *a, long b);
__WCC_I long long (_InterlockedAnd64)(long long volatile *a, long long b);
__WCC_I long long (_InterlockedOr64)(long long volatile *a, long long b);
__WCC_I long long (_InterlockedXor64)(long long volatile *a, long long b);
__WCC_I char (_InterlockedAnd8)(char volatile *a, char b);
__WCC_I char (_InterlockedOr8)(char volatile *a, char b);
__WCC_I void *(_InterlockedExchangePointer)(void *volatile *a, void *b);
__WCC_I void *(_InterlockedCompareExchangePointer)(void *volatile *a, void *b, void *c);
__WCC_I short (_InterlockedCompareExchange16)(short volatile *a, short b, short c);
__WCC_I short (_InterlockedIncrement16)(short volatile *a);
__WCC_I short (_InterlockedDecrement16)(short volatile *a);

#undef __WCC_I
