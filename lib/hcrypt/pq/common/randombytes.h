// randombytes.h — обёртка PQClean вокруг hcrypt random_bytes (rdseed/rdrand + часы + SHA-256).
#ifndef HCRYPT_PQ_RANDOMBYTES_H
#define HCRYPT_PQ_RANDOMBYTES_H
#include <stddef.h>
#include <stdint.h>
int randombytes(uint8_t *out, size_t outlen);
#endif
