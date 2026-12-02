// Copyright (c) 2026 The BitVault Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// BVT_V16 (8.26.16): per-algorithm difficulty, idle-algorithm easing, 10-minute future limit, and activation at
// height >= BvtV16Height AND parent median time past >= BvtV16Time. All on synthetic mainnet-parameter chains.

#include <arith_uint256.h>
#include <chain.h>
#include <chainparams.h>
#include <pow.h>
#include <primitives/block.h>
#include <test/util/setup_common.h>
#include <util/chaintype.h>

#include <boost/test/unit_test.hpp>

#include <algorithm>
#include <deque>
#include <limits>
#include <vector>

namespace {
// A chain whose blocks keep stable addresses (std::deque never moves existing elements on push_back).
struct Chain {
    std::deque<CBlockIndex> blocks;
    const Consensus::Params& p;
    explicit Chain(const Consensus::Params& params) : p(params) {}
    CBlockIndex* tip() { return blocks.empty() ? nullptr : &blocks.back(); }
    // Append a block of `algo` at time t. With honest=true its nBits is exactly what the rules require.
    CBlockIndex* add(int algo, uint32_t t, bool honest = true, uint32_t bits = 0x1e0fffff)
    {
        CBlockHeader h;
        h.nVersion = 0x20000000 | GetVersionForAlgo(algo);
        h.nTime = t;
        CBlockIndex* prev = tip();
        h.nBits = honest && prev ? GetNextWorkRequired(prev, &h, p, algo) : bits;
        blocks.emplace_back(h);
        CBlockIndex& b = blocks.back();
        b.pprev = prev;
        b.nHeight = prev ? prev->nHeight + 1 : 59000;
        b.nVersion = h.nVersion; b.nTime = h.nTime; b.nBits = h.nBits;
        b.pskip = nullptr; // no BuildSkip(): the chain starts at 59000 with nothing below it
        return &b;
    }
};
arith_uint256 Target(uint32_t bits) { arith_uint256 t; t.SetCompact(bits); return t; }
// a target is `steps` doublings of base, allowing for the compact (nBits) rounding of either value
bool Doubled(const arith_uint256& got, const arith_uint256& base, int steps)
{
    arith_uint256 want = base;
    want <<= steps;
    const arith_uint256 slack = want >> 14;
    return got + slack >= want && got <= want + slack;
}
uint32_t NextBits(CBlockIndex* tip, const Consensus::Params& p, int algo, uint32_t t)
{
    CBlockHeader h;
    h.nVersion = 0x20000000 | GetVersionForAlgo(algo);
    h.nTime = t;
    return GetNextWorkRequired(tip, &h, p, algo);
}
int64_t Mtp(const CBlockIndex* b)
{
    std::vector<int64_t> v;
    for (int i = 0; i < 11 && b; ++i, b = b->pprev) v.push_back(b->nTime);
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}
const int CLASSIC[] = {ALGO_SHA256D, ALGO_SCRYPT, ALGO_GROESTL, ALGO_SKEIN, ALGO_QUBIT, ALGO_ODO, ALGO_EQUIHASH,
                       ALGO_ETHASH, ALGO_RANDOMX, ALGO_VERSAHASH, ALGO_KHEAVYHASH};
} // namespace

BOOST_FIXTURE_TEST_SUITE(bvt_v16_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(mainnet_activation_values)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    BOOST_CHECK_EQUAL(cp->GetConsensus().BvtV16Height, 60000);
    BOOST_CHECK_EQUAL(cp->GetConsensus().BvtV16Time, 1796990400); // 11 Dec 2026 12:00:00 UTC
    BOOST_CHECK(!cp->GetConsensus().fBvtV16RealPow);
}

