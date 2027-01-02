/*
 * PCG Random Number Generation for C.
 *
 * Copyright 2014-2019 Melissa O'Neill <oneill@pcg-random.org>,
 *                     and the PCG Project contributors.
 *
 * SPDX-License-Identifier: (Apache-2.0 OR MIT)
 *
 * Licensed under the Apache License, Version 2.0 (provided in
 * LICENSE-APACHE.txt and at http://www.apache.org/licenses/LICENSE-2.0)
 * or under the MIT license (provided in LICENSE-MIT.txt and at
 * http://opensource.org/licenses/MIT), at your option. This file may not
 * be copied, modified, or distributed except according to those terms.
 *
 * Distributed on an "AS IS" BASIS, WITHOUT WARRANTY OF ANY KIND, either
 * express or implied.  See your chosen license for details.
 *
 * For additional information about the PCG random number generation scheme,
 * visit http://www.pcg-random.org/.
 */

/*
 * This code is derived from the canonical C++ PCG implementation, which
 * has many additional features and is preferable if you can use C++ in
 * your project.
 *
 * Repetative C code is derived using C preprocessor metaprogramming
 * techniques.
 */

#include "pcg_variants.h"

/* Multi-step advance functions (jump-ahead, jump-back)
 *
 * The method used here is based on Brown, "Random Number Generation
 * with Arbitrary Stride,", Transactions of the American Nuclear
 * Society (Nov. 1994).  The algorithm is very similar to fast
 * exponentiation.
 *
 * Even though delta is an unsigned integer, we can pass a
 * signed integer to go backwards, it just goes "the long way round".
 *
 * Folding each active step directly into state matches
 * acc_mult * state + acc_plus for all inputs while eliminating the
 * separate 128-bit accumulators.  For any odd multiplier a, the LCG map
 * has period dividing 2^128, so jumping by delta equals jumping by
 * -delta with multiplier a^-1 mod 2^128 and increment -a^-1 * c mod 2^128.
 */

#if PCG_HAS_128BIT_OPS
/* Unique modular inverse of PCG_DEFAULT_MULTIPLIER_128 modulo 2^128:
 * PCG_DEFAULT_MULTIPLIER_128 * PCG_DEFAULT_INV_MULTIPLIER_128 == 1 (mod 2^128).
 */
#define PCG_DEFAULT_INV_MULTIPLIER_128 \
    PCG_128BIT_CONSTANT(0x07dda22b93979860ULL, 0x98abc8b0716eac8dULL)

/* Compute a^-1 mod 2^128 for odd a via Newton-Raphson Hensel lifting:
 * 4 steps in 64-bit reach mod 2^64, then 1 step in 128-bit reaches mod 2^128.
 */
static pcg128_t pcg_modinv_128(pcg128_t a)
{
    uint64_t a64 = (uint64_t)a;
    uint64_t inv64 = (3u * a64) ^ 2u;
    inv64 *= 2u - a64 * inv64;
    inv64 *= 2u - a64 * inv64;
    inv64 *= 2u - a64 * inv64;
    inv64 *= 2u - a64 * inv64;
    pcg128_t inv = (pcg128_t)inv64;
    inv *= 2u - a * inv;
    return inv;
}

static inline pcg128_t pcg_select_128(pcg128_t a, pcg128_t b, uint64_t cond_bit)
{
    uint64_t mask = -cond_bit;
    uint64_t lo = ((uint64_t)a & mask) | ((uint64_t)b & ~mask);
    uint64_t hi = ((uint64_t)(a >> 64) & mask) | ((uint64_t)(b >> 64) & ~mask);
    return (((pcg128_t)hi) << 64) | (pcg128_t)lo;
}

pcg128_t pcg_advance_lcg_128(pcg128_t state, pcg128_t delta, pcg128_t cur_mult,
                             pcg128_t cur_plus)
{
    if (delta == 0u) {
        return state;
    }
    if (delta == 1u) {
        return state * cur_mult + cur_plus;
    }
    pcg128_t neg_delta = -delta;
    if (((uint64_t)cur_mult & 1u) && (uint64_t)(neg_delta >> 64) == 0u
        && (uint64_t)neg_delta < (1ULL << 56)) {
        pcg128_t inv = (cur_mult == PCG_DEFAULT_MULTIPLIER_128)
                           ? PCG_DEFAULT_INV_MULTIPLIER_128
                           : pcg_modinv_128(cur_mult);
        cur_mult = inv;
        cur_plus = -inv * cur_plus;
        delta = neg_delta;
        if (delta == 1u) {
            return state * cur_mult + cur_plus;
        }
    }
    uint64_t d_hi = (uint64_t)(delta >> 64);
    uint64_t d_lo = (uint64_t)delta;
    if (d_hi != 0u) {
        for (int i = 0; i < 64; ++i) {
            pcg128_t next = state * cur_mult + cur_plus;
            state = pcg_select_128(next, state, d_lo & 1u);
            d_lo >>= 1;
            cur_plus += cur_mult * cur_plus;
            cur_mult *= cur_mult;
        }
        d_lo = d_hi;
    }
    for (;;) {
        pcg128_t next = state * cur_mult + cur_plus;
        state = pcg_select_128(next, state, d_lo & 1u);
        d_lo >>= 1;
        if (d_lo == 0u)
            break;
        cur_plus += cur_mult * cur_plus;
        cur_mult *= cur_mult;
    }
    return state;
}
#endif
