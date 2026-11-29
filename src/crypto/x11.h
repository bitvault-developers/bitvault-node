// BVTALGO ASIC lane: standard X11 (same as Dash), so stock X11 ASIC machines can mine it.
#ifndef BITVAULT_CRYPTO_X11_H
#define BITVAULT_CRYPTO_X11_H

#include <cstddef>

// Writes the first 32 bytes of the X11 result to out.
void HashX11Raw(const unsigned char* data, size_t len, unsigned char out[32]);

#endif // BITVAULT_CRYPTO_X11_H
