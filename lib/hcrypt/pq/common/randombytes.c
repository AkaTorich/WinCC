// randombytes.c — переадресация PQClean randombytes в hcrypt random_bytes.
#include "randombytes.h"
void random_bytes(void *buf, int n);  // из hcrypt
int randombytes(uint8_t *out, size_t outlen)
{
    while (outlen > 0) {
        int chunk = outlen > 0x7FFFFFFF ? 0x7FFFFFFF : (int)outlen;
        random_bytes(out, chunk);
        out    += chunk;
        outlen -= (size_t)chunk;
    }
    return 0;
}
