// emmintrin.h: with --sdk the GCC header MinGW asks for -- the SSE2 types as Microsoft C lays them
#pragma once
#include <xmmintrin.h>
typedef union __declspec(align(16)) __m128i {
    char m128i_i8[16];
    short m128i_i16[8];
    int m128i_i32[4];
    long long m128i_i64[2];
    unsigned char m128i_u8[16];
    unsigned short m128i_u16[8];
    unsigned int m128i_u32[4];
    unsigned long long m128i_u64[2];
} __m128i;
typedef struct __declspec(align(16)) __m128d {
    double m128d_f64[2];
} __m128d;
