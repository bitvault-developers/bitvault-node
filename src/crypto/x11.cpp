// BVTALGO ASIC lane: blake, bmw, groestl, skein, jh, keccak, luffa, cubehash, shavite, simd, echo (512-bit each).
#include <crypto/x11.h>
#include <crypto/sph_blake.h>
#include <crypto/sph_bmw.h>
#include <crypto/sph_groestl.h>
#include <crypto/sph_skein.h>
#include <crypto/sph_jh.h>
#include <crypto/sph_keccak.h>
#include <crypto/sph_luffa.h>
#include <crypto/sph_cubehash.h>
#include <crypto/sph_shavite.h>
#include <crypto/sph_simd.h>
#include <crypto/sph_echo.h>
#include <cstring>

void HashX11Raw(const unsigned char* data, size_t len, unsigned char out[32])
{
    unsigned char a[64], b[64];
    sph_blake512_context c1;    sph_blake512_init(&c1);    sph_blake512(&c1, data, len);  sph_blake512_close(&c1, a);
    sph_bmw512_context c2;      sph_bmw512_init(&c2);      sph_bmw512(&c2, a, 64);        sph_bmw512_close(&c2, b);
    sph_groestl512_context c3;  sph_groestl512_init(&c3);  sph_groestl512(&c3, b, 64);    sph_groestl512_close(&c3, a);
    sph_skein512_context c4;    sph_skein512_init(&c4);    sph_skein512(&c4, a, 64);      sph_skein512_close(&c4, b);
    sph_jh512_context c5;       sph_jh512_init(&c5);       sph_jh512(&c5, b, 64);         sph_jh512_close(&c5, a);
    sph_keccak512_context c6;   sph_keccak512_init(&c6);   sph_keccak512(&c6, a, 64);     sph_keccak512_close(&c6, b);
    sph_luffa512_context c7;    sph_luffa512_init(&c7);    sph_luffa512(&c7, b, 64);      sph_luffa512_close(&c7, a);
    sph_cubehash512_context c8; sph_cubehash512_init(&c8); sph_cubehash512(&c8, a, 64);   sph_cubehash512_close(&c8, b);
    sph_shavite512_context c9;  sph_shavite512_init(&c9);  sph_shavite512(&c9, b, 64);    sph_shavite512_close(&c9, a);
    sph_simd512_context c10;    sph_simd512_init(&c10);    sph_simd512(&c10, a, 64);      sph_simd512_close(&c10, b);
    sph_echo512_context c11;    sph_echo512_init(&c11);    sph_echo512(&c11, b, 64);      sph_echo512_close(&c11, a);
    memcpy(out, a, 32);
}
