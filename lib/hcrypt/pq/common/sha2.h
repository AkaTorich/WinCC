#ifndef SHA2_H
#define SHA2_H

#include <stddef.h>
#include <stdint.h>

/* The incremental API allows hashing of individual input blocks; these blocks
    must be exactly 64 bytes each.
    Use the 'finalize' functions for any remaining bytes (possibly over 64). */

#define PQC_SHA256CTX_BYTES 40
/* Structure for the incremental API */
typedef struct {
    uint8_t *ctx;
} pqc_sha224ctx;

/* Structure for the incremental API */
typedef struct {
    uint8_t *ctx;
} pqc_sha256ctx;

#define PQC_SHA512CTX_BYTES 72
/* Structure for the incremental API */
typedef struct {
    uint8_t *ctx;
} pqc_sha384ctx;

/* Structure for the incremental API */
typedef struct {
    uint8_t *ctx;
} pqc_sha512ctx;

/* ====== SHA224 API ==== */

/**
 * Initialize the incremental hashing API.
 *
 * Can't be called multiple times.
 */
void pqc_sha224_inc_init(pqc_sha224ctx *state);

/**
 * Copy the hashing state
 */
void pqc_sha224_inc_ctx_clone(pqc_sha224ctx *stateout, const pqc_sha224ctx *statein);

/**
 * Absorb blocks
 */
void pqc_sha224_inc_blocks(pqc_sha224ctx *state, const uint8_t *in, size_t inblocks);

/**
 * Finalize and obtain the digest
 *
 * If applicable, this function will free the memory associated with the pqc_sha224ctx.
 *
 * If not calling this function, call `pqc_sha224_inc_ctx_release`
 */
void pqc_sha224_inc_finalize(uint8_t *out, pqc_sha224ctx *state, const uint8_t *in, size_t inlen);

/**
 * Destroy the state. Make sure to use this, as this API may not always be stack-based.
 */
void pqc_sha224_inc_ctx_release(pqc_sha224ctx *state);

/**
 * All-in-one sha224 function
 */
void pqc_sha224(uint8_t *out, const uint8_t *in, size_t inlen);

/* ====== SHA256 API ==== */

/**
 * Initialize the incremental hashing API
 */
void pqc_sha256_inc_init(pqc_sha256ctx *state);

/**
 * Copy the hashing state
 */
void pqc_sha256_inc_ctx_clone(pqc_sha256ctx *stateout, const pqc_sha256ctx *statein);

/**
 * Absorb blocks
 */
void pqc_sha256_inc_blocks(pqc_sha256ctx *state, const uint8_t *in, size_t inblocks);

/**
 * Finalize and obtain the digest
 *
 * If applicable, this function will free the memory associated with the pqc_sha256ctx.
 */
void pqc_sha256_inc_finalize(uint8_t *out, pqc_sha256ctx *state, const uint8_t *in, size_t inlen);

/**
 * Destroy the state. Make sure to use this, as this API may not always be stack-based.
 */
void pqc_sha256_inc_ctx_release(pqc_sha256ctx *state);

/**
 * All-in-one sha256 function
 */
void pqc_sha256(uint8_t *out, const uint8_t *in, size_t inlen);

/* ====== SHA384 API ==== */

/**
 * Initialize the incremental hashing API
 */
void pqc_sha384_inc_init(pqc_sha384ctx *state);

/**
 * Copy the hashing state
 */
void pqc_sha384_inc_ctx_clone(pqc_sha384ctx *stateout, const pqc_sha384ctx *statein);

/**
 * Absorb blocks
 */
void pqc_sha384_inc_blocks(pqc_sha384ctx *state, const uint8_t *in, size_t inblocks);

/**
 * Finalize and obtain the digest.
 *
 * If applicable, this function will free the memory associated with the pqc_sha384ctx.
 */
void pqc_sha384_inc_finalize(uint8_t *out, pqc_sha384ctx *state, const uint8_t *in, size_t inlen);

/**
 * Destroy the state. Make sure to use this if not calling finalize, as this API may not always be stack-based.
 */
void pqc_sha384_inc_ctx_release(pqc_sha384ctx *state);

/**
 * All-in-one sha384 function
 */
void pqc_sha384(uint8_t *out, const uint8_t *in, size_t inlen);

/* ====== SHA512 API ==== */

/**
 * Initialize the incremental hashing API
 */
void pqc_sha512_inc_init(pqc_sha512ctx *state);

/**
 * Copy the hashing state
 */
void pqc_sha512_inc_ctx_clone(pqc_sha512ctx *stateout, const pqc_sha512ctx *statein);

/**
 * Absorb blocks
 */
void pqc_sha512_inc_blocks(pqc_sha512ctx *state, const uint8_t *in, size_t inblocks);

/**
 * Finalize and obtain the digest
 *
 * If applicable, this function will free the memory associated with the pqc_sha512ctx.
 */
void pqc_sha512_inc_finalize(uint8_t *out, pqc_sha512ctx *state, const uint8_t *in, size_t inlen);

/**
 * Destroy the state. Make sure to use this if not calling finalize, as this API may not always be stack-based.
 */
void pqc_sha512_inc_ctx_release(pqc_sha512ctx *state);

/**
 * All-in-one sha512 function
 */
void pqc_sha512(uint8_t *out, const uint8_t *in, size_t inlen);

#endif
