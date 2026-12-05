// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The BitVault Core developers
// Copyright (c) 2014-2025 The BitVault Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#ifndef BITVAULT_POW_H
#define BITVAULT_POW_H

#include <consensus/params.h>

#include <stdint.h>

class CBlockHeader;
class CBlockIndex;
class uint256;

unsigned int InitialDifficulty(const Consensus::Params& params, int algo);
unsigned int GetNextWorkRequired(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&, int algo);
unsigned int GetNextWorkRequiredv1(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&, int algo);
unsigned int GetNextWorkRequiredv2(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&, int algo);
unsigned int GetNextWorkRequiredv3(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&, int algo);
unsigned int GetNextWorkRequiredv4(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&, int algo);
unsigned int CalculateNextWorkRequired(const CBlockIndex* pindexLast, int64_t nFirstBlockTime, const Consensus::Params&);

/** BVT_V16 (8.26.16): per-algorithm difficulty. True when the block after pindexPrev follows the 8.26.16 rules:
 *  its height is at least BvtV16Height AND pindexPrev's median time past has reached BvtV16Time.
 *  Both only grow along a chain, so once active it stays active. Never uses the local clock. */
bool BvtV16Active(const CBlockIndex* pindexPrev, const Consensus::Params& params);
/** BVT_MINT (8.27.0): true only for the one block after pindexPrev that carries the 1 billion fork: its height is at
 *  least BvtMintHeight, pindexPrev's median time past has reached BvtMintTime, and no earlier block qualified
 *  (median time past never goes down, so this is the first crossing and can happen once per chain). */
bool BvtMintBlock(const CBlockIndex* pindexPrev, const Consensus::Params& params);
/** BVT_V16: a block may be at most 10 minutes ahead of the node's clock once 8.26.16 is active (2 hours before). */
static constexpr int64_t BVT_V16_MAX_FUTURE_BLOCK_TIME = 10 * 60;
int64_t BvtMaxFutureBlockTime(const CBlockIndex* pindexPrev, const Consensus::Params& params);

/** Check whether a block hash satisfies the proof-of-work requirement specified by nBits */
bool CheckProofOfWork(uint256 hash, unsigned int nBits, const Consensus::Params&);
const CBlockIndex* GetLastBlockIndexForAlgo(const CBlockIndex* pindex, const Consensus::Params&, int algo);
const CBlockIndex* GetLastBlockIndexForAlgoFast(const CBlockIndex* pindex, const Consensus::Params&, int algo);
uint256 GetPoWAlgoHash(const CBlockHeader& block);

/**
 * Return false if the proof-of-work requirement specified by new_nbits at a
 * given height is not possible, given the proof-of-work on the prior block as
 * specified by old_nbits.
 *
 * This function only checks that the new value is within a factor of 4 of the
 * old value for blocks at the difficulty adjustment interval, and otherwise
 * requires the values to be the same.
 *
 * Always returns true on networks where min difficulty blocks are allowed,
 * such as regtest/testnet.
 */
bool PermittedDifficultyTransition(const Consensus::Params& params, int64_t height, uint32_t old_nbits, uint32_t new_nbits);

#endif // BITVAULT_POW_H
unsigned int GetNextWorkRequiredV5_ASERT(const CBlockIndex* pindexLast, const Consensus::Params& params, int algo);