BOOST_AUTO_TEST_CASE(activation_needs_both_height_and_median_time_past)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    const Consensus::Params& p = cp->GetConsensus();
    const uint32_t T = 1796990400;
    // (a) median time past already past T long before the height: first v16 block is exactly height 60000
    {
        Chain c(p);
        for (int i = 0; i < 1100; ++i) c.add(ALGO_SCRYPT, T + 1000 + 60 * i, false);   // heights 59000..60099
        for (auto& b : c.blocks) {
            const bool want = b.nHeight + 1 >= 60000 && Mtp(&b) >= T;
            BOOST_CHECK_EQUAL(BvtV16Active(&b, p), want);
            if (b.nHeight == 59998) BOOST_CHECK(!BvtV16Active(&b, p));
            if (b.nHeight == 59999) BOOST_CHECK(BvtV16Active(&b, p));   // the block at 60000 is the first
        }
    }
    // (b) height already past 60000, median time past reaches T later: activation exactly at the first such block
    {
        Chain c(p);
        const uint32_t start = T - 1200 * 60;                                            // crosses T around height 60200
        for (int i = 0; i < 1400; ++i) c.add(ALGO_SCRYPT, start + 60 * i, false);
        int first = -1;
        bool seen = false;
        for (auto& b : c.blocks) {
            const bool want = b.nHeight + 1 >= 60000 && Mtp(&b) >= T;
            BOOST_CHECK_EQUAL(BvtV16Active(&b, p), want);
            if (want && first < 0) first = b.nHeight + 1;
            if (seen) BOOST_CHECK(want);                                                   // never switches back off
            seen |= want;
        }
        BOOST_CHECK(first > 60000);
        BOOST_TEST_MESSAGE("v16 first block in (b): " << first);
    }
}

BOOST_AUTO_TEST_CASE(nothing_changes_before_activation)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    const Consensus::Params& p = cp->GetConsensus();
    Consensus::Params off = p;
    off.BvtV16Height = std::numeric_limits<int>::max();
    Chain c(off);
    const uint32_t t0 = 1796000000;                                                     // before T: inactive throughout
    for (int i = 0; i < 1300; ++i) c.add(CLASSIC[i % 11], t0 + 37 * i);
    for (int algo = 0; algo < NUM_ALGOS_IMPL; ++algo) {
        BOOST_CHECK_EQUAL(NextBits(c.tip(), p, algo, c.tip()->nTime + 5000), NextBits(c.tip(), off, algo, c.tip()->nTime + 5000));
    }
    BOOST_CHECK_EQUAL(BvtMaxFutureBlockTime(c.tip(), p), MAX_FUTURE_BLOCK_TIME);
}

BOOST_AUTO_TEST_CASE(each_algorithm_has_its_own_difficulty_300_fast_blocks)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = cp->GetConsensus();
    p.BvtV16Height = 59001; p.BvtV16Time = 0;                                            // v16 from the 2nd block on
    Consensus::Params old = p;
    old.BvtV16Height = std::numeric_limits<int>::max();
    Chain c(p);
    uint32_t t = 1797000000;
    c.add(ALGO_SCRYPT, t, false, 0x1d00ffff);
    for (int i = 0; i < 11 * 30; ++i) c.add(CLASSIC[i % 11], t += 60);                 // every algo at its ideal pace
    std::vector<uint32_t> before(NUM_ALGOS_IMPL);
    for (int a = 0; a < NUM_ALGOS_IMPL; ++a) before[a] = NextBits(c.tip(), p, a, t + 1);
    const arith_uint256 sha_before = Target(before[ALGO_SHA256D]);
    for (int i = 0; i < 300; ++i) c.add(ALGO_SHA256D, t += 5);                          // one algo mines 300 blocks fast
    const uint32_t now = t + 1;                                                         // 1500 s later: no idle easing yet
    const arith_uint256 sha_after = Target(NextBits(c.tip(), p, ALGO_SHA256D, now));
    BOOST_CHECK(sha_after * 1000 < sha_before);                                         // sha256d got much harder
    for (int a : CLASSIC) {
        if (a == ALGO_SHA256D) continue;
        BOOST_CHECK_EQUAL(NextBits(c.tip(), p, a, now), before[a]);                     // nobody else changed
    }
    // the old rules gave every classic algorithm except scrypt the same, tip-based difficulty
    BOOST_CHECK_EQUAL(NextBits(c.tip(), old, ALGO_GROESTL, now), NextBits(c.tip(), old, ALGO_SHA256D, now));
    BOOST_CHECK(NextBits(c.tip(), p, ALGO_GROESTL, now) != NextBits(c.tip(), p, ALGO_SHA256D, now));
}

