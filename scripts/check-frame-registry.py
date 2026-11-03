# Copyright (c) 2024 S. Leclerc (sle118@hotmail.com)
#
# This file is part of the Pool Heater Controller component project.
#
# @project Pool Heater Controller Component
# @developer S. Leclerc (sle118@hotmail.com)
# @license MIT License
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Reject HWP firmware whose specialized frame implementations were not linked."""

import argparse
from pathlib import Path
import sys

# Deliberately independent of the implementation's registration list.
FRAME_CLASSES = (
    "FrameClock", "FrameConditions1", "FrameConditions1B", "FrameConditions2",
    "FrameConditions2B", "FrameConditionsD", "FrameConf1", "FrameConf2",
    "FrameConf3", "FrameConf4", "FrameConf5", "FrameConf6",
)


def check_elf(path):
    from elftools.elf.elffile import ELFFile

    with path.open("rb") as stream:
        elf = ELFFile(stream)
        table = elf.get_section_by_name(".symtab")
        if table is None:
            raise ValueError("ELF has no symbol table; cannot verify frame implementations")
        functions = {
            symbol.name for symbol in table.iter_symbols()
            if symbol["st_info"]["type"] == "STT_FUNC"
            and symbol["st_shndx"] != "SHN_UNDEF"
        }
    missing = []
    for name in FRAME_CLASSES:
        prefix = f"_ZN7esphome3hwp{len(name)}{name}"
        if prefix + "6createEv" not in functions:
            missing.append(f"{name}.create")
        if not any(symbol.startswith(prefix + "7matchesE") for symbol in functions):
            missing.append(f"{name}.matches")
    if missing:
        raise ValueError("missing linked frame implementations: " + ", ".join(missing))
    print(f"Frame registry ELF check passed: 12 factories and 12 matchers in {path}")


def fixture_elf(fixture):
    from esphome.config import read_config
    from esphome.core import CORE

    CORE.reset()
    CORE.config_path = fixture.resolve()
    config = read_config({})
    if config is None:
        raise ValueError(f"cannot load fixture {fixture}")
    if not any(item.get("platform") == "hwp" for item in config.get("climate", [])):
        print(f"Skipping registry ELF check for fixture without HWP climate: {fixture}")
        return None
    build = Path(CORE.build_path)
    name = config["esphome"]["name"]
    candidates = [build / "build" / "firmware.elf", build / ".pioenvs" / name / "firmware.elf"]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError("no firmware ELF found; checked " + ", ".join(map(str, candidates)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--elf", type=Path)
    source.add_argument("--fixture", type=Path)
    args = parser.parse_args()
    try:
        path = args.elf if args.elf is not None else fixture_elf(args.fixture)
        if path is not None:
            check_elf(path)
    except Exception as error:
        print(f"Frame registry ELF check failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
