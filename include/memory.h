// memory.h of Microsoft C: the mem... functions of string.h and two of Microsoft's own.
#pragma once
#include <string.h>
#include <ctype.h>

#define _memccpy memccpy

// compares n bytes without regard to the case of Latin letters: <0, 0, >0 as memcmp
static int _memicmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = a, *q = b;
    for (size_t i = 0; i < n; i++) {
        int x = tolower(p[i]), y = tolower(q[i]);
        if (x != y) return x - y;
    }
    return 0;
}
#define memicmp _memicmp