BOOST_AUTO_TEST_CASE(idle_algorithm_eases_after_one_hour_then_every_30_minutes)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = cp->GetConsensus();
    p.BvtV16Height = 59001; p.BvtV16Time = 0;
    const arith_uint256 powLimit = UintToArith256(p.powLimit);
    Chain c(p);
    uint32_t t = 1797000000;
    c.add(ALGO_SCRYPT, t, false, 0x1d00ffff);
    for (int i = 0; i < 11 * 30; ++i) c.add(CLASSIC[i % 11], t += 60);
    for (int i = 0; i < 300; ++i) c.add(ALGO_SHA256D, t += 5);                          // sha256d hard now, then it stops
    const uint32_t last = c.tip()->nTime;
    const arith_uint256 base = Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 60));
    BOOST_CHECK(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 3600)) == base);       // exactly 1 hour: not yet
    BOOST_CHECK(Doubled(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 3601)), base, 1));
    BOOST_CHECK(Doubled(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 5399)), base, 1));
    BOOST_CHECK(Doubled(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 5400)), base, 2));
    BOOST_CHECK(Doubled(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 7200)), base, 3));
    BOOST_CHECK(Target(NextBits(c.tip(), p, ALGO_SHA256D, last + 30 * 86400)) <= powLimit);   // never past the limit
    // a block that comes after the easing is valid at the eased target and the next one starts from it
    CBlockIndex* eased = c.add(ALGO_SHA256D, last + 5400);
    BOOST_CHECK(Doubled(Target(eased->nBits), base, 2));
    // other algorithms ease on their own clock: their last block was long before, so they are easier too
    BOOST_CHECK(Target(NextBits(c.tip(), p, ALGO_GROESTL, last + 5400)) > Target(NextBits(c.tip(), p, ALGO_GROESTL, c.tip()->nTime - 5000)));
}

BOOST_AUTO_TEST_CASE(easing_never_goes_past_the_starting_difficulty)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = cp->GetConsensus();
    p.BvtV16Height = 59001; p.BvtV16Time = 0;
    const arith_uint256 start = Target(InitialDifficulty(p, ALGO_BVTALGO_ASIC));
    Chain c(p);
    uint32_t t = 1797000000;
    c.add(ALGO_SCRYPT, t, false, 0x1d00ffff);
    c.add(ALGO_BVTALGO_ASIC, t += 60);                                                  // first lane block: start difficulty
    BOOST_CHECK(Target(c.tip()->nBits) == start);
    for (int i = 0; i < 200; ++i) c.add(ALGO_BVTALGO_ASIC, t += 10);                    // a big ASIC farm, then gone
    BOOST_CHECK(Target(c.tip()->nBits) < start);
    BOOST_CHECK(Target(NextBits(c.tip(), p, ALGO_BVTALGO_ASIC, t + 365 * 86400)) == start);   // back to start, no further
}

BOOST_AUTO_TEST_CASE(bvtalgo_lanes_use_their_own_blocks)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = cp->GetConsensus();
    p.BvtV16Height = 59001; p.BvtV16Time = 0;
    Consensus::Params old = p;
    old.BvtV16Height = std::numeric_limits<int>::max();
    Chain c(p);
    uint32_t t = 1797000000;
    c.add(ALGO_SCRYPT, t, false, 0x1d00ffff);
    for (int i = 0; i < 100; ++i) c.add(ALGO_BVTALGO_CPU, t += 400);                    // cpu lane twice as fast as ideal
    BOOST_CHECK(Target(NextBits(c.tip(), p, ALGO_BVTALGO_CPU, t + 1)) < Target(InitialDifficulty(p, ALGO_BVTALGO_CPU)));
    BOOST_CHECK_EQUAL(NextBits(c.tip(), old, ALGO_BVTALGO_CPU, t + 1), InitialDifficulty(old, ALGO_BVTALGO_CPU)); // old: frozen
}

BOOST_AUTO_TEST_CASE(never_mined_algorithm_starts_at_its_initial_difficulty)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = cp->GetConsensus();
    p.BvtV16Height = 59001; p.BvtV16Time = 0;
    Chain c(p);
    uint32_t t = 1797000000;
    c.add(ALGO_SCRYPT, t, false, 0x1d00ffff);
    for (int i = 0; i < 50; ++i) c.add(ALGO_SHA256D, t += 60);
    BOOST_CHECK_EQUAL(NextBits(c.tip(), p, ALGO_ODO, t + 60), InitialDifficulty(p, ALGO_ODO));
}

BOOST_AUTO_TEST_CASE(future_limit_is_10_minutes_from_activation)
{
    const auto cp = CreateChainParams(*m_node.args, ChainType::MAIN);
    const Consensus::Params& p = cp->GetConsensus();
    Chain c(p);
    for (int i = 0; i < 1100; ++i) c.add(ALGO_SCRYPT, 1796990400 + 1000 + 60 * i, false);
    for (auto& b : c.blocks) {
        BOOST_CHECK_EQUAL(BvtMaxFutureBlockTime(&b, p), BvtV16Active(&b, p) ? 600 : 7200);
    }
}

BOOST_AUTO_TEST_SUITE_END()
