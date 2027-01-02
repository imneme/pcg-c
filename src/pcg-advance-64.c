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
 * Because powers of the same affine map commute, folding each active
 * step directly into state matches acc_mult * state + acc_plus for all
 * inputs without maintaining separate accumulators.  For any odd
 * multiplier a, the LCG map has period dividing 2^64, so jumping by
 * delta equals jumping by -delta with multiplier a^-1 mod 2^64 and
 * increment -a^-1 * c mod 2^64.
 */

/* Unique modular inverse of PCG_DEFAULT_MULTIPLIER_64 modulo 2^64:
 * 6364136223846793005 * 13877824140714322085 == 1 (mod 2^64).
 */
#define PCG_DEFAULT_INV_MULTIPLIER_64 13877824140714322085ULL

/* Compute a^-1 mod 2^64 for odd a via Newton-Raphson Hensel lifting:
 * (3 * a) ^ 2 is exact mod 2^5; 4 steps lift 5 -> 10 -> 20 -> 40 -> 64 bits.
 */
static uint64_t pcg_modinv_64(uint64_t a)
{
    uint64_t inv = (3u * a) ^ 2u;
    inv *= 2u - a * inv;
    inv *= 2u - a * inv;
    inv *= 2u - a * inv;
    inv *= 2u - a * inv;
    return inv;
}

uint64_t pcg_advance_lcg_64(uint64_t state, uint64_t delta, uint64_t cur_mult,
                            uint64_t cur_plus)
{
    if (delta == 0u) {
        return state;
    }
    if (delta == 1u) {
        return state * cur_mult + cur_plus;
    }
    uint64_t neg_delta = -delta;
    if ((cur_mult & 1u) && neg_delta < (1ULL << 56)) {
        uint64_t inv = (cur_mult == PCG_DEFAULT_MULTIPLIER_64)
                           ? PCG_DEFAULT_INV_MULTIPLIER_64
                           : pcg_modinv_64(cur_mult);
        cur_mult = inv;
        cur_plus = -inv * cur_plus;
        delta = neg_delta;
        if (delta == 1u) {
            return state * cur_mult + cur_plus;
        }
    }
    for (;;) {
        uint64_t next = state * cur_mult + cur_plus;
        uint64_t mask = -(delta & 1u);
        state ^= (next ^ state) & mask;
        delta >>= 1;
        if (delta == 0u)
            break;
        cur_plus = (cur_mult + 1u) * cur_plus;
        cur_mult *= cur_mult;
    }
    return state;
}
