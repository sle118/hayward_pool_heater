# Frame Layout Regression Coverage

## Scope And Result

This correction follows the user's named-field/raw-byte report in [GitHub issue #18](https://github.com/sle118/hayward_pool_heater/issues/18). The report prompted regression coverage against `fd8a382` on 2026-11-03, which reproduced two related layout defects. It did not reproduce the reporter's exact `status_bits` example.

Component revision **`2026.11.03.2`** corrects the generic short/long envelope overlays and the captured short `COND_D` payload. Coverage was recorded failing before these production changes; the original failures and temporary test controls are preserved below. All native, Python, ESPHome fixture, and HWP final-ELF checks pass after the correction.

The tests consume tracked JSON bytes directly through a temporary text export outside the repository. They exercise 61 specialized fixture packets and one generic controller packet, including the June 2025 hardware captures, demo/menu contracts, issue #11 setpoint cases, and both CONFIG_5 ECO/NORMAL commands and echoes. Generic packets participate in envelope checks but have no specialized payload layout.

Coverage includes:

- Production registry lookup, staging, and parsing for all twelve classes, with independent explicit wire-position expectations for named payload members.
- Generic short/long envelope members versus the raw array, including exact sizes and offsets, writes through every named envelope byte, checksum boundaries, and preservation of unrelated backing bytes and the length field.
- Explicit `as_type()` conversion and `finalize()` byte-for-byte round trips, retaining the original packet length, checksum, and unused backing bytes.
- Thirty-six synthetic packets: twelve classes with each unused-tail pattern `00`, `A5`, and `FF`. Payload bytes differ by position; long packets contain `1A` at raw byte 10. Synthetic packets test representation, without claiming hardware provenance or valid setting combinations.
- All 256 byte patterns for generic bits, CONFIG_1 mode, CONFIG_2 mode/source, CONFIG_5 flags, COND_1B flow, short/extended temperatures, and decimal bitfields. Named bit/nibble writes must preserve unrelated bits.
- Snapshot lifetime: `data_` is a copied payload, not a live overlay. Direct raw-array mutation leaves that snapshot unchanged until re-staging; transfer/re-stage preserves the previous payload correctly. Unused backing bytes must not enter a decoded short payload.

## Defects Reproduced Before The Fix

### Generic Envelope Members Alias Byte Zero

Before the fix, `Schema.h` placed `frame_type`, `payload`, and `checksum` inside an inner **union** in `short_frame_t` and `long_frame_t`. All three consequently started at raw byte 0. They need sequential positions within the outer raw-array overlay.

For example, the tracked `hardware-config-1` starts `81 B1 ...` and ends `CD`. Its generic named `long_f.payload[0]` reads `81` instead of `B1`, and `long_f.checksum` reads `81` instead of `CD`. Short envelopes have the same defect. The old static assertion even required the long checksum to *not* be at byte 11.

Current checksum validation uses raw-array protocol helpers, so these failures do not establish a broken bus checksum calculation. The long checksum explanation does read the incorrectly positioned named member. This generic-envelope problem does not establish the reporter's specific `status_bits` failure.

### Short COND_D Uses A Long Payload Struct

The tracked `hardware-cond-d-short` is:

```text
DD 1D 1D 19 11 1E 00 00 82
```

It has seven payload bytes (raw positions 1 through 7) followed by checksum `82`. The old `cond_d_t` instead occupied ten bytes. Staging therefore included the checksum as `unknown_7` and unused backing bytes as `unknown_8` and `unknown_9`. Poisoning the unused tail changes the decoded snapshot even though the valid wire packet is identical. The old `finalize()` also turned the nine-byte capture into a twelve-byte packet.

These fields remain unnamed research content, and `FrameConditionsD::parse()` exposes no heater values. The captured payload's seven actual bytes agree with their named members. The fix specializes only nine-byte DD packets; other lengths retain their raw bytes through the generic fallback.

## Pre-Fix Verification

