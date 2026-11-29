// ethash: C/C++ implementation of Ethash, the Ethereum Proof of Work algorithm.
// Copyright 2018-2019 Pawel Bylica.
// Licensed under the Apache License, Version 2.0.

#pragma once

#include <crypto/bvtkawpow/include/ethash/hash_types.h>

namespace bvtkp
{
using hash256 = bvtkp_hash256;
using hash512 = bvtkp_hash512;
using hash1024 = bvtkp_hash1024;
using hash2048 = bvtkp_hash2048;
}  // namespace bvtkp
