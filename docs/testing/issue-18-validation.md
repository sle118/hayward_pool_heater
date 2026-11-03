# Issue #18 Validation With ESPHome 2026.10.2

Validated on 2026-11-03 against repository commit `dddbd14863bdccf59ea5ecc22526a34391745e17`.

Source report: [GitHub issue #18](https://github.com/sle118/hayward_pool_heater/issues/18).

## Initial Result Before The Fix

At the baseline commit, the component compiled successfully with the latest stable ESPHome, but its stock ESP32 firmware contained **none of the twelve specialized frame registrars**. The missing-registration symptom is confirmed by inspecting the linked firmware; this was not a device runtime test.

The directly demonstrated linker problem is static archive member selection. Section garbage collection alone does not explain it. The static initialization order failure also depends on the C++ standard/library: it reproduced in the C++17 native probe but not in the C++20 probe used for comparison with the latest builder.

The initial validation changed no component implementation. The subsequent fix is recorded below. No firmware was flashed and no GitHub comment was posted.

## Environment And Baseline

- Latest stable release checked against [PyPI](https://pypi.org/project/esphome/2026.10.2/) and the [official release](https://github.com/esphome/esphome/releases/tag/2026.10.2).
- ESPHome `2026.10.2`, installed in an isolated Python 3.12 environment inside the existing devcontainer.
- ESP-IDF `5.5.6`, using ESPHome's default native ESP-IDF builder.
- Xtensa GCC `14.2.0`, crosstool-NG `esp-14.2.0_20260121`.
- Target: `esp32dev`, fixture `tests/components/hwp/test.esp32-idf.yaml`.
- Compiler flags include `-std=gnu++20`, `-ffunction-sections`, and `-fdata-sections`; the final link includes `--gc-sections`.
- The devcontainer's original global ESPHome `2026.4.5` installation was retained. Docker CLI was unavailable.

The fixture passed configuration validation and a complete firmware build. All 78 Python tests passed under ESPHome 2026.10.2. The standard native suite had passed during the preceding issue review; those tests do not establish production registrar retention.

To repeat the baseline from the devcontainer, keeping firmware output outside the repository:

```sh
python -m venv /tmp/hwp-esphome-2026.10.2
/tmp/hwp-esphome-2026.10.2/bin/python -m pip install esphome==2026.10.2
ESPHOME_BUILD_PATH=/build /tmp/hwp-esphome-2026.10.2/bin/esphome version
ESPHOME_BUILD_PATH=/build /tmp/hwp-esphome-2026.10.2/bin/esphome config tests/components/hwp/test.esp32-idf.yaml
ESPHOME_BUILD_PATH=/build /tmp/hwp-esphome-2026.10.2/bin/esphome compile tests/components/hwp/test.esp32-idf.yaml
/tmp/hwp-esphome-2026.10.2/bin/python -m unittest discover -s tests -p 'test_*.py'
git status --short
```

This run placed the project beneath `/build/issue18-2026.10.2/hayward-heater-test`; the repeat commands above use the standard `/build/hayward-heater-test` destination.

## Registrar Reachability

All twelve `Frame*.cpp` files compiled, and their object files and registrar symbols exist in the generated `build/esp-idf/src/libsrc.a`. They are absent from the stock final ELF, including its initialization array. Only the generic `BaseFrame::type_string()` remains among the frame type-string implementations.

| Experiment | Result | What it establishes |
|------------|--------|---------------------|
| Unmodified full ESPHome build with normal linker GC | 0 specialized registrar symbols/initializers in final ELF | The stock firmware cannot perform the intended specialized startup registration |
| Relocatable link of a probe calling `BaseFrame::get_registry()`, using the same generated archive and `--no-gc-sections` | 0 specialized registrar symbols | Ordinary archive selection omits the frame objects even without section GC |
| Same relocatable probe with `--whole-archive` and `--no-gc-sections` | 12 specialized registrar symbols | The objects and registrars exist in the archive |
| Controlled relink of the full firmware, retaining `--gc-sections` and adding `--undefined` for each frame's `class_type_id` | 12 specialized registrar symbols and 12 initialization-array entries | Reachable registrar objects survive section GC in this toolchain |

The full-firmware control reused the builder's compiler, response-file inputs, libraries, and linker scripts. It added linker roots for these twelve classes: `FrameClock`, `FrameConditions1`, `FrameConditions1B`, `FrameConditions2`, `FrameConditions2B`, `FrameConditionsD`, and `FrameConf1` through `FrameConf6`.

A separate attempt to disable section GC for the entire firmware did not link because of ESP-IDF linker assertions and unrelated unresolved/out-of-range references. It is not counted as a successful firmware control; the successful relocatable probes isolate archive selection without those whole-firmware constraints.

For a retained build, inspect both symbols and initialization-array entries. A successful compile or the existence of object files in `libsrc.a` is insufficient. `xtensa-esp-elf-nm -C` exposes `class_type_id` symbols; the ELF's `__init_array_start`/`__init_array_end` range identifies which startup functions will actually execute.

## Initialization Order

Temporary native probes instrumented the existing frame-contract executable to print registry size before the tests, then linked the same translation units in normal and reversed order. They used host GCC 12, direct object linking, section GC, and assertions.

| Language mode | Normal link order | Reversed link order |
|---------------|-------------------|---------------------|
| C++17 | 12 | 0 |
| C++20 | 12 | 12 |

The existing frame-contract assertions passed even with an empty registry, because they instantiate and stage frame classes directly instead of exercising registry-based dispatch.

In the full ESP32 control that retained all registrars, the twelve frame initializers precede the `base_frame.cpp` initializer. Disassembly of that latter initializer shows destructor registration only, with no vector-reset stores or constructor call. This is consistent with the C++20 probe retaining all registrations. The C++17 result must not be presented as a measured failure of the latest ESP32 binary.

## Fan Optional And Struct Claim

Calling `FrameConf2::traits()` with a fresh `heat_pump_data_t` aborts in the native probe with `_GLIBCXX_ASSERTIONS` enabled, in both C++17 and C++20. The failure is an empty `std::optional<FanMode>` dereference at `components/hwp/FrameConf2.cpp:141`. Latest ESPHome also aliases `esphome::optional` to `std::optional`. This validates the unsafe access; it is not a measured ESP32 crash.

The additional claim that named struct members disagree with raw packet bytes was not reproduced. No byte mappings were changed. In this component, `hp_packetdata_t::as_type()` skips the first raw byte by default, so any follow-up comparison must account for that offset and the specific frame layout.

## Follow-Up

1. Make all twelve frame classes reachable through an explicit, idempotent registration path called before bus setup or trait discovery. Preserve the `class_type_id` mapping used by `BaseFrame::get<T>()`; simply appending duplicate registrations is insufficient.
2. Use function-local registry storage to remove dependence on cross-translation-unit initialization order across supported build modes.
3. Guard missing fan mode before advertising fan capabilities.
4. Add regression coverage for registry size, production packet specialization, repeated initialization, reversed link order, and archive reachability. Direct frame tests alone miss this failure.
5. Rebuild with the latest ESPHome and inspect the final ELF again, then verify startup count and known packet decoding on a device with bus startup disabled before supervised hardware testing.

## Local Evidence

Generated evidence is local-only and may be removed by cleanup:

- `/tmp/hwp-issue18-config-2026.10.2.log`
- `/tmp/hwp-issue18-compile-2026.10.2.log`
- `/tmp/hwp-issue18-python-2026.10.2.log`
- `/build/issue18-2026.10.2/hayward-heater-test/build/firmware.elf`
- `/build/issue18-2026.10.2/hayward-heater-test/build/hayward-heater-test.map`
- `/build/issue18-2026.10.2/hayward-heater-test/issue18-evidence/` for controlled link artifacts, linker arguments, and logs.
- `/tmp/hwp-issue18-review-n8_y9188/cxx20/results.log` for the C++20 native probe.

No generated artifacts were added to the repository. The pre-existing uncommitted `.devcontainer/Dockerfile` edit was preserved.

## Regression Coverage Before The Fix

Before changing production registration or fan traits, the new native runner exited 1:

- C++17 and C++20 ordinary archive links: first registry access returned 0 instead of 12, in both archive orders.
- C++17 reversed direct object link: registry size 0; normal direct link: 12.
- C++20 direct object links: registry size 12 in both orders.
- Empty fan-mode traits: optional assertion failure in both language modes.
- Typed lookup: instance type IDs were 0 instead of their registry indices.
- The new ELF checker rejected the captured pre-fix ESP32 firmware for missing all twelve factories and matchers.

Existing protocol, direct frame, decoder, dashboard, and simulator tests still passed. Red-run logs are local-only at `/tmp/hwp-issue18-red-native.log` and `/tmp/hwp-issue18-red-elf.log`.

## Implemented Fix And Acceptance

Component revision: `2026.11.03.1` (both the Python component stamp and firmware header).

- `BaseFrame::initialize_registry()` explicitly references the twelve factories and matchers from a dedicated translation unit. Its function-local once guard registers clock, condition, and configuration classes in that order.
- Registry storage is function-local and accessed separately during registration to avoid recursion. `get_registry()` initializes built-ins on first access, including early trait discovery. Heater setup also initializes before starting the bus and logs `Registered HWP frame classes: 12`.
- Class IDs begin at an invalid constant sentinel and are assigned during registration. Instances receive the same registry index; repeated initialization preserves IDs, instance identity, decoded state, and generic fallback entries.
- Fan traits leave capabilities unchanged when fan mode is absent. A native adapter now retains supported fan modes so empty and populated cases can be asserted.
- The native runner compiles shared objects once per language mode, links ordinary archives and direct objects in both orders, and enables section GC and optional assertions. A BaseFrame-only executable verifies all twelve classes through production dispatch; typed lookup has a separate executable so it cannot accidentally retain classes for the archive test.
- CI now runs the native suite. Both compile runners inspect each HWP fixture's final ELF for all twelve factories and matchers, reject missing/uninspectable ELFs, and skip simulator-only configurations. They do not require obsolete static registrar initializers.
- The latest ESPHome web-server API requires a payload length in `try_send_nodefer()`. The existing dashboard call now supplies `payload.size()`; this one-line compatibility change was necessary to complete the web fixture.

Verified with ESPHome **2026.10.2**, ESP-IDF **5.5.6**, Xtensa GCC **14.2.0** (`esp-14.2.0_20260121`), native ESP-IDF builder, and host GCC **12.2.0**:

| Check | Outcome |
|-------|---------|
| Native C++17 and C++20 | All existing executables and new registry/traits tests pass |
| Archive links, normal/reversed order | First access yields 12 classes; no forced linker roots or whole-archive flags |
| Direct links, normal/reversed order | Both language modes pass |
| Production dispatch | All twelve known classes specialize; long/short D2 variants remain distinct; established fields decode; unknown packets reuse a generic fallback |
| Early traits and optional guard | Empty fan mode advertises no fan speeds; populated modes retain LOW/HIGH capabilities |
| Python unit/schema suite | 78 tests pass |
| Minimal, pulse-debug, web-dashboard fixtures | Configure/compile pass; each final ELF has 12 factories and 12 matchers |
| Simulator fixture | Configure/compile pass; registrar check explicitly skips it |
| Captured pre-fix ELF | Rejected by the same checker for all 24 missing implementations |
| Whitespace and generated-file checks | Pass; build output remains outside the repository |

The combined local runner can be invoked using the isolated latest ESPHome environment:

```sh
PATH=/tmp/hwp-esphome-2026.10.2/bin:$PATH ESPHOME_BUILD_PATH=/build ./scripts/test-esphome.sh --local
```

The PowerShell and Docker invocation paths were updated and reviewed but could not be executed in this devcontainer, which provides neither PowerShell nor Docker CLI. The POSIX local path and the shared Python ELF checker were executed. The first GitHub native CI run exposed an indirect `<cstdint>` include dependency in the native climate adapter; an explicit include makes that header self-contained across standard-library versions. Ubuntu 26 CI also treats a hidden `Decoder::is_changed()` overload as an error; exposing the inherited overload resolves it, and native runs now enable `-Woverloaded-virtual` explicitly and print the compiler version. All 27 native source/test translation units additionally pass GCC 14 C++20 syntax checks with these warnings enabled. No older ESPHome compatibility matrix was requested or claimed.

Final local logs: `/tmp/hwp-issue18-final-native.log` and `/tmp/hwp-issue18-final-esphome.log`. Build artifacts remain under `/build`; the captured pre-fix ELF remains separate under `/build/issue18-2026.10.2`.

## Remaining Device Validation

Confirm revision `2026.11.03.2` and startup count 12 with `start_bus_on_setup: false`, then check known packet specialization during supervised passive RX before any active-control validation. Compilation and ELF retention do not prove real heater behavior. The exact reported named-field/raw-byte discrepancy remains unverified; no packet mappings or control defaults were changed. A subsequent [layout investigation and correction](frame-layout-validation.md), referencing this user report, reproduced generic envelope aliasing and short COND_D payload-boundary defects. Revision `2026.11.03.2` corrects those measured defects; the report records regressions recorded failing before the fix and subsequent verification. It does not claim the exact `status_bits` example or historical packet-capture loss was reproduced.