- Host GCC **12.2.0**, C++17 and C++20, `_GLIBCXX_ASSERTIONS`, section GC; new layout executable compiled at **`-O2`**.
- Before the fix, both language modes completed all fixture, synthetic, and union checks and failed the final assertion with the same **1106 failed comparisons** after the coverage audit (the initial test-only run recorded 959). Diagnostics print the first example for each failing check.
- All 22 pre-existing native executable/link-order runs passed. The new layout executable failed once per language mode; the runner correctly exited 1.
- **78 Python tests pass** using the isolated ESPHome **2026.10.2** environment.
- Shell syntax and `git diff --check` pass. Generated fixtures, executables, and logs remain under `/tmp`; the pre-existing Dockerfile edit is preserved.
- As a test-control experiment, temporary source copies outside the repository used sequential envelope members (and corrected the conflicting offset assertion), a seven-byte COND_D payload, its matching formatter, and a nine-byte-only matcher. The coverage audit rebuilt every native object in this temporary copy; **all 24 native executable/link-order runs passed**, including zero layout failures in C++17 and C++20. This validates the failing expectations; those temporary corrections are not a production fix or a firmware/hardware verification.

The shared native and Python verification commands are:

```sh
./scripts/test-native.sh
/tmp/hwp-esphome-2026.10.2/bin/python -m unittest discover -s tests -p 'test_*.py'
```

Local evidence: initial `/tmp/hwp-frame-layout-red-native.log`; expanded `/tmp/hwp-frame-layout-audit-native.log`, `/tmp/hwp-frame-layout-audit-control-native.log`, and `/tmp/hwp-frame-layout-audit-python.log`. Temporary controls are under `/tmp/hwp-frame-layout-control`; they may be removed by cleanup.

## Coverage Audit Before Production Changes

The first test-only slice established the defects, but did not explicitly cover the proposed matcher restriction, generic fallback, decoded formatter boundaries, or writes through generic envelope members. These gaps were filled before changing production code.

| Proposed behavior | Regression coverage |
|---|---|
| Sequential envelope members | Exact short/long sizes and type/payload/checksum offsets; named writes at every wire position preserve all other bytes and `data_len` |
| Preserve checksum behavior | Independent sum, const/mutable checksum reference positions, corruption rejection, checksum-only repair, and correct checksum explanation for all fixture packets |
| Seven-byte short COND_D | Payload size/member count, exact nine-byte finalize round trip, checksum and unused-tail exclusion, preservation of unused backing bytes |
| Reliable change detection | First stage/transfer/re-stage, changes to each of the seven actual payload bytes, and ignored checksum-only/backing-tail changes |
| Correct decoded logs | Current and previous strings contain exactly the six unknown payload bytes after the ID, preserve old snapshots, and highlight actual field changes |
| Nine-byte-only matching | Every length from 0 through 12, plus another short frame family |
| Reusable fallback for long DD | Valid twelve-byte DD uses one generic instance, retains all bytes/length, preserves an existing decoded heater value, and alternates safely with specialized short DD for heater/controller sources |
| Preserve existing decoding | All twelve specialized classes, tracked fixture bytes, synthetic distinct-byte patterns, exhaustive unions, and the pre-existing protocol/frame/decoder/dashboard/simulator/registry/traits tests |

The full temporary corrected copy passes all 24 native runs in C++17/C++20. Two additional C++17 checks deliberately reintroduced individual mistakes into that copy: omitting the nine-byte matcher guard produces 24 failed comparisons, and omitting the last actual formatted payload byte produces 19. Both terminate at the final assertion. This confirms that the newly added matcher/fallback and formatting checks fail independently of the original envelope defect. The temporary variants and logs remain under `/tmp/hwp-frame-layout-audit-mutants`.

These host controls alone do not establish firmware or device behavior. Acceptance for the production correction requires the full native and Python suites plus all four ESPHome configuration/compile fixtures and HWP final-ELF checks. The exact reporter-specific `status_bits` scenario still needs its original evidence.

## Implemented Correction

