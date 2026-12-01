// xmmintrin.h: with --sdk the GCC header MinGW asks for -- the SSE types as Microsoft C lays them
// (16 bytes, aligned to 16); the operations on them are written in asm in WinCC
#pragma once
#include <intrin.h>
typedef union __declspec(align(16)) __m128 {
    float m128_f32[4];
    unsigned long long m128_u64[2];
    char m128_i8[16];
    short m128_i16[8];
    int m128_i32[4];
    long long m128_i64[2];
    unsigned char m128_u8[16];
    unsigned short m128_u16[8];
    unsigned int m128_u32[4];
} __m128;
