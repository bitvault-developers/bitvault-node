// ethash: C/C++ implementation of Ethash, the Ethereum Proof of Work algorithm.
// Copyright 2018-2019 Pawel Bylica.
// Licensed under the Apache License, Version 2.0.

#pragma once

#include <crypto/bvtkawpow/include/ethash/keccak.h>
#include <crypto/bvtkawpow/include/ethash/hash_types.hpp>

namespace bvtkp
{
inline hash256 keccak256(const uint8_t* data, size_t size) noexcept
{
    return bvtkp_keccak256(data, size);
}

inline hash256 keccak256(const hash256& input) noexcept
{
    return bvtkp_keccak256_32(input.bytes);
}

inline hash512 keccak512(const uint8_t* data, size_t size) noexcept
{
    return bvtkp_keccak512(data, size);
}

inline hash512 keccak512(const hash512& input) noexcept
{
    return bvtkp_keccak512_64(input.bytes);
}

static constexpr auto keccak256_32 = bvtkp_keccak256_32;
static constexpr auto keccak512_64 = bvtkp_keccak512_64;

}  // namespace bvtkp
