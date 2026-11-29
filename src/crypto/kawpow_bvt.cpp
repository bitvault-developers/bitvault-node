// BVTALGO GPU lane engine. Uses the light cache (about 16 MB per epoch), so nodes need no DAG to check blocks.
#include <crypto/kawpow_bvt.h>
#include <crypto/bvtkawpow/include/ethash/progpow.hpp>
#include <crypto/sha256.h>

static constexpr uint32_t BVT_GPU_EPOCH_START = 1798761600; // 2027-01-01 00:00:00 UTC
static constexpr uint32_t BVT_GPU_EPOCH_SECONDS = 450000;   // 7500 x 60 s

int BvtAlgoGpuEpoch(uint32_t nTime)
{
    if (nTime < BVT_GPU_EPOCH_START) return 0;
    return static_cast<int>((nTime - BVT_GPU_EPOCH_START) / BVT_GPU_EPOCH_SECONDS);
}

int BvtAlgoGpuPeriod(uint32_t nTime)
{
    return static_cast<int>(nTime / 60);
}

uint256 BvtAlgoGpuHash(const unsigned char* header76, uint32_t nNonce, uint32_t nTime)
{
    // header hash = SHA256d(header76): the miner gets this from the pool and only varies the nonce
    unsigned char h1[32];
    bvtkp::hash256 header_hash;
    CSHA256().Write(header76, 76).Finalize(h1);
    CSHA256().Write(h1, 32).Finalize(header_hash.bytes);

    const bvtkp::epoch_context& ctx = bvtkp::get_global_epoch_context(BvtAlgoGpuEpoch(nTime));
    const bvtkp::result r = bvtkp_progpow::hash(ctx, BvtAlgoGpuPeriod(nTime), header_hash, nNonce);

    uint256 out; // KawPoW miners compare the final hash as a big-endian number, so store it reversed
    for (int i = 0; i < 32; i++) out.begin()[i] = r.final_hash.bytes[31 - i];
    return out;
}
