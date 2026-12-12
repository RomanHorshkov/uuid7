/**
 * @file uuid7_test.h
 * @brief Test-only hooks for uuid7 (present only under UUID7_TESTING).
 *
 * Shared declarations for the deterministic-clock and RNG-fault-injection hooks
 * so the implementation and the test binaries agree on the prototypes — without
 * these, the definitions in uuid7.c draw -Wmissing-prototypes.
 *
 * @author  Roman Horshkov <https://github.com/RomanHorshkov>
 * @date    july 2026
 *
 * @ingroup uuid7_cmp_hooks
 * @satisfies UUID7-SRS-064
 */
#ifndef UUID7_TEST_H
#define UUID7_TEST_H

#ifdef UUID7_TESTING

/*****************************************************************************************************************************************
 * INCLUDES
 *****************************************************************************************************************************************
 */

#    include <stdint.h>

#    ifdef __cplusplus
extern "C"
{
#    endif

/*****************************************************************************************************************************************
 * PUBLIC FUNCTIONS TYPEDEFS
 *****************************************************************************************************************************************
 */

/** @brief Deterministic clock hook: the ms reading the library takes instead of a system clock. @ingroup uuid7_cmp_hooks */
typedef uint64_t (*uuid7_time_fn_t)(void);

/*****************************************************************************************************************************************
 * PUBLIC FUNCTIONS DECLARATIONS
 *****************************************************************************************************************************************
 */

/** @brief Install (or clear, with NULL) the test clock. @param fn the clock, or NULL. @return 0. @ingroup uuid7_cmp_hooks */
int uuid7_test_set_time_fn(uuid7_time_fn_t fn);

/**
 * @brief Install (or clear, with NULL) the test monotonic clock: the elapsed-time reading taken instead of CLOCK_MONOTONIC.
 * @param fn the clock, or NULL.
 * @return 0.
 * @ingroup uuid7_cmp_hooks
 */
int uuid7_test_set_mono_fn(uuid7_time_fn_t fn);

/**
 * @brief Park the reservation state at (@p ms, @p seq) directly: no bound, no floor, the reference left as it is.
 *
 * For the tests of the run-ahead bound, which need the logical clock far ahead of the wall clock without the floor's own effects.
 *
 * @param ms the logical millisecond.
 * @param seq the last reserved sequence of that millisecond (0..4095).
 * @return 0.
 * @ingroup uuid7_cmp_hooks
 */
int uuid7_test_set_state(uint64_t ms, uint16_t seq);

/**
 * @brief Force the built-in default RNG to fail (enable != 0) or succeed.
 * @param enable non-zero to fail.
 * @return 0.
 * @ingroup uuid7_cmp_hooks
 */
int uuid7_test_set_default_rng_fail(int enable);

/** @brief Reset generator state + all test hooks to first-run defaults (a simulated process restart). @ingroup uuid7_cmp_hooks */
void uuid7_test_reset_state(void);

#    ifdef __cplusplus
}
#    endif

#endif /* UUID7_TESTING */
#endif /* UUID7_TEST_H */
