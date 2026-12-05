// Copyright (c) 2026 The BitVault Core developers
// Distributed under the MIT software license.

#ifndef BITVAULT_MINT_H
#define BITVAULT_MINT_H

#include <consensus/amount.h>
#include <primitives/block.h>
#include <primitives/transaction.h>
#include <script/script.h>
#include <util/strencodings.h>

#include <optional>
#include <utility>
#include <vector>

/**
 * BVT_MINT (8.27.0): the one-time 1 billion fork.
 *
 * In exactly one block - the first block whose height is >= BvtMintHeight AND whose parent's median time past is
 * >= BvtMintTime - the coinbase also pays 52 new outputs to fixed cold-wallet addresses, so that the total coin
 * supply right after that block is exactly 1,000,000,000 BVT:
 *
 *   25 partner wallets  10,000,000 BVT each   (250,000,000)
 *    1 founder wallet  120,000,000 BVT
 *    1 team wallet     130,000,000 BVT
 *   25 market wallets  share what is left: 1,000,000,000 - supply before the block - 500,000,000 - the block's own
 *                      net new coins. Split equally; the satoshi remainder goes to the first market wallet.
 *
 * "Supply before the block" is the node's own count of every unspent coin after the parent block (the same number
 * gettxoutsetinfo reports as total_amount). Nothing that exists is changed, moved or removed: the fork only adds
 * outputs. Every other block validates exactly as in 8.26.16.
 */
