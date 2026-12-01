// mm_malloc.h: with --sdk the GCC header MinGW asks for -- memory on a boundary
#pragma once
#include <malloc.h>
#ifndef _mm_malloc
#define _mm_malloc(size, align) _aligned_malloc((size), (align))
#define _mm_free(p) _aligned_free(p)
#endif
