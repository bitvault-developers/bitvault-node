# BitVault node v8.26.16 — each algorithm gets its own difficulty (activates 11 December 2026)

**Every node must run v8.26.16 before activation.** Activation is the first block that meets BOTH conditions:

- block height **60,000 or higher**, AND
- the parent block's **median time past at or after 11 December 2026 12:00:00 UTC** (UNIX time `1796990400`).

The median time past is the middle timestamp of the last 11 blocks. It comes from the blocks, not from any computer's clock, so every node switches at the same block. A node still on v8.26.15 at that point stops following the chain: it rejects the first block whose difficulty follows the new rule (`bad-diffbits`).

## What changes at activation

1. **Each algorithm has its own difficulty.** Until now the difficulty code read every block below height 145,000 as "scrypt" (a leftover from the code BitVault is built on). Because of that, all classic algorithms except scrypt shared one difficulty taken from the last block, scrypt was timed against the whole chain, and the three bvtalgo lanes never moved from their starting difficulty. From activation, each algorithm looks up its own previous blocks by the algorithm written in the block version, the same field proof-of-work checking already uses. Each algorithm targets one block per 60 s × active algorithms. That is 840 s with 14 algorithms, so 60 s overall when all algorithms are mined.
2. **An idle algorithm gets easier.** If an algorithm has had no block for more than 1 hour, its difficulty halves; after that it halves again for every further 30 minutes. It never gets easier than that algorithm's starting difficulty. The clock used is the new block's own timestamp, so a chain can no longer get stuck because miners left: on 30 November 2026 the difficulty depended only on past blocks and never came down.
3. **Blocks may be at most 10 minutes ahead of a node's clock** (previously 2 hours). This limits how much a timestamp can push rule 2. **Keep your server clock correct (NTP).** A node whose clock is more than 10 minutes slow will refuse new blocks until its clock is fixed.

Rules for every block before activation are unchanged. This build re-verified the whole live chain from block 0 with zero rejections and reached the same tip hash as the live nodes (tip at test time: block 57,440).

**Nothing changes for coins.** No balance, address or transaction output is touched, and the block reward, halving, validator signature, fees and maturity stay as in v8.26.15. Block rewards still use the same algorithm accounting as before.

## What operators should know

- **Block times.** Each algorithm aims for one block every 14 minutes. If only one algorithm is mined, blocks come about every 14 minutes. When many algorithms are mined, blocks come about every 60 seconds. Algorithms that have not been mined for days start easy at activation, and each tightens to its fair difficulty within roughly 60 blocks.
- **Pools.** The difficulty of an idle algorithm now changes with time. `getblocktemplate` always returns `bits` that match its `curtime`. A pool should send miners a new job whenever the template's `bits` change, not only on a new block. Otherwise its miners keep working on the harder difficulty while the algorithm eases.
- **New in `getmininginfo`:**
  - `next_work`: the exact `bits` and difficulty the next block of each algorithm must meet, computed the way the node checks it.
  - `bvt_v16`: the activation height, the activation time, and whether the next block follows the new rules.
- **Logging.** The per-block difficulty log lines moved to the `validation` debug category (`-debug=validation`).
- **Test-network switches (regtest only):** `-bvtv16height`, `-bvtv16time`, `-bvtrealpow`.

## Tests in this release

- **Unit tests** (`src/test/bvt_v16_tests.cpp`):
  - activation at exactly the first block meeting both conditions;
  - no change before activation;
  - one algorithm mining 300 blocks fast leaves every other algorithm's difficulty unchanged;
  - idle easing at 1 h and then every 30 minutes, never easier than the starting difficulty;
  - bvtalgo lanes follow their own blocks;
  - the 10-minute future limit.
- **Two-node regtest test** (`contrib/bvtalgo/rt-v16.py`): both nodes switch at the same block; per-algorithm difficulty; idle easing with a block accepted at the eased difficulty; the 10-minute limit refuses a block 11 minutes ahead after activation but not before.
- **Full replay** of the live mainnet chain from block 0: zero rejections, same tip hash (block 57,440).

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
