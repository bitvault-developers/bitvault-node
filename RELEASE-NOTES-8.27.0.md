# BitVault node v8.27.0 — the one-time 1 billion fork (14 December 2026), includes the 11 December difficulty fix

**Every node must run v8.27.0 before 11 December 2026 12:00 UTC.** v8.27.0 contains the v8.26.16 difficulty fix unchanged, so a node can go straight from v8.26.15 to v8.27.0 — one upgrade covers both changes:

| Change | Activates at the first block that meets BOTH conditions | A node without it |
|---|---|---|
| Per-algorithm difficulty (from v8.26.16) | height **60,000+** AND parent median time past **≥ 11 Dec 2026 12:00:00 UTC** (`1796990400`) | v8.26.15 and older stop there (`bad-diffbits`) |
| **The 1 billion fork** (new) | height **66,000+** AND parent median time past **≥ 14 Dec 2026 12:00:00 UTC** (`1797249600`) | v8.26.16 and older stop there (`bad-cb-amount`) |

The median time past is the middle timestamp of the last 11 blocks. It comes from the blocks, not from any computer's clock, so every node switches at the same block.

## What the 1 billion fork does

In **exactly one block** — the first block meeting both conditions above — the coinbase also pays **52 new outputs** to fixed cold-wallet addresses (listed below), so that the **total coin supply right after that block is exactly 1,000,000,000 BVT**:

- **25 partner wallets: 10,000,000 BVT each** (250,000,000 BVT);
- **founder wallet: 120,000,000 BVT**;
- **team wallet: 130,000,000 BVT**;
- **25 market wallets** share what is left: 1,000,000,000 − the supply just before the fork block − 500,000,000 − the fork block's own new coins. They get equal amounts; the few leftover satoshis go to the first market wallet. With today's supply (about 191.5 million BVT) each market wallet gets about 12.3 million BVT.

"The supply just before the fork block" is each node's own count of every unspent coin after the parent block — the same number `bitvault-cli gettxoutsetinfo` reports as `total_amount`. Every node counts it itself, so no number has to be trusted.

**Add-only.** No existing balance, address or transaction output is changed, moved or removed. Every block other than the fork block validates exactly as in v8.26.16: the block reward (3 BVT + bonus per block), halving, validator signature, fees and maturity are unchanged, and mining continues after the fork. The new coins, like any coinbase output, can be spent after 100 confirmations.

**Check it yourself after the fork:** `bitvault-cli gettxoutsetinfo` right after the fork block shows `total_amount` = `1000000000.00000000`. Each later block adds only its normal block reward.

## The 52 fork addresses

