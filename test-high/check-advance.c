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

/* Regression tests for pcg_advance_lcg_64 and pcg_advance_lcg_128 across
 * forward, backward, zero, unit, boundary, default/custom odd, and even
 * multiplier cases.
 */

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "pcg_variants.h"

static uint64_t ref_advance_lcg_64(uint64_t state, uint64_t delta,
                                   uint64_t cur_mult, uint64_t cur_plus)
{
    uint64_t acc_mult = 1u;
    uint64_t acc_plus = 0u;
    while (delta > 0u) {
        if (delta & 1u) {
            acc_mult *= cur_mult;
            acc_plus = acc_plus * cur_mult + cur_plus;
        }
        cur_plus = (cur_mult + 1u) * cur_plus;
        cur_mult *= cur_mult;
        delta /= 2u;
    }
    return acc_mult * state + acc_plus;
}

static void check_64(void)
{
    static const uint64_t deltas[] = {
        0ULL,
        1ULL,
        2ULL,
        3ULL,
        4ULL,
        6ULL,
        15ULL,
        16ULL,
        1000ULL,
        (1ULL << 56) - 1ULL,
        (1ULL << 56),
        (1ULL << 56) + 1ULL,
        0x7fffffffffffffffULL,
        0x8000000000000000ULL,
        0x8000000000000001ULL,
        (uint64_t)-(1ULL << 56) - 1ULL,
        (uint64_t)-(1ULL << 56),
        (uint64_t)-(1ULL << 56) + 1ULL,
        (uint64_t)-1000,
        (uint64_t)-6,
        (uint64_t)-2,
        (uint64_t)-1
    };
    static const uint64_t mults[] = {
        PCG_DEFAULT_MULTIPLIER_64,
        1ULL,
        3ULL,
        5ULL,
        0x123456789abcdef1ULL,
        0xffffffffffffffffULL,
        0ULL,
        2ULL,
        4ULL,
        0x123456789abcdef0ULL
    };
    static const uint64_t incs[] = {
        PCG_DEFAULT_INCREMENT_64,
        0ULL,
        1ULL,
        2ULL,
        0xffffffffffffffffULL
    };

    for (size_t di = 0; di < sizeof(deltas) / sizeof(deltas[0]); ++di) {
        for (size_t mi = 0; mi < sizeof(mults) / sizeof(mults[0]); ++mi) {
            for (size_t pi = 0; pi < sizeof(incs) / sizeof(incs[0]); ++pi) {
                uint64_t st = 0x853c49e6748fea9bULL
                              ^ ((uint64_t)di * 0x10001ULL + (uint64_t)mi * 17ULL + pi);
                uint64_t got = pcg_advance_lcg_64(st, deltas[di], mults[mi], incs[pi]);
                uint64_t exp = ref_advance_lcg_64(st, deltas[di], mults[mi], incs[pi]);
                if (got != exp) {
                    fprintf(stderr,
                            "pcg_advance_lcg_64 mismatch: d=%" PRIx64 " m=%" PRIx64
                            " p=%" PRIx64 " got=%" PRIx64 " exp=%" PRIx64 "\n",
                            deltas[di], mults[mi], incs[pi], got, exp);
                    exit(1);
                }
                if (mults[mi] & 1u) {
                    uint64_t back = pcg_advance_lcg_64(got, -deltas[di], mults[mi], incs[pi]);
                    if (back != st) {
                        fprintf(stderr,
                                "pcg_advance_lcg_64 roundtrip mismatch: d=%" PRIx64
                                " m=%" PRIx64 "\n",
                                deltas[di], mults[mi]);
                        exit(1);
                    }
                }
            }
        }
    }

    /* Verify small forward steps directly against iterative stepping. */
    uint64_t cur = 0x4d595df4d0f33173ULL;
    for (uint64_t k = 0; k <= 32u; ++k) {
        uint64_t got = pcg_advance_lcg_64(0x4d595df4d0f33173ULL, k,
                                          PCG_DEFAULT_MULTIPLIER_64,
                                          PCG_DEFAULT_INCREMENT_64);
        if (got != cur) {
            fprintf(stderr, "pcg_advance_lcg_64 step mismatch at k=%" PRIu64 "\n", k);
            exit(1);
        }
        cur = cur * PCG_DEFAULT_MULTIPLIER_64 + PCG_DEFAULT_INCREMENT_64;
    }
}

#if PCG_HAS_128BIT_OPS
static pcg128_t ref_advance_lcg_128(pcg128_t state, pcg128_t delta,
                                    pcg128_t cur_mult, pcg128_t cur_plus)
{
    pcg128_t acc_mult = 1u;
    pcg128_t acc_plus = 0u;
    while (delta > 0u) {
        if (delta & 1u) {
            acc_mult *= cur_mult;
            acc_plus = acc_plus * cur_mult + cur_plus;
        }
        cur_plus = (cur_mult + 1u) * cur_plus;
        cur_mult *= cur_mult;
        delta /= 2u;
    }
    return acc_mult * state + acc_plus;
}

