// BVTALGO GPU lane: KawPoW (ProgPoW 0.9.4 as used by Ravencoin) with BVT-only padding "BITVAULTBVTALGO",
// so Ravencoin miners and rented Ravencoin hashpower cannot mine it unchanged.
#ifndef BITVAULT_CRYPTO_KAWPOW_BVT_H
#define BITVAULT_CRYPTO_KAWPOW_BVT_H

#include <uint256.h>

#include <cstdint>

// header76 = nVersion | hashPrevBlock | hashMerkleRoot | nTime | nBits (the 80-byte base header without the nonce).
uint256 BvtAlgoGpuHash(const unsigned char* header76, uint32_t nNonce, uint32_t nTime);

// DAG epoch: 0 until 1 Jan 2027, then +1 every 450000 s (7500 x 60 s, the Ravencoin/Ethereum pace). Starts small: 1 GB.
int BvtAlgoGpuEpoch(uint32_t nTime);

// "Block number" that drives the ProgPoW program period (changes every 3 x 60 s): nTime / 60.
int BvtAlgoGpuPeriod(uint32_t nTime);

#endif // BITVAULT_CRYPTO_KAWPOW_BVT_H