These are fresh cold wallets created offline on 5 December 2026, one 12-word seed each (BIP84 path m/84'/0'/0'/0/0). Their keys have never been on a server.

| # | Wallet | Amount (BVT) | Address |
|---|---|---|---|
| 1 | BVTWallet Partner | 10,000,000 | `bv1qazdywhd3ulm7aga7rvt2g7lvp4fapvh6xp2hes` |
| 2 | BVTPool Partner | 10,000,000 | `bv1qxmdwpnzq6hkrdc95kpqp026ugg9z88e8z7pwx9` |
| 3 | BVTEx Partner | 10,000,000 | `bv1qrmj4mme5m305cnx2yeczndle62tqhcum3m2lzd` |
| 4 | BVTMiner Partner | 10,000,000 | `bv1qs37lefwmn6f2kjeucxah7cl5t426mlq3asls6k` |
| 5 | BVTHouse Partner | 10,000,000 | `bv1qdrzwdvnmzzq9gfc8eecx5gz5wpt7yvfelafudv` |
| 6 | HelloBVT Partner | 10,000,000 | `bv1qkt39dne0v30ctu0eqfwjk8vh597xde3mmsrgyt` |
| 7 | WhatsBVT Partner | 10,000,000 | `bv1qhyyveher09a68gtzx6yymk57ldjyym8afgdzan` |
| 8 | BVTNFT Partner | 10,000,000 | `bv1qvgskzv5x0c7d9gwekqm7psg77028txmmpy2gzf` |
| 9 | BVTBank Partner | 10,000,000 | `bv1qvrhhzu3f87xxwhzx064s7vecznmy033u0kjm64` |
| 10 | BVTCommunity Partner | 10,000,000 | `bv1qfgu24d33tdvxnky44e8f7hjsyhw4f9lyxdrc03` |
| 11 | BVTStudio Partner | 10,000,000 | `bv1qxc9ssegz7fat0suuuzg43mnguw8kysxac9fq0k` |
| 12 | BVTArbitrage Partner | 10,000,000 | `bv1qtvht44t2qwf687cgu7htcxnjew54kma7naju6z` |
| 13 | BVTCard Partner | 10,000,000 | `bv1ql4k0caydj3gh6794yqmpjk0lcc7ujxxqkjxxft` |
| 14 | BVTPlay Partner | 10,000,000 | `bv1qxwrkpvmacjxscgeltwwggymnh5gfmt23et7xun` |
| 15 | BVTLearn Partner | 10,000,000 | `bv1qd5p8l77g3dygcr699vctu3grffeln47cghh9lm` |
| 16 | BVT Browser Partner | 10,000,000 | `bv1qn48fuyevpst886kmk3utpea4aweyvf99w6jkcj` |
| 17 | BVT Trader Partner | 10,000,000 | `bv1qry88quqtkfpmexk5vk5vde8avjwsce695c8t0a` |
| 18 | BVT Defend Partner | 10,000,000 | `bv1qv76e2yk9f7pacd8qkhfrygp99m6zpl0ydx7t7s` |
| 19 | BVT Events Partner | 10,000,000 | `bv1q0vpa02jarpw8sl2hwjuu35alj7vsh7wzma9rw5` |
| 20 | BVT KAREN Partner | 10,000,000 | `bv1qqj42seyc0d2lqzmw65938mked80zas7nfukff4` |
| 21 | BVTSocial Partner | 10,000,000 | `bv1qwrd054zulf5feh74kue2vts38hgn2x0nef7ltm` |
| 22 | BVT World Partner | 10,000,000 | `bv1q0q7ttzt58npt472zslw0r6p2eq3wsqdcx8w3n5` |
| 23 | BVTBot Partner | 10,000,000 | `bv1qvg86nk9v4y470j4kxhjapwe27p9047htyx5zk8` |
| 24 | BVT Authentication Partner | 10,000,000 | `bv1qcahjfpgq7gdhv3xkcst44lyprg89lxwp78k0gh` |
| 25 | BVT Recover Partner | 10,000,000 | `bv1qtyx93hggyzdpgavsm576yywm0ugfqlp2wkm3yh` |
| 26 | BVTWallet Market | market share (see above) | `bv1qdw06nw32lfjgjmnvt627v5u77g3sxg0j2gteg9` |
| 27 | BVTPool Market | market share (see above) | `bv1qzcxvzj3q09lzuxhmcm4enf6gv9av0y0xh24sfm` |
| 28 | BVTEx Market | market share (see above) | `bv1qhluylr5j65jwzjcvkhm73tze4akumyr4a2ancs` |
| 29 | BVTMiner Market | market share (see above) | `bv1qrh58v4ypy53qs4eygs4a3g4x5990f4vfcz9lj4` |
| 30 | BVTHouse Market | market share (see above) | `bv1qp0l6470kxsju6mkp2cugdg6zq75yrjw0ftqlzx` |
| 31 | HelloBVT Market | market share (see above) | `bv1qqpaxqf6y9h5f508lltnvqf0wrq087hty924asq` |
| 32 | WhatsBVT Market | market share (see above) | `bv1qqfpzhjs6ceenafy5dwyy7h6aucqhj6lv3tf0hk` |
| 33 | BVTNFT Market | market share (see above) | `bv1qjg83ag7tyksn4l2xx9tj7qyf3a5e7uj6azem6k` |
| 34 | BVTBank Market | market share (see above) | `bv1q8s9rhdlkthqw2axasytzk2a3au63d5nxfsfumw` |
| 35 | BVTCommunity Market | market share (see above) | `bv1q6vvr0zypfv65sa7a9n6hw8ym93dvws0hq46ysx` |
| 36 | BVTStudio Market | market share (see above) | `bv1q9q5l8e93tvt7zj9zm6azmk8nvjq9qsewesyced` |
| 37 | BVTArbitrage Market | market share (see above) | `bv1q6wkha00nrs9952dpd7x69u0n6zyukatfqd80k9` |
| 38 | BVTCard Market | market share (see above) | `bv1qz6269eq5ya78vrzw7uc8mk0phwksezuqtxp7vn` |
| 39 | BVTPlay Market | market share (see above) | `bv1qcpcdpqf9dswlryednfh6ywm536j62wne7huzn4` |
| 40 | BVTLearn Market | market share (see above) | `bv1qwn0xj8ej5nurwhsxp2stpvcy0ll52kq54ygrty` |
| 41 | BVT Browser Market | market share (see above) | `bv1ql9mfpeuw2xvkjkvqvlc2p5h3wxrzsfp859524r` |
| 42 | BVT Trader Market | market share (see above) | `bv1qn08u8z4uyl6y5p0rl9ewjtdhw5grdzcj2xhzgr` |
| 43 | BVT Defend Market | market share (see above) | `bv1q05ysa7lsd7yxldl587ttc7fxvrxjerm0a5vy93` |
| 44 | BVT Events Market | market share (see above) | `bv1quthxtjpc9eaz6vpash5cupk7jq8pq4gfy0kpe4` |
| 45 | BVT KAREN Market | market share (see above) | `bv1qzcg5h4qyjx5t4k29gngfuxgxj5t2t8zdlq7euy` |
| 46 | BVTSocial Market | market share (see above) | `bv1qq7slzrwg3w0y2sfa0pgrw2rttzprenlykj20ns` |
| 47 | BVT World Market | market share (see above) | `bv1qht78r2wgjmdexe2n6dvttkvy503wzw36e20z5l` |
| 48 | BVTBot Market | market share (see above) | `bv1q0ldhzgrzvnrujalp29kt6e7c4pe9z6m6tp45c3` |
| 49 | BVT Authentication Market | market share (see above) | `bv1q252c450usadghhwwtq79walj0m8adn5hx7jtej` |
| 50 | BVT Recover Market | market share (see above) | `bv1q0v9wzhve6ukgkynsgxmgqsu3cul7akulgshsxq` |
| 51 | Founder | 120,000,000 | `bv1qt4qpdja4zkahd0xeuvfnceydyqknnz8vzcdcha` |
| 52 | Team | 130,000,000 | `bv1qlhh7yc68w9uh5kd33qh0wpd8a2j8z3hs3xspj7` |

## What operators should know

- **Upgrade before 11 December 2026 12:00 UTC.** Nodes on v8.26.16 also need v8.27.0 before 14 December 2026 12:00 UTC.
- **Pools.** On the fork block, `getblocktemplate` adds `bvt_mint_outputs`: the outputs (script and amount in satoshis) its coinbase must also pay. Blocks built by the node itself (`generatetoaddress`, `getblocktemplate` coinbase) already include them. A pool that builds its own coinbase must add them exactly, or pause for that one block.
- **New in `getmininginfo`:** `bvt_mint` — the fork height, the fork time, and `next_block_is_fork`.
- **New file** `bvtmint.dat` in the data folder: the supply count used for the fork block, kept so the node can re-check that block later without counting again.
- **Exchanges:** you may pause BVT deposits and withdrawals from about 1 hour before to 1 hour after 14 December 2026 12:00 UTC. Existing deposit addresses and balances are not affected.
- **Test-network switches (regtest only):** `-bvtmintheight`, `-bvtminttime` (plus the v8.26.16 ones).

## Tests in this release

- **Unit tests** (`src/test/bvt_mint_tests.cpp`): the 52 wallets are 52 different addresses; the total lands on exactly 1,000,000,000 BVT for many supply values; impossible numbers are refused; the coinbase must pay each wallet exactly (one satoshi short, an extra payment or a missing wallet is refused); the block's net new coins are counted the same with or without the fork outputs; exactly one block qualifies, whether the height or the time comes last. The v8.26.16 tests (`bvt_v16_tests`) still pass.
- **Three-node regtest test** (`contrib/bvtalgo/rt-mint.py`): the fork happens in the expected block; right after it `gettxoutsetinfo` shows exactly 1,000,000,000 BVT on both new nodes; the 52 amounts are right; a fork-height block without the outputs is refused (`bad-cb-mint`); a node without the fork refuses the fork block (`bad-cb-amount`); 20 later blocks add only normal rewards; undoing and redoing the fork block lands on exactly 1,000,000,000 BVT again; a restart with deep block checks works. The v8.26.16 regtest test (`rt-v16.py`) still passes.
- **Full replay** of the live mainnet chain from block 0 with this build: zero rejections, same tip hash (block 61134).

## Upgrading an existing node (keeps its data)

```
bitvault-cli stop
# replace bitvaultd and bitvault-cli with the files from this release (check SHA256SUMS)
bitvaultd -datadir=/path/to/.bitvault -daemon
```

No reindex is needed.

## Network

- P2P port `29433` · seeds `seed.bitvault.club`, `dnsseed.bitvault.club` · direct peer `169.58.105.249:29433`
- Integration guide: https://bitvault.club/integrate/