static void check_128(void)
{
    const pcg128_t deltas[] = {
        0u,
        1u,
        2u,
        3u,
        6u,
        1000u,
        PCG_128BIT_CONSTANT(0ULL, (1ULL << 56) - 1ULL),
        PCG_128BIT_CONSTANT(0ULL, (1ULL << 56)),
        PCG_128BIT_CONSTANT(0ULL, 0xffffffffffffffffULL),
        PCG_128BIT_CONSTANT(1ULL, 0ULL),
        PCG_128BIT_CONSTANT(1ULL, 1ULL),
        PCG_128BIT_CONSTANT(0x7fffffffffffffffULL, 0xffffffffffffffffULL),
        PCG_128BIT_CONSTANT(0x8000000000000000ULL, 0ULL),
        PCG_128BIT_CONSTANT(0x8000000000000000ULL, 1ULL),
        (pcg128_t)0 - PCG_128BIT_CONSTANT(0ULL, (1ULL << 56) + 1ULL),
        (pcg128_t)0 - PCG_128BIT_CONSTANT(0ULL, (1ULL << 56)),
        (pcg128_t)0 - PCG_128BIT_CONSTANT(0ULL, (1ULL << 56) - 1ULL),
        (pcg128_t)0 - 1000u,
        (pcg128_t)0 - 6u,
        (pcg128_t)0 - 2u,
        (pcg128_t)0 - 1u
    };
    const pcg128_t mults[] = {
        PCG_DEFAULT_MULTIPLIER_128,
        1u,
        3u,
        PCG_128BIT_CONSTANT(0x1122334455667788ULL, 0x99aabbccddeeff01ULL),
        PCG_128BIT_CONSTANT(0xffffffffffffffffULL, 0xffffffffffffffffULL),
        0u,
        2u,
        PCG_128BIT_CONSTANT(0x1122334455667788ULL, 0x99aabbccddeeff00ULL)
    };
    const pcg128_t incs[] = {
        PCG_DEFAULT_INCREMENT_128,
        0u,
        1u,
        2u,
        PCG_128BIT_CONSTANT(0xffffffffffffffffULL, 0xffffffffffffffffULL)
    };

    for (size_t di = 0; di < sizeof(deltas) / sizeof(deltas[0]); ++di) {
        for (size_t mi = 0; mi < sizeof(mults) / sizeof(mults[0]); ++mi) {
            for (size_t pi = 0; pi < sizeof(incs) / sizeof(incs[0]); ++pi) {
                uint64_t st_hi = 0x979c9a98d8462005ULL ^ (uint64_t)di;
                uint64_t st_lo = 0x7d3e9cb6cfe0549bULL ^ ((uint64_t)mi * 31ULL + pi);
                pcg128_t st = PCG_128BIT_CONSTANT(st_hi, st_lo);
                pcg128_t got = pcg_advance_lcg_128(st, deltas[di], mults[mi], incs[pi]);
                pcg128_t exp = ref_advance_lcg_128(st, deltas[di], mults[mi], incs[pi]);
                if (got != exp) {
                    fprintf(stderr,
                            "pcg_advance_lcg_128 mismatch at di=%zu mi=%zu pi=%zu\n",
                            di, mi, pi);
                    exit(1);
                }
                if ((uint64_t)mults[mi] & 1u) {
                    pcg128_t back = pcg_advance_lcg_128(got, -deltas[di], mults[mi], incs[pi]);
                    if (back != st) {
                        fprintf(stderr,
                                "pcg_advance_lcg_128 roundtrip mismatch at di=%zu mi=%zu\n",
                                di, mi);
                        exit(1);
                    }
                }
            }
        }
    }

    pcg128_t init = PCG_128BIT_CONSTANT(0xb8dc10e158a92392ULL, 0x98046df007ec0a53ULL);
    pcg128_t cur = init;
    for (uint64_t k = 0; k <= 32u; ++k) {
        pcg128_t got = pcg_advance_lcg_128(init, (pcg128_t)k,
                                           PCG_DEFAULT_MULTIPLIER_128,
                                           PCG_DEFAULT_INCREMENT_128);
        if (got != cur) {
            fprintf(stderr, "pcg_advance_lcg_128 step mismatch at k=%" PRIu64 "\n", k);
            exit(1);
        }
        cur = cur * PCG_DEFAULT_MULTIPLIER_128 + PCG_DEFAULT_INCREMENT_128;
    }
}
#endif

int main(void)
{
    check_64();
#if PCG_HAS_128BIT_OPS
    check_128();
#endif
    return 0;
}