namespace bitvault {

static constexpr CAmount MINT_TARGET_SUPPLY = CAmount{1'000'000'000} * COIN;
static constexpr CAmount MINT_PARTNER_VALUE = CAmount{10'000'000} * COIN;
static constexpr CAmount MINT_FOUNDER_VALUE = CAmount{120'000'000} * COIN;
static constexpr CAmount MINT_TEAM_VALUE = CAmount{130'000'000} * COIN;
static constexpr int MINT_PARTNERS = 25;
static constexpr int MINT_MARKETS = 25;
static constexpr CAmount MINT_FIXED_TOTAL = MINT_PARTNER_VALUE * MINT_PARTNERS + MINT_FOUNDER_VALUE + MINT_TEAM_VALUE;

enum class MintKind { PARTNER, MARKET, FOUNDER, TEAM };
struct MintWallet { MintKind kind; const char* program; };

// P2WPKH witness programs of the 52 cold wallets made 2026-12-05 (12-word seed each, path m/84'/0'/0'/0/0).
static const MintWallet MINT_WALLETS[] = {
    {MintKind::PARTNER, "e89a475db1e7f7eea3be1b16a47bec0d53d0b2fa"}, // BVTWallet Partner bv1qazdywhd3ulm7aga7rvt2g7lvp4fapvh6xp2hes
    {MintKind::PARTNER, "36dae0cc40d5ec36e0b4b04017ab5c420a239f27"}, // BVTPool Partner bv1qxmdwpnzq6hkrdc95kpqp026ugg9z88e8z7pwx9
    {MintKind::PARTNER, "1ee55def34dc5f4c4cca267029b7f9d2960be39b"}, // BVTEx Partner bv1qrmj4mme5m305cnx2yeczndle62tqhcum3m2lzd
    {MintKind::PARTNER, "847dfca5db9e92ab4b3cc1bb7f63f45d55adfc11"}, // BVTMiner Partner bv1qs37lefwmn6f2kjeucxah7cl5t426mlq3asls6k
    {MintKind::PARTNER, "68c4e6b27b1080542707ce706a20547057e23139"}, // BVTHouse Partner bv1qdrzwdvnmzzq9gfc8eecx5gz5wpt7yvfelafudv
    {MintKind::PARTNER, "b2e256cf2f645f85f1f9025d2b1d97a17c66e63b"}, // HelloBVT Partner bv1qkt39dne0v30ctu0eqfwjk8vh597xde3mmsrgyt
    {MintKind::PARTNER, "b908ccdf23797ba3a16236884dda9efb64426cfd"}, // WhatsBVT Partner bv1qhyyveher09a68gtzx6yymk57ldjyym8afgdzan
    {MintKind::PARTNER, "62216132867e3cd2a1d9b037e0c11ef3d4759b7b"}, // BVTNFT Partner bv1qvgskzv5x0c7d9gwekqm7psg77028txmmpy2gzf
    {MintKind::PARTNER, "60ef7172293f8c675c467eab0f333814f647c63c"}, // BVTBank Partner bv1qvrhhzu3f87xxwhzx064s7vecznmy033u0kjm64
    {MintKind::PARTNER, "4a38aab6315b5869d895ae4e9f5e5025dd5497e4"}, // BVTCommunity Partner bv1qfgu24d33tdvxnky44e8f7hjsyhw4f9lyxdrc03
    {MintKind::PARTNER, "360b086502f27ab7c39ce09158ee68e38f6240dd"}, // BVTStudio Partner bv1qxc9ssegz7fat0suuuzg43mnguw8kysxac9fq0k
    {MintKind::PARTNER, "5b2ebad56a0393a3fb08e7aebc1a72cba95b6fbe"}, // BVTArbitrage Partner bv1qtvht44t2qwf687cgu7htcxnjew54kma7naju6z
    {MintKind::PARTNER, "fd6cfc748d94517d78b520361959ffc63dc918c0"}, // BVTCard Partner bv1ql4k0caydj3gh6794yqmpjk0lcc7ujxxqkjxxft
    {MintKind::PARTNER, "338760b37dc48d0c233f5b9c841373bd109dad51"}, // BVTPlay Partner bv1qxwrkpvmacjxscgeltwwggymnh5gfmt23et7xun
    {MintKind::PARTNER, "6d027ffbc88b488c0f452b30be45034a73f9d7d8"}, // BVTLearn Partner bv1qd5p8l77g3dygcr699vctu3grffeln47cghh9lm
    {MintKind::PARTNER, "9d4e9e132c0c1673eadbb478b0e7b5ebb24624a5"}, // BVT Browser Partner bv1qn48fuyevpst886kmk3utpea4aweyvf99w6jkcj
    {MintKind::PARTNER, "190e70700bb243bc9ad465a8c6e4fd649d0c6745"}, // BVT Trader Partner bv1qry88quqtkfpmexk5vk5vde8avjwsce695c8t0a
    {MintKind::PARTNER, "67b59512c54f83dc34e0b5d23220252ef420fde4"}, // BVT Defend Partner bv1qv76e2yk9f7pacd8qkhfrygp99m6zpl0ydx7t7s
    {MintKind::PARTNER, "7b03d7aa5d185c787d5774b9c8d3bf97990bf9c2"}, // BVT Events Partner bv1q0vpa02jarpw8sl2hwjuu35alj7vsh7wzma9rw5
    {MintKind::PARTNER, "04aaa864987b55f00b6ed50b13eed969de2ec3d3"}, // BVT KAREN Partner bv1qqj42seyc0d2lqzmw65938mked80zas7nfukff4
    {MintKind::PARTNER, "70dafa545cfa689cdfd5b732a62e113dd13519f3"}, // BVTSocial Partner bv1qwrd054zulf5feh74kue2vts38hgn2x0nef7ltm
    {MintKind::PARTNER, "783cb589743cc2baf94287dcf1e82ac822e801b8"}, // BVT World Partner bv1q0q7ttzt58npt472zslw0r6p2eq3wsqdcx8w3n5
    {MintKind::PARTNER, "620fa9d8aca92be7cab635e5d0bb2af04afafaeb"}, // BVTBot Partner bv1qvg86nk9v4y470j4kxhjapwe27p9047htyx5zk8
    {MintKind::PARTNER, "c76f248500f21b7644d6c4175afc811a0e5f99c1"}, // BVT Authentication Partner bv1qcahjfpgq7gdhv3xkcst44lyprg89lxwp78k0gh
    {MintKind::PARTNER, "590c58dd08209a147590dd3da211db7f10907c2a"}, // BVT Recover Partner bv1qtyx93hggyzdpgavsm576yywm0ugfqlp2wkm3yh
    {MintKind::MARKET, "6b9fa9ba2afa64896e6c5e95e6539ef2230321f2"}, // BVTWallet Market bv1qdw06nw32lfjgjmnvt627v5u77g3sxg0j2gteg9
    {MintKind::MARKET, "160cc14a20797e2e1afbc6eb99a748617ac791e6"}, // BVTPool Market bv1qzcxvzj3q09lzuxhmcm4enf6gv9av0y0xh24sfm
    {MintKind::MARKET, "bff84f8e92d524e14b0cb5f7e8ac59af6dcd9075"}, // BVTEx Market bv1qhluylr5j65jwzjcvkhm73tze4akumyr4a2ancs
    {MintKind::MARKET, "1de87654812522085724442bd8a2a6a14af4d589"}, // BVTMiner Market bv1qrh58v4ypy53qs4eygs4a3g4x5990f4vfcz9lj4
    {MintKind::MARKET, "0bffaaf9f63425cd6ec1563886a34207a841c9cf"}, // BVTHouse Market bv1qp0l6470kxsju6mkp2cugdg6zq75yrjw0ftqlzx
    {MintKind::MARKET, "007a6027442de89a3cfffae6c025ee181e7f5d64"}, // HelloBVT Market bv1qqpaxqf6y9h5f508lltnvqf0wrq087hty924asq
    {MintKind::MARKET, "02422bca1ac6733ea4946b884f5f5de601796bec"}, // WhatsBVT Market bv1qqfpzhjs6ceenafy5dwyy7h6aucqhj6lv3tf0hk
    {MintKind::MARKET, "920f1ea3cb25a13afd4631572f00898f699f725a"}, // BVTNFT Market bv1qjg83ag7tyksn4l2xx9tj7qyf3a5e7uj6azem6k
    {MintKind::MARKET, "3c0a3bb7f65dc0e574dd81162b2bb1ef3516d266"}, // BVTBank Market bv1q8s9rhdlkthqw2axasytzk2a3au63d5nxfsfumw
    {MintKind::MARKET, "d3183788814b354877dd2cf5771c9b2c5ac741f7"}, // BVTCommunity Market bv1q6vvr0zypfv65sa7a9n6hw8ym93dvws0hq46ysx
    {MintKind::MARKET, "2829f3e4b15b17e148a2deba2dd8f3648050432e"}, // BVTStudio Market bv1q9q5l8e93tvt7zj9zm6azmk8nvjq9qsewesyced
    {MintKind::MARKET, "d3ad7ebdf31c0a5a29a16f8da2f1f3d089cb7569"}, // BVTArbitrage Market bv1q6wkha00nrs9952dpd7x69u0n6zyukatfqd80k9
    {MintKind::MARKET, "1695a2e414277c760c4ef7307dd9e1bbad0c8b80"}, // BVTCard Market bv1qz6269eq5ya78vrzw7uc8mk0phwksezuqtxp7vn
    {MintKind::MARKET, "c070d081256c1df1932d9a6fa23b748ea5a53a79"}, // BVTPlay Market bv1qcpcdpqf9dswlryednfh6ywm536j62wne7huzn4
    {MintKind::MARKET, "74de691f32a4f8375e060aa0b0b3047fff455814"}, // BVTLearn Market bv1qwn0xj8ej5nurwhsxp2stpvcy0ll52kq54ygrty
    {MintKind::MARKET, "f97690e78e519969598067f0a0d2f17186282427"}, // BVT Browser Market bv1ql9mfpeuw2xvkjkvqvlc2p5h3wxrzsfp859524r
    {MintKind::MARKET, "9bcfc38abc27f44a05e3f972e92db77510368b12"}, // BVT Trader Market bv1qn08u8z4uyl6y5p0rl9ewjtdhw5grdzcj2xhzgr
    {MintKind::MARKET, "7d090efbf06f886fb7f43f96bc792660cd2c8f6f"}, // BVT Defend Market bv1q05ysa7lsd7yxldl587ttc7fxvrxjerm0a5vy93
    {MintKind::MARKET, "e2ee65c8382e7a2d303d85e98e06de900e105509"}, // BVT Events Market bv1quthxtjpc9eaz6vpash5cupk7jq8pq4gfy0kpe4
    {MintKind::MARKET, "16114bd40491a8bad94544d09e19069516a59c4d"}, // BVT KAREN Market bv1qzcg5h4qyjx5t4k29gngfuxgxj5t2t8zdlq7euy
    {MintKind::MARKET, "07a1f10dc88b9e45413d785037286b58823ccfe4"}, // BVTSocial Market bv1qq7slzrwg3w0y2sfa0pgrw2rttzprenlykj20ns
    {MintKind::MARKET, "bafc71a9c896db936553d358b5d984a3e2e13a3a"}, // BVT World Market bv1qht78r2wgjmdexe2n6dvttkvy503wzw36e20z5l
    {MintKind::MARKET, "7fdb71206264c7c977e1516cbd67d8a872516b7a"}, // BVTBot Market bv1q0ldhzgrzvnrujalp29kt6e7c4pe9z6m6tp45c3
    {MintKind::MARKET, "55158ad1fc875a8bddce583c5777f27ecfd6ce97"}, // BVT Authentication Market bv1q252c450usadghhwwtq79walj0m8adn5hx7jtej
    {MintKind::MARKET, "7b0ae15d99d72c8b127041b6804391c73feedb9f"}, // BVT Recover Market bv1q0v9wzhve6ukgkynsgxmgqsu3cul7akulgshsxq
    {MintKind::FOUNDER, "5d4016cbb515bb76bcd9e3133c648d202d3988ec"}, // Founder bv1qt4qpdja4zkahd0xeuvfnceydyqknnz8vzcdcha
    {MintKind::TEAM, "fdefe2634771797a59b1882ef705a7eaa47146f0"}, // Team bv1qlhh7yc68w9uh5kd33qh0wpd8a2j8z3hs3xspj7
};
static constexpr int MINT_WALLET_COUNT = sizeof(MINT_WALLETS) / sizeof(MINT_WALLETS[0]);
static_assert(MINT_WALLET_COUNT == 52, "52 mint wallets");

inline CScript MintScript(const MintWallet& w) { return CScript() << OP_0 << ParseHex(w.program); }

inline bool IsMintScript(const CScript& script)
{
    for (const auto& w : MINT_WALLETS) {
        if (script == MintScript(w)) return true;
    }
    return false;
}

/** The block's net new coins, not counting the 52 mint outputs: everything the coinbase pays to spendable outputs,
 *  minus the fees it collects, minus coins other transactions in the block send to unspendable outputs. */
inline CAmount MintBlockNetNew(const CBlock& block, CAmount fees)
{
    CAmount net = -fees;
    for (const CTxOut& out : block.vtx[0]->vout) {
        if (!IsMintScript(out.scriptPubKey) && !out.scriptPubKey.IsUnspendable()) net += out.nValue;
    }
    for (size_t i = 1; i < block.vtx.size(); ++i) {
        for (const CTxOut& out : block.vtx[i]->vout) {
            if (out.scriptPubKey.IsUnspendable()) net -= out.nValue;
        }
    }
    return net;
}

/** The 52 outputs the mint block must pay, in wallet order. supply_before = unspent total after the parent block;
 *  block_net_new = MintBlockNetNew(). Empty if the numbers leave no room for the market wallets. */
inline std::optional<std::vector<std::pair<CAmount, CScript>>> MintOutputs(CAmount supply_before, CAmount block_net_new)
{
    if (supply_before < 0 || supply_before > MINT_TARGET_SUPPLY) return std::nullopt;
    const CAmount market_total = MINT_TARGET_SUPPLY - supply_before - MINT_FIXED_TOTAL - block_net_new;
    if (market_total < MINT_MARKETS || market_total > MINT_TARGET_SUPPLY - MINT_FIXED_TOTAL) return std::nullopt;
    const CAmount each = market_total / MINT_MARKETS;
    CAmount remainder = market_total - each * MINT_MARKETS;
    std::vector<std::pair<CAmount, CScript>> outs;
    outs.reserve(MINT_WALLET_COUNT);
    for (const auto& w : MINT_WALLETS) {
        CAmount v = 0;
        switch (w.kind) {
        case MintKind::PARTNER: v = MINT_PARTNER_VALUE; break;
        case MintKind::FOUNDER: v = MINT_FOUNDER_VALUE; break;
        case MintKind::TEAM: v = MINT_TEAM_VALUE; break;
        case MintKind::MARKET: v = each + remainder; remainder = 0; break;
        }
        outs.emplace_back(v, MintScript(w));
    }
    return outs;
}

inline CAmount MintOutputsTotal(const std::vector<std::pair<CAmount, CScript>>& outs)
{
    CAmount t = 0;
    for (const auto& o : outs) t += o.first;
    return t;
}

/** True if, for every mint wallet, the coinbase pays it exactly the required amount (in any position, any number of
 *  outputs summing to it). */
inline bool CoinbasePaysMint(const CTransaction& coinbase, const std::vector<std::pair<CAmount, CScript>>& outs)
{
    for (const auto& [value, script] : outs) {
        CAmount paid = 0;
        for (const CTxOut& out : coinbase.vout) {
            if (out.scriptPubKey == script) paid += out.nValue;
        }
        if (paid != value) return false;
    }
    return true;
}

} // namespace bitvault

#endif // BITVAULT_MINT_H
