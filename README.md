UUID7 — Compact C implementation of UUIDv7 ==========================================

[![Quality](https://github.com/RomanHorshkov/UUID7/actions/workflows/quality.yml/badge.svg)](https://github.com/RomanHorshkov/UUID7/actions/workflows/quality.yml)
[![Security](https://github.com/RomanHorshkov/UUID7/actions/workflows/security.yml/badge.svg)](https://github.com/RomanHorshkov/UUID7/actions/workflows/security.yml)
[![Release](https://github.com/RomanHorshkov/UUID7/actions/workflows/release.yml/badge.svg)](https://github.com/RomanHorshkov/UUID7/actions/workflows/release.yml)
![Coverage](.github/badges/coverage.svg)
[![Latest Tag](https://img.shields.io/github/v/tag/RomanHorshkov/UUID7?sort=semver)](https://github.com/RomanHorshkov/UUID7/tags)
[![Stress Suite](https://img.shields.io/badge/stress-single--thread%20%2B%20multi--thread-0a7a3e)](tests/stress/)
[![License](https://img.shields.io/github/license/RomanHorshkov/UUID7)](LICENSE)

Built on: CODE CODE-1 (C coding rules), checked by ./utils/kyr_code_style.sh

Overview

This repository contains a small, standalone C implementation of UUIDv7 (time-ordered UUIDs). It builds both static and shared libraries and ships a heavy integration test suite with coverage reports.

Why UUIDv7?

- UUIDv7 is a time-ordered UUID format that is sortable by creation time.
- It preserves uniqueness while improving index locality compared to purely random UUIDs.

Project layout

- `app/uuid7.h` — Public header for the library.
- `app/uuid7.c` — UUIDv7 generator implementation.
- `utils/` — kyr-build's wrappers and `uuid7_project.sh` (the declarations).
- `tests/ITs/` — Integration tests.
- `tests/stress/` — Single-thread and multi-thread stress benchmarks.
- `tests/package/smoke.c` — the installed-package test.
- `tests/plantuml/` — scenario tests that also write one sequence diagram each.
- `ecss/` — the ECSS documents, their data and the generator.
- `build/` — Build output directory.

Build

`utils/` holds the pinned kyr-build's wrappers and `utils/uuid7_project.sh`, which declares what is built, tested and packaged (the steps are kyr-build's, its README "Wrapper contract"). No sudo; every pin of `deps.txt` lands in `build/sysroot/`.

```sh
./utils/deps.sh sysroot && eval "$(./utils/deps.sh env)" && ./utils/run_pipeline.sh   # every gate
./utils/build_libs.sh release          # build/<profile>/libuuid7.{a,so.<VERSION>} (no argument: every profile)
./utils/build_deb.sh                   # build/debs: libuuid7, libuuid7-dev, SHA256SUMS, one .buildinfo per deb
```

ECSS package (category D; documented and self-verified, not independently reviewed, not accepted): `ecss/make.sh` runs every gate and writes the documents to `build/ecss/md` and one site to `build/ecss/html/index.html`; see `ecss/README.md`.

## Release process

Releases come from the release train; CI verifies them and publishes nothing. The release line is `together`, fast-forwarded
into `master`. Per version:

1. `./utils/run_pipeline.sh` green on the release commit, `VERSION` bumped.
2. Two clean clones of that commit, each `./utils/deps.sh sysroot`, then
   `build/sysroot/share/kyr-build/build_root.sh enter --offline -- ./utils/build_deb.sh` (kyr-build's pinned noble build root):
   `SHA256SUMS` and every `.buildinfo` must be equal.
3. A draft GitHub release `v<VERSION>` at that commit with both debs, one `.buildinfo` per deb and `SHA256SUMS`, downloaded back
   and checked.
4. The SSH-signed annotated tag at that commit, pushed alone; GitHub's ref must be the tag object:
   ```sh
   git tag -s v<VERSION> -m "uuid7 <VERSION>" <commit>
   git push origin refs/tags/v<VERSION>
   ```
5. The draft published (`gh release edit v<VERSION> --draft=false --verify-tag`), every asset downloaded again and checked.

On the tag, `release.yml` runs the full Quality gate, then cicd's `c-release.yml@v2.3.3` verifies the published release: the tag
equals `v<VERSION>`, and every asset but `SHA256SUMS` and the `.buildinfo` files is in `SHA256SUMS` at its hash. It waits up to
about 30 minutes for the publication and fails when the release is still missing (a train publishes before it tags). Run by hand
(`workflow_dispatch`), it builds the debs twice on two runners and compares every hash, publishing nothing. The consumers pin
each deb by sha256 in their `deps.txt`.

### Important rules

- The tag must match `VERSION` exactly. If `VERSION` is `2.0.0`, the tag must be `v2.0.0`.
- Release tags are SSH-signed annotated tags, never lightweight; a pushed tag is never moved, deleted or recreated.
- Tag only the commit both builds came from (the `.buildinfo` files' `Git-Commit`).

### Published release artifacts

Each GitHub Release publishes:

- `libuuid7_<version>_<arch>.deb` — runtime: `libuuid7.so.<version>` + soname symlink
- `libuuid7-dev_<version>_<arch>.deb` — development: `uuid7.h`, `libuuid7.a`, `libuuid7.so` linker symlink; depends on `libuuid7 (= <version>)`. Both replace the former `uuid7` package.
- one `.buildinfo` per deb (the build's record: commit, build root, toolchain, inputs)
- `SHA256SUMS` (the debs)

Testing (heavy + coverage)

```sh
./utils/build_ITs.sh                   # the integration suites against every profile's archive and shared object, test hooks
                                       # (-DUUID7_TESTING) in its libraries only, then coverage: tests/results/ITs/coverage
./utils/build_stress.sh && ./utils/run_stress.sh   # every profile x static/shared: tests/results/stress/stress_summary.tsv
./utils/smoke_test_package.sh          # tests/package/smoke.c against the installed debs only
```

The pipeline's `package-smoke` stage runs the smoke test against the debs extracted into `build/smoke`; CI runs it after installing them. The integration suites are `tests/ITs/integration_test.c` (layout, order, import, bounds, threads), `tests/ITs/faults_test.c` (getrandom interrupted, short, empty or failing, the `/dev/urandom` fallback unopenable, failing, interrupted or ending early, clock_gettime failing: the test defines those calls itself, forwarding to libc unless a test scripts a failure) and `tests/plantuml/scenarios.c` (scenario tests that assert and write one sequence diagram each). The coverage badge is the integration coverage number (held to 98 % of lines and 93 % of branches), written by the pipeline's `coverage-badge` stage with kyr-build's `coverage_badge.py`.

Usage

```c
#include "uuid7.h"

/* Optional: restore monotonic state from the last persisted UUIDv7. */
if (uuid7_init(NULL, last_uuid) != 0) {
    /* handle invalid imported UUID */
}

uint8_t u[UUID7_SIZE_BYTES];
if (uuid7_gen(u) != 0) {
    /* handle error */
}
```

Abuse bounds
------------

The generator's logical clock may run at most `UUID7_MAX_AHEAD_MS` (10 s by
default, `-DUUID7_MAX_AHEAD_MS=<ms>` to override) ahead of the reference: the
later of the wall clock and the wall clock of the last fresh reservation plus
the `CLOCK_MONOTONIC` time elapsed since, i.e. real time, which a wall clock
stepped back does not move. Sustained generation faster than 4096 ids/ms
borrows future milliseconds up to that bound, then `uuid7_gen()` returns `-3`
without touching the state until real time catches up.

A persisted floor dated more than `UUID7_FLOOR_MAX_AHEAD_MS` (a day, fixed)
ahead of the reference — a poisoned import or a runaway clock — is refused by
`uuid7_raise_floor()`/`uuid7_init()` with `-4`; `uuid7_raise_floor_within(id,
max_ahead_ms, &ahead_ms)` takes the bound as an argument (a consumer's setting)
and gives how far ahead an accepted floor was, the figure to log. An accepted
floor ahead of the reference becomes the reference. Together these guarantee
the 48-bit timestamp field never wraps and no caller can date the process's ids
arbitrarily into the future.

A wall clock that steps (since 1.2.0)
-------------------------------------

A step forward needs nothing: the wall clock wins the reference. A step back
(chrony's step at boot with a real-time clock ahead, `date -s`, a host resumed
or restored behind) stops no write: the ids keep the logical millisecond, so
they stay in order, and a caller that burns the sequence is still refused,
since elapsed real time is what it outruns. A restart on a clock up to a day
behind the newest stored id takes the floor and generates on.

The price, said rather than hidden: after a step back the ids are dated AHEAD
of the true time by up to the step, until the wall clock catches up (after a
restart behind the store, by up to how far the store was ahead). A time read
back from such an id is early by the step. A consumer that keeps evidence
writes when that begins and ends; `uuid7_raise_floor_within()` gives the figure
at a start. Before 1.2.0 the bound was the wall clock alone: a step back of
20 s refused every new id for about 10 s, an hour for about an hour, and a
floor more than 10 s ahead stopped the start (`-4`).

Compile locally against the built library:

```sh
gcc -std=c11 -Iapp -c myprog.c -o myprog.o
gcc myprog.o -Lbuild/release -Wl,-rpath,'$ORIGIN' -luuid7 -o myprog
```

License

MIT — see [LICENSE](LICENSE). Every built .deb ships the same terms at
/usr/share/doc/<package>/copyright (libuuid7, libuuid7-dev; from debian/copyright).

## Build profiles & hardening

Builds go through `utils/build_libs.sh [profile ...]`, driven by the profile catalog of the pinned `kyr-build` package (`deps.txt`; `utils/gcc_build_profiles.sh` and `utils/check_hardening.sh` are thin wrappers over `build/sysroot/share/kyr-build/`, never copies); artifacts land in `build/<profile>/`; `utils/check_hardening.sh` gates every release artifact.

| Profile | Optimization | Warnings | Instrumentation | Hardened | Use it for |
|---|---|---|---|---|---|
| debug | `-Og -g3` | the whole set, `-Werror` | — | no | day-to-day development |
| audit | `-O1 -g3` | the whole set, `-Werror`, + `-fanalyzer` | — | yes | compiler-driven validation |
| sanitize | `-O1 -g3` | the whole set, `-Werror` | ASan+UBSan+LSan | yes minus FORTIFY — conflicts with ASan | runtime bug hunting |
| release | `-O2 -DNDEBUG` | the whole set, `-Werror` | — | yes — full set below | production / the deb payload |
| native | `-O3 -flto=auto -march=native` | the whole set, `-Werror` | — | yes | benchmarks on the deploy box |
| extreme | `-O3 -flto=auto -march=native` | the whole set, `-Werror` | — | deliberately none | max-perf experiments only |

Release hardening by stage:

| Flag | Stage | Purpose |
|---|---|---|
| `-fstack-protector-strong` | compile | stack canary on frames with arrays / address-taken locals |
| `-fstack-clash-protection` | compile | page-by-page stack growth — the guard page can't be jumped |
| `-fcf-protection=full` | compile | x86-64 CET: indirect-branch tracking + shadow stack, NOP on older CPUs |
| `-D_FORTIFY_SOURCE=3` | preprocess | checked libc calls with dynamic object sizes |
| `-fPIC` | compile | position-independent code — libraries |
| `-Wl,-z,relro -Wl,-z,now` | link | GOT/PLT read-only after load — full RELRO |
| `-Wl,-z,noexecstack` | link | non-executable stack asserted |
| `-Wl,-z,defs` | link .so | undefined symbols fail the build not the load |

Build from a clean clone: `./utils/deps.sh sysroot && eval "$(./utils/deps.sh env)" && ./utils/run_pipeline.sh` (no sudo; every pin of `deps.txt` lands in `build/sysroot/`). Diagram: `docs/diagrams/tooling_sequence.puml`.

ABI: `abi/layout.txt` is the committed public ABI of `app/uuid7.h` (layouts, enumerator values, callbacks, function signatures, numeric constants), checked by kyr-build's gate through `utils/check_abi.sh` (pipeline stages `abi` and `abi-exports`): a changed line needs a raised major, a new public name a raised minor, and `libuuid7.so` exports exactly the declared functions as `<name>@@UUID7_<major>` (`utils/uuid7.map`); `utils/uuid7_project.sh` says what is public. Debs through kyr-build's `lib/deb.sh` (`X-Kyr-Tier`, byte-reproducible). Diagram: `docs/diagrams/abi_exports.puml`.

Legacy names: the pipeline's legacy-names stage (the pinned kyr-build 3.2.0's `check_legacy_names.sh` and patterns) refuses a pre-kyr name in the tracked text; `legacy_names.allow` fences history only.

History: 1.1.4 builds through the kyr-build 2.1.0 wrappers, the library unchanged. 1.1.5 takes the base CODE (CODE-1, checked by kyr-build 3.2.0's `kyr_code_style.sh` in the pipeline's stage `code-style`, mode gate) and gives `app/uuid7_test.h` its banner sections; the library's code and ABI are unchanged. 1.2.0 bounds the run-ahead against the reference (real time: the wall clock of the last fresh reservation plus the `CLOCK_MONOTONIC` time elapsed, one more atomic word), so a wall clock stepped back stops no write and a runaway is still refused; the floor gets its own bound, `UUID7_FLOOR_MAX_AHEAD_MS` (a day), taken by `uuid7_raise_floor()` and `uuid7_init()`, and `uuid7_raise_floor_within()` takes a consumer's bound and gives how far ahead the floor was; an accepted floor ahead of the reference becomes it. A minor: one new function and one new constant, `UUID7_MAX_AHEAD_MS` unchanged, soname 1. The price is said above ("A wall clock that steps").