- The outer short/long raw-array unions are retained. Their inner named fields now form sequential structs, putting type/payload/checksum at offsets `0/1/8` for short packets and `0/1/11` for long packets. Exact compile-time assertions replace the contradictory long-checksum assertions.
- `cond_d_t` now contains the seven captured payload bytes: ID and six unknown bytes. The checksum and unused backing bytes are excluded from equality, decoded formatting, and serialization. Finalization preserves the nine-byte wire packet and untouched backing bytes.
- `FrameConditionsD::matches()` requires both type `DD` and length nine. Other DD lengths use a reusable generic fallback; native tests alternate long and short packets from heater/controller sources to verify that known dispatch and existing decoded heater values survive.
- Both revision stamps are `2026.11.03.2`. YAML options, known configuration/temperature mappings, RMT/bus handling, and control defaults are unchanged. The commit message and this report identify issue #18 as the investigation reference without claiming its exact example was reproduced.

The layout definitions, DD matcher, and oversized DD struct date back to the 2024-10-30 refactor, [commit `70e6ec8`](https://github.com/sle118/hayward_pool_heater/commit/70e6ec8); they were not introduced by the recent registration correction. Production code currently uses raw bytes for normal checksum validation and packet capture, while DD exposes no decoded heater values and generates no controls. The measured effects were misleading diagnostics/decoded fields and a latent malformed DD serialization path.

## Production Verification

The combined runner uses the isolated ESPHome environment and keeps build projects outside the repository:

```sh
PATH=/tmp/hwp-esphome-2026.10.2/bin:$PATH ESPHOME_BUILD_PATH=/build ./scripts/test-esphome.sh --local
```

Verified with ESPHome **2026.10.2**, the native ESP-IDF builder and ESP-IDF **5.5.6**, Xtensa GCC **14.2.0**, and host GCC **12.2.0**:

| Check | Result |
|---|---|
| Native C++17/C++20, normal/reversed archive and direct links | All 24 runs pass; each layout run has zero failures across 61 specialized fixture packets, 36 synthetic packets, and 256 union patterns |
| Python schema/fixture/analysis suite | All 78 tests pass |
| Normal, pulse-debug, web-dashboard, and simulator fixtures | All four validate and compile |
| Final HWP firmware ELF retention | All three contain twelve factories and twelve matchers; simulator-only fixture is explicitly skipped |
| Firmware revision visibility | All three HWP ELFs contain `2026.11.03.2`; Python and firmware revision stamps match |
| Whitespace and repository status | Pass; the runner reports no status changes and generates firmware under `/build`; the pre-existing Dockerfile edit is preserved |

The production correction passes the same tests previously recorded failing against the original layouts. The exact offset and payload-size assertions also compile with the ESP32 toolchain. PowerShell and Docker CLI are unavailable in this devcontainer, so this run used the POSIX local path. No new device validation is claimed.

Combined verification log: `/tmp/hwp-frame-layout-fixed-esphome.log`.

## Remaining Validation And Capture Follow-Up

Confirm revision `2026.11.03.2` and twelve specialized classes with bus startup disabled, then check raw nine-byte DD packets and six decoded unknown fields during supervised passive RX. Unknown fields remain research-only, and firmware compilation does not prove active-control behavior.

This correction does not claim to fix missing packets during earlier analysis sessions. Raw packet headers and dashboard bytes use `packet.data`; the earlier layout defects primarily affected decoded interpretation and diagnostics. A separate capture-pipeline regression should account for DEBUG versus VERBOSE packet logging, deliberate dashboard repeat collapse, and the dashboard querying changed state after `transfer()` updates previous data. Compare a known repeated/change packet sequence through receive, logging, and dashboard recording before attributing any loss to a specific cause.

The exact issue reporter's `status_bits.raw == 00` versus `packet.data[10] == 1A` remains unverified: the current component has no member named `status_bits`. Valid specialized payload member positions, including synthetic raw-byte-10 comparisons, agree in this host run. An exact reproduction still needs the reporter's raw packet, struct definition, code revision, and observation point in the stage/mutate/finalize lifecycle. No device was flashed. Device validation and GitHub publication remain separate from local implementation.
