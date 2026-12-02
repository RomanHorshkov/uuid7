# Security policy

This repository, **uuid7**, holds libuuid7: a small thread-safe C library that makes monotonic binary UUIDv7s (`app/uuid7.h`,
`app/uuid7.c`), shipped as the debs `libuuid7` and `libuuid7-dev`. The kyr platform links it; anyone may use it. This file says how to
report a vulnerability in it, which versions get fixes, and what the repository does to find problems first.

## Report a vulnerability

Use GitHub's private vulnerability reporting: open this repository's **Security** tab and press **Report a vulnerability**. Only the
maintainer sees your report. Do not open a public issue, a pull request or a discussion about it, and do not publish it before it is
fixed.

If there is no such button: GitHub shows it only on a public repository whose owner has switched it on. Then open an issue here titled
"Security contact", with nothing else in it, and you will get a private way to send the report. Never put details in that issue.

What helps in a report:

- the version (`VERSION`, or the deb's version) and the commit if you built from source; the compiler, the build profile and the
  kernel;
- what goes wrong and what an attacker gains (two equal ids, ids out of order, a predictable random part, a crash);
- the steps to reproduce it, and a proof of concept if you have one;
- whether anyone else knows of it, and whether you plan to publish it;
- how you want to be credited, or that you do not want to be.

## What happens next

This is a one-person project. The times are the ones every kyr repository aims for, in calendar days from your report; if we miss one,
we tell you why and when to expect it.

| Step | What you get | Within |
|---|---|---|
| Acknowledgement | a reply saying the report arrived | 7 days |
| Assessment | whether we can reproduce it, how severe we think it is, and what we plan to do | 21 days |
| Fix | a fixed release: critical 14 days, high 30, medium 90, low the next planned release | by severity |
| Disclosure | a published advisory, once the fixed release is out | at the latest 90 days after the report, unless we agree otherwise |

## Supported versions

Only the newest release gets fixes. A fix comes as a new release; nothing is carried back to an older one. The kyr platform pins this
library by exact version: from the platform's first customer, the version its supported line pins gets security fixes with that line
for 12 months (the platform's support policy, `docs/SUPPORT_POLICY.md` in the kyr repository).

## What this repository does about it

- **Security** workflow (`.github/workflows/security.yml`): CodeQL (C/C++, over the release build of the library) and GCC's static
  analyzer (`-fanalyzer`) over `app/uuid7.c`, every Monday at 06:00 UTC, on every release tag `v*.*.*` and by hand; never on a push.
- **Hardening**: the pipeline (`./utils/run_pipeline.sh`, the pinned kyr-build 3.2.0) builds the release profile with the hardening
  flags (the README's table) and runs `check_hardening.sh` on the library it makes: a non-executable stack, full RELRO, immediate
  binding, no text relocations, no runpath, a versioned soname, glibc symbol versions within Ubuntu 24.04's and only allowed libraries
  needed. The `package` stage checks the shipped library again, and the `glibc-ceiling` stage holds every ELF of the run under the
  target's glibc.
- **Failures on purpose**: the integration suite `faults` (`tests/ITs/faults_test.c`) makes the random source and the clock fail
  (`getrandom` interrupted, short, empty or failing, the `/dev/urandom` fallback unopenable or failing, `clock_gettime` failing) and
  checks each answer.
- **Releases** are built twice in kyr-build's pinned build root and compared byte for byte; each GitHub release carries the debs,
  one `.buildinfo` per deb and `SHA256SUMS` ([RELEASING.md](RELEASING.md)).

Out of scope: problems in the C library, the kernel's random source or the compiler themselves; report those to their makers, and tell
us too if the way this library uses them makes it worse.
