// BVTALGO lane tests: engine test values, algo ids and version codes, start heights.
// The expected values were produced independently (reference libraries + Python SHA-256).
#include <chain.h>
#include <chainparams.h>
#include <crypto/bvtkawpow/include/ethash/progpow.hpp>
#include <crypto/kawpow_bvt.h>
#include <crypto/randomx_bvt.h>
#include <crypto/x11.h>
#include <primitives/block.h>
#include <test/util/setup_common.h>
#include <validation.h>

#include <boost/test/unit_test.hpp>

#include <cstdio>
#include <cstring>
#include <string>

namespace {
std::string HexBytes(const unsigned char* p, size_t n, bool reverse)
{
    static const char* digits = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; i++) {
        const unsigned char b = reverse ? p[n - 1 - i] : p[i];
        s += digits[b >> 4];
        s += digits[b & 15];
    }
    return s;
}
} // namespace

BOOST_FIXTURE_TEST_SUITE(bvtalgo_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(asic_lane_x11_matches_dash_genesis)
{
    unsigned char h[80] = {0};
    const uint32_t ver = 1, t = 1390095618, bits = 0x1e0ffff0, nonce = 28917698;
    memcpy(h, &ver, 4);
    const char* merkle = "e0028eb9648db56b1ac77cf090b99048a8007e2bb64b68f092c03c7f56a662c7";
    for (int i = 0; i < 32; i++) {
        unsigned v;
        sscanf(merkle + 2 * i, "%2x", &v);
        h[36 + 31 - i] = (unsigned char)v;
    }
    memcpy(h + 68, &t, 4);
    memcpy(h + 72, &bits, 4);
    memcpy(h + 76, &nonce, 4);
    unsigned char out[32];
    HashX11Raw(h, 80, out);
    BOOST_CHECK_EQUAL(HexBytes(out, 32, true), "00000ffd590b1485b3caadc19b22e6379c733355108f107a430458cdf3407ab6");
}

BOOST_AUTO_TEST_CASE(cpu_lane_randomx_bvt_value)
{
    unsigned char hdr[80];
    for (int i = 0; i < 80; i++) hdr[i] = (unsigned char)i;
    const uint256 a = BvtAlgoCpuHash(hdr, 80, 1799625600);
    BOOST_CHECK_EQUAL(a.GetHex(), "c76c519f9cd071aa4c1375e054bd12e7db61575bc8f2ee535a2b24429001493f");
    BOOST_CHECK(BvtAlgoCpuHash(hdr, 80, 1799625600) == a);                     // same key period, same hash
    BOOST_CHECK(BvtAlgoCpuHash(hdr, 80, 1799625600 + 7 * 24 * 60 * 60) != a);  // next key period, new hash
}

BOOST_AUTO_TEST_CASE(gpu_lane_kawpow_bvt_values)
{
    bvtkp::hash256 h{};
    for (int i = 0; i < 32; i++) h.bytes[i] = (uint8_t)(i * 7);
    const auto r = bvtkp_progpow::hash(bvtkp::get_global_epoch_context(0), 30, h, 0x12345678ull);
    BOOST_CHECK_EQUAL(HexBytes(r.final_hash.bytes, 32, false), "7f838aab7e3b30378b71d7724e29a69557bb23e0421d3b54ac0f420a6e96c15d");

    unsigned char hdr[76];
    for (int i = 0; i < 76; i++) hdr[i] = (unsigned char)i;
    BOOST_CHECK_EQUAL(BvtAlgoGpuHash(hdr, 0x12345678, 1795000000).GetHex(), "92a759d29d6400ba7ffb0d2aa414fdbb603f0f3fd8a239b290c096c6722f40e3");
    BOOST_CHECK_EQUAL(BvtAlgoGpuEpoch(1795000000), 0);
    BOOST_CHECK_EQUAL(BvtAlgoGpuEpoch(1798761600 + 450000), 1);
}

BOOST_AUTO_TEST_CASE(lane_ids_names_and_version_codes)
{
    BOOST_CHECK_EQUAL(NUM_ALGOS, 14);
    BOOST_CHECK_EQUAL(GetVersionForAlgo(ALGO_BVTALGO_CPU), 22 << 8);
    BOOST_CHECK_EQUAL(GetVersionForAlgo(ALGO_BVTALGO_GPU), 24 << 8);
    BOOST_CHECK_EQUAL(GetVersionForAlgo(ALGO_BVTALGO_ASIC), 26 << 8);
    for (int algo : {(int)ALGO_BVTALGO_CPU, (int)ALGO_BVTALGO_GPU, (int)ALGO_BVTALGO_ASIC}) {
        CBlockHeader header;
        header.nVersion = 0x20000000 | GetVersionForAlgo(algo);
        BOOST_CHECK_EQUAL(header.GetAlgo(), algo);
        BOOST_CHECK_EQUAL(GetAlgoByName(GetAlgoName(algo), -1), algo);
    }
}

BOOST_AUTO_TEST_CASE(lanes_off_on_mainnet_on_from_150_on_test_chain)
{
    const auto main_params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto test_params = CreateChainParams(*m_node.args, ChainType::REGTEST);
    const int lanes[] = {ALGO_BVTALGO_CPU, ALGO_BVTALGO_GPU, ALGO_BVTALGO_ASIC};
    CBlockIndex prev;
    for (int h : {0, 50000, 145000, 2000000}) {
        prev.nHeight = h;
        for (int algo : lanes) BOOST_CHECK(!IsAlgoActive(&prev, main_params->GetConsensus(), algo));
        BOOST_CHECK(IsAlgoActive(&prev, main_params->GetConsensus(), ALGO_SCRYPT));
    }
    prev.nHeight = 148; // checks block 149
    for (int algo : lanes) BOOST_CHECK(!IsAlgoActive(&prev, test_params->GetConsensus(), algo));
    prev.nHeight = 149; // checks block 150
    for (int algo : lanes) BOOST_CHECK(IsAlgoActive(&prev, test_params->GetConsensus(), algo));
    BOOST_CHECK(!IsAlgoActive(&prev, test_params->GetConsensus(), ALGO_UNKNOWN));
}

BOOST_AUTO_TEST_SUITE_END()
