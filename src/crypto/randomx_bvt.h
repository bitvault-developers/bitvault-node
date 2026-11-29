// BVTALGO CPU lane: RandomX built with BVT-only settings (salt "BVTALGO-CPU\x01"),
// so Monero RandomX hardware and rented Monero hashpower cannot mine it unchanged.
#ifndef BITVAULT_CRYPTO_RANDOMX_BVT_H
#define BITVAULT_CRYPTO_RANDOMX_BVT_H

#include <uint256.h>

#include <cstddef>
#include <cstdint>

// keyEpoch = start time of the current key period (see BvtAlgoCpuKey). Thread-safe.
uint256 BvtAlgoCpuHash(const unsigned char* data, size_t len, uint32_t keyEpoch);

#endif // BITVAULT_CRYPTO_RANDOMX_BVT_H
