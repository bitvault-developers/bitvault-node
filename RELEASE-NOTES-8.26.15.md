# BitVault node v8.26.15 — bvtalgo lanes from block 50,164; block reward 3 BVT from block 52500

**Required for every node from block 50,164 (28 November 2026).** Nodes on v8.26.14 or older stop at block 50,164 with `bad-diffbits` ("incorrect proof of work") on block 50,165 and cannot follow the chain.

## What changes, and from which block

Everything below applies from **block 50,164** on mainnet. Rules for blocks 0 to 50,163 are unchanged: this build re-verified the whole live chain from block 0 with zero rejections and reached the same tip hash as the live nodes (tip at test time: block 51699).

1. **Three new proof-of-work algorithms are accepted** (version-bit codes 22, 24, 26):
   - `bvtalgo-cpu` — RandomX with BitVault-only settings (Argon2 salt `BVTALGO-CPU\x01`, key rotates every 7 days)
   - `bvtalgo-gpu` — KawPoW with BitVault-only padding words
   - `bvtalgo-asic` — standard X11 over the 80-byte header
   Each lane starts from its own initial difficulty; blocks using a lane before 50,164 are rejected (`bad-algo`).
2. **Per-algorithm difficulty spacing: 660 s → 840 s.** The ASERT2 difficulty rule targets 60 s × (number of active algorithms). With 11 algorithms that was 660 s; with 14 it is 840 s, **for every algorithm, including the existing eleven.** This is the rule an old node trips on at block 50,165 (expected `1e064f07` under the 660 s rule, actual `1e062315` under the 840 s rule).
3. **Chain-work weighting** uses the number of active algorithms (14 from block 50,164) instead of a fixed 11. Affects only which chain counts as "most work", not block validity.

4. **Block reward correction, from block 52,500.** Blocks 43,078 to 50,009 paid the published reward of 3 BVT + diversity bonus. The v8.26.15 build that went live at block 50,010 (28 November 2026) was made from an older source tree that still carried the pre-launch reward, so blocks from 50,010 on pay 3,000 BVT + bonus. This release, built from the public source, states that fact in the chain rules (3,000 BVT allowed for blocks 50,010 to 52,499) and returns to **3 BVT + bonus from block 52,500**. 90% of every block reward goes to fixed BitVault addresses; the coins those addresses received above the published rule are being burned on-chain after block 52,500, and the transaction ids will be posted at https://bitvault.club/integrate/. All coins above the rule are in BitVault's own reward addresses; no outside miner was paid from those blocks.

Halving, validator signature, address format, fees and maturity are the same as v8.26.14.

## Upgrading an existing node (keeps its data)

```
bitvault-cli stop
# replace bitvaultd and bitvault-cli with the files from this release (check SHA256SUMS)
bitvaultd -datadir=/path/to/.bitvault -daemon
```
A node that was stuck at 50,164 continues from there: the rejected header was never stored, so no `reconsiderblock` or reindex is needed. If the height does not move within 2 minutes, restart with `-reindex` (about 3 minutes for this chain), or start from an empty data folder (a full sync takes about 3 minutes).

## Files

| File | SHA256 |
|---|---|
| `bitvaultd` | `8bca62a9e6f2103a60a8356f1e7cf44461e0e38dc9fb838ac4b38caeac7f8c8a` |
| `bitvault-cli` | `9e975bbaaee5a12303d241818231b8eac4f2b30693e6e25e345e9766167b8c7f` |

Linux x86-64, built from this tag (a node built from the v8.26.14 source cannot follow the chain past block 43,076) on Ubuntu 24.04 with the steps in `BUILDING-BITVAULT.md` (the new step 3b builds the RandomX-BVT library). Verify: `sha256sum -c SHA256SUMS`.

## Network

- P2P port `29433` · seeds `seed.bitvault.club`, `dnsseed.bitvault.club` · direct peer `169.58.105.249:29433`
- Integration guide: https://bitvault.club/integrate/
- Mining through BVT Pool: ports 3350 (bvtalgo-asic), 3360 (bvtalgo-cpu), 3370 (bvtalgo-gpu) on the pool host, plus the existing algorithm ports.
