// BVTALGO CPU lane. Light-mode RandomX (256 MB cache per key) for block checking.
// Keeps the current and the previous key period ready, so blocks near a key change verify without a rebuild.
#include <crypto/randomx_bvt.h>
#include <crypto/randomx_bvt_api.h>
#include <crypto/sha256.h>

#include <cstring>
#include <mutex>

namespace {
struct KeySlot {
    uint32_t epoch{0};
    bool ready{false};
    bvt_randomx_cache* cache{nullptr};
    bvt_randomx_vm* vm{nullptr};
    uint64_t lastUse{0};
};

std::mutex g_bvt_rx_mutex;
KeySlot g_bvt_rx_slots[2];
uint64_t g_bvt_rx_uses{0};
bool g_bvt_rx_flags_ready{false};
bvt_randomx_flags g_bvt_rx_flags{RANDOMX_FLAG_DEFAULT};

uint256 FailHash()
{
    uint256 h;
    memset(h.begin(), 0xFF, 32); // can never meet any target
    return h;
}
} // namespace

uint256 BvtAlgoCpuHash(const unsigned char* data, size_t len, uint32_t keyEpoch)
{
    std::lock_guard<std::mutex> lock(g_bvt_rx_mutex);
    if (!g_bvt_rx_flags_ready) {
        // JIT off, same as the existing randomx lane (W^X limits crash some hosts). The hash result is identical either way.
        g_bvt_rx_flags = (bvt_randomx_flags)(bvt_randomx_get_flags() & ~RANDOMX_FLAG_JIT);
        g_bvt_rx_flags_ready = true;
    }

    KeySlot* slot = nullptr;
    for (auto& s : g_bvt_rx_slots) {
        if (s.ready && s.epoch == keyEpoch) slot = &s;
    }
    if (!slot) {
        slot = (g_bvt_rx_slots[0].lastUse <= g_bvt_rx_slots[1].lastUse) ? &g_bvt_rx_slots[0] : &g_bvt_rx_slots[1];
        slot->ready = false;
        if (!slot->cache) slot->cache = bvt_randomx_alloc_cache(g_bvt_rx_flags);
        if (!slot->cache) return FailHash();

        // key = SHA256("BVTALGO-CPU-KEY" || keyEpoch as 4 little-endian bytes)
        static const char tag[] = "BVTALGO-CPU-KEY";
        const unsigned char ep[4] = {(unsigned char)(keyEpoch), (unsigned char)(keyEpoch >> 8),
                                     (unsigned char)(keyEpoch >> 16), (unsigned char)(keyEpoch >> 24)};
        unsigned char key[32];
        CSHA256().Write(reinterpret_cast<const unsigned char*>(tag), sizeof(tag) - 1).Write(ep, 4).Finalize(key);
        bvt_randomx_init_cache(slot->cache, key, sizeof(key));

        if (slot->vm) {
            bvt_randomx_vm_set_cache(slot->vm, slot->cache);
        } else {
            slot->vm = bvt_randomx_create_vm(g_bvt_rx_flags, slot->cache, nullptr);
            if (!slot->vm) return FailHash();
        }
        slot->epoch = keyEpoch;
        slot->ready = true;
    }

    slot->lastUse = ++g_bvt_rx_uses;
    uint256 result;
    bvt_randomx_calculate_hash(slot->vm, data, len, result.begin());
    return result;
}
