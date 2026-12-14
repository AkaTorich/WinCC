// pq_wrap.c — короткие имена пост-квантовых функций: обёртки над PQClean.
// Программы видят mlkem_keypair/mlkem_encaps/mlkem_decaps, mldsa_*, slhdsa_*,
// а внутри вызывается эталонная реализация NIST FIPS 203/204/205 из lib\hcrypt\pq\.
#include <stdint.h>
#include <string.h>

// --- ML-KEM-1024 ---
int PQCLEAN_MLKEM1024_CLEAN_crypto_kem_keypair(uint8_t *pk, uint8_t *sk);
int PQCLEAN_MLKEM1024_CLEAN_crypto_kem_enc    (uint8_t *ct, uint8_t *ss, const uint8_t *pk);
int PQCLEAN_MLKEM1024_CLEAN_crypto_kem_dec    (uint8_t *ss, const uint8_t *ct, const uint8_t *sk);

void mlkem_keypair(unsigned char pub[1568], unsigned char priv[3168])
{
    PQCLEAN_MLKEM1024_CLEAN_crypto_kem_keypair(pub, priv);
}
void mlkem_encaps(const unsigned char pub[1568], unsigned char ct[1568], unsigned char ss[32])
{
    PQCLEAN_MLKEM1024_CLEAN_crypto_kem_enc(ct, ss, pub);
}
void mlkem_decaps(const unsigned char priv[3168], const unsigned char ct[1568], unsigned char ss[32])
{
    PQCLEAN_MLKEM1024_CLEAN_crypto_kem_dec(ss, ct, priv);
}

// --- ML-DSA-87 ---
int PQCLEAN_MLDSA87_CLEAN_crypto_sign_keypair  (uint8_t *pk, uint8_t *sk);
int PQCLEAN_MLDSA87_CLEAN_crypto_sign_signature(uint8_t *sig, size_t *siglen,
                                                const uint8_t *m, size_t mlen, const uint8_t *sk);
int PQCLEAN_MLDSA87_CLEAN_crypto_sign_verify   (const uint8_t *sig, size_t siglen,
                                                const uint8_t *m, size_t mlen, const uint8_t *pk);

void mldsa_keypair(unsigned char pub[2592], unsigned char priv[4896])
{
    PQCLEAN_MLDSA87_CLEAN_crypto_sign_keypair(pub, priv);
}
long long mldsa_sign(const unsigned char priv[4896], const void *msg, long long msglen,
                     unsigned char sig[4627])
{
    size_t slen = 0;
    if (PQCLEAN_MLDSA87_CLEAN_crypto_sign_signature(sig, &slen,
                                                   (const uint8_t *)msg, (size_t)msglen, priv) != 0)
        return -1;
    return (long long)slen;
}
int mldsa_verify(const unsigned char pub[2592], const void *msg, long long msglen,
                 const unsigned char *sig, long long siglen)
{
    return PQCLEAN_MLDSA87_CLEAN_crypto_sign_verify(sig, (size_t)siglen,
                                                   (const uint8_t *)msg, (size_t)msglen, pub) == 0;
}

// --- SLH-DSA (SPHINCS+-SHA2-256s-simple) ---
int PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_keypair(uint8_t *pk, uint8_t *sk);
int PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_signature(uint8_t *sig, size_t *siglen,
                                                              const uint8_t *m, size_t mlen,
                                                              const uint8_t *sk);
int PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_verify(const uint8_t *sig, size_t siglen,
                                                           const uint8_t *m, size_t mlen,
                                                           const uint8_t *pk);

void slhdsa_keypair(unsigned char pub[64], unsigned char priv[128])
{
    PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_keypair(pub, priv);
}
void slhdsa_sign(const unsigned char priv[128], const void *msg, long long msglen,
                 unsigned char sig[29792])
{
    size_t slen = 0;
    PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_signature(sig, &slen,
                                                              (const uint8_t *)msg, (size_t)msglen, priv);
}
int slhdsa_verify(const unsigned char pub[64], const void *msg, long long msglen,
                  const unsigned char sig[29792])
{
    return PQCLEAN_SPHINCSSHA2256SSIMPLE_CLEAN_crypto_sign_verify(sig, 29792,
                                                                  (const uint8_t *)msg, (size_t)msglen, pub) == 0;
}
