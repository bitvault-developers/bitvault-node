// Copyright (c) 2026 The BitVault Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// BVT_MINT (8.27.0): the one-time 1 billion fork. Checks the amounts (total lands on exactly 1,000,000,000 BVT),
// the coinbase checks, the block's net-new count, and that exactly one block qualifies (first block with height >=
// BvtMintHeight AND parent median time past >= BvtMintTime).

#include <bitvault_mint.h>
#include <chain.h>
#include <chainparams.h>
#include <consensus/amount.h>
#include <pow.h>
#include <primitives/block.h>
#include <primitives/transaction.h>
#include <test/util/setup_common.h>
#include <util/chaintype.h>

#include <boost/test/unit_test.hpp>

#include <deque>
#include <set>

using namespace bitvault;

namespace {
CTransactionRef Coinbase(const std::vector<std::pair<CAmount, CScript>>& outs)
{
    CMutableTransaction tx;
    tx.vin.resize(1);
    tx.vin[0].prevout.SetNull();
    for (const auto& [v, s] : outs) tx.vout.emplace_back(v, s);
    return MakeTransactionRef(tx);
}
CScript Spk(unsigned char c) { return CScript() << OP_0 << std::vector<unsigned char>(20, c); }
} // namespace

BOOST_FIXTURE_TEST_SUITE(bvt_mint_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(wallets_are_52_unique_p2wpkh)
{
    std::set<CScript> seen;
    int partners = 0, markets = 0, founder = 0, team = 0;
    for (const auto& w : MINT_WALLETS) {
        const CScript s = MintScript(w);
        BOOST_CHECK_EQUAL(s.size(), 22U);
        BOOST_CHECK(s[0] == OP_0 && s[1] == 20);
        seen.insert(s);
        partners += w.kind == MintKind::PARTNER; markets += w.kind == MintKind::MARKET;
        founder += w.kind == MintKind::FOUNDER; team += w.kind == MintKind::TEAM;
    }
    BOOST_CHECK_EQUAL(seen.size(), 52U);
    BOOST_CHECK_EQUAL(partners, 25); BOOST_CHECK_EQUAL(markets, 25);
    BOOST_CHECK_EQUAL(founder, 1); BOOST_CHECK_EQUAL(team, 1);
    BOOST_CHECK_EQUAL(MINT_FIXED_TOTAL, CAmount{500'000'000} * COIN);
}

BOOST_AUTO_TEST_CASE(total_lands_on_exactly_one_billion)
{
    // About the real supply on 5 Dec 2026 plus odd satoshis, and a few block net-new values.
    for (const CAmount supply : {CAmount{191'533'395'32680330}, CAmount{192'000'000} * COIN + 7, CAmount{100} * COIN}) {
        for (const CAmount net : {CAmount{3} * COIN, CAmount{0}, CAmount{-5} * COIN, CAmount{3} * COIN + 1}) {
            const auto outs = MintOutputs(supply, net);
            BOOST_REQUIRE(outs);
            BOOST_CHECK_EQUAL(outs->size(), 52U);
            BOOST_CHECK_EQUAL(supply + net + MintOutputsTotal(*outs), MINT_TARGET_SUPPLY);
            CAmount first_market = -1, other_market = -1;
            for (size_t i = 0; i < outs->size(); ++i) {
                const auto kind = MINT_WALLETS[i].kind;
                if (kind == MintKind::PARTNER) BOOST_CHECK_EQUAL((*outs)[i].first, MINT_PARTNER_VALUE);
                if (kind == MintKind::FOUNDER) BOOST_CHECK_EQUAL((*outs)[i].first, MINT_FOUNDER_VALUE);
                if (kind == MintKind::TEAM) BOOST_CHECK_EQUAL((*outs)[i].first, MINT_TEAM_VALUE);
                if (kind == MintKind::MARKET) {
                    if (first_market < 0) first_market = (*outs)[i].first;
                    else if (other_market < 0) other_market = (*outs)[i].first;
                    else BOOST_CHECK_EQUAL((*outs)[i].first, other_market); // markets 2..25 are equal
                }
                BOOST_CHECK((*outs)[i].second == MintScript(MINT_WALLETS[i]));
            }
            BOOST_CHECK(first_market >= other_market && first_market - other_market < MINT_MARKETS);
        }
    }
    // Real-size case: each market wallet gets about 1.23 crore.
    const auto real = MintOutputs(CAmount{191'533'395'32680330} + CAmount{9'000} * 3 * COIN, CAmount{3} * COIN);
    BOOST_REQUIRE(real);
    BOOST_CHECK((*real)[30].first > CAmount{12'000'000} * COIN && (*real)[30].first < CAmount{12'500'000} * COIN);
}

BOOST_AUTO_TEST_CASE(refuses_impossible_numbers)
{
    BOOST_CHECK(!MintOutputs(-1, 0));
    BOOST_CHECK(!MintOutputs(MINT_TARGET_SUPPLY + 1, 0));
    BOOST_CHECK(!MintOutputs(MINT_TARGET_SUPPLY - MINT_FIXED_TOTAL, 0));      // nothing left for the markets
    BOOST_CHECK(!MintOutputs(0, -CAmount{1} * COIN));                         // more than 500M for the markets
    BOOST_CHECK(MintOutputs(0, 0));                                           // exactly 500M for the markets
}

BOOST_AUTO_TEST_CASE(coinbase_check_and_net_new)
{
    const CAmount supply = CAmount{191'600'000} * COIN;
    const CAmount fees = 20'000;
    // normal coinbase: 3 BVT + fees to two ordinary outputs
    std::vector<std::pair<CAmount, CScript>> normal{{CAmount{1} * COIN, Spk(1)}, {CAmount{2} * COIN + fees, Spk(2)}};
    // another transaction in the block burns 0.5 BVT to OP_RETURN
    CMutableTransaction burn;
    burn.vin.resize(1);
    burn.vin[0].prevout = COutPoint(uint256::ONE, 0);
    burn.vout.emplace_back(CAmount{50'000'000}, CScript() << OP_RETURN);
    CBlock block;
    block.vtx = {Coinbase(normal), MakeTransactionRef(burn)};
    const CAmount net = MintBlockNetNew(block, fees);
    BOOST_CHECK_EQUAL(net, CAmount{3} * COIN - CAmount{50'000'000});
    const auto outs = MintOutputs(supply, net);
    BOOST_REQUIRE(outs);
    // the node's coinbase: normal outputs + the 52 mint outputs; net-new must not change when they are added
    auto full = normal;
    full.insert(full.end(), outs->begin(), outs->end());
    block.vtx[0] = Coinbase(full);
    BOOST_CHECK_EQUAL(MintBlockNetNew(block, fees), net);
    BOOST_CHECK(CoinbasePaysMint(*block.vtx[0], *outs));
    // one satoshi short on one wallet: refused
    auto shorter = full;
    shorter.back().first -= 1;
    BOOST_CHECK(!CoinbasePaysMint(*Coinbase(shorter), *outs));
    // an extra payment to a mint wallet: refused
    auto extra = full;
    extra.emplace_back(1, MintScript(MINT_WALLETS[0]));
    BOOST_CHECK(!CoinbasePaysMint(*Coinbase(extra), *outs));
    // a missing wallet: refused
    auto missing = full;
    missing.pop_back();
    BOOST_CHECK(!CoinbasePaysMint(*Coinbase(missing), *outs));
    // split into two outputs to the same wallet: accepted (same total)
    auto split = full;
    split.back().first -= 100;
    split.emplace_back(100, split.back().second);
    BOOST_CHECK(CoinbasePaysMint(*Coinbase(split), *outs));
}

BOOST_AUTO_TEST_CASE(exactly_one_block_qualifies)
{
    const auto chainParams = CreateChainParams(*m_node.args, ChainType::MAIN);
    Consensus::Params p = chainParams->GetConsensus();
    BOOST_CHECK_EQUAL(p.BvtMintHeight, 66000);
    BOOST_CHECK_EQUAL(p.BvtMintTime, 1797249600);
    for (const bool height_limits : {false, true}) {
        Consensus::Params q = p;
        q.BvtMintHeight = height_limits ? 65120 : 65000; // with true, the time is reached before the height floor
        std::deque<CBlockIndex> blocks;
        int qualified = 0, at = -1;
        uint32_t t = q.BvtMintTime - 60 * 100;
        for (int i = 0; i < 300; ++i, t += 60) {
            CBlockIndex* prev = blocks.empty() ? nullptr : &blocks.back();
            if (prev && BvtMintBlock(prev, q)) { ++qualified; at = prev->nHeight + 1; }
            blocks.emplace_back();
            CBlockIndex& b = blocks.back();
            b.pprev = prev; b.pskip = nullptr;
            b.nHeight = prev ? prev->nHeight + 1 : 65000;
            b.nTime = t;
        }
        BOOST_CHECK_EQUAL(qualified, 1);
        if (height_limits) BOOST_CHECK_EQUAL(at, 65120);
        else BOOST_CHECK(at > 65100 && at < 65110); // median time past crosses about 6 blocks after the clock does
    }
}

BOOST_AUTO_TEST_SUITE_END()
