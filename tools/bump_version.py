"""Increments the VoiceRack version.

Rule agreed with the owner: once P4 was delivered, every change bumps the number
after the dot by one (0.1 -> 0.2 ... -> 0.26 after 25 changes). The version lives
in one place, project(VoiceRack VERSION ...), and the editor reads it back through
JUCE_APPLICATION_VERSION_STRING, so nothing in the UI hard-codes a number.

Usage: python tools/bump_version.py [--dry-run]
"""
import io
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CMAKE = ROOT / "CMakeLists.txt"
PATTERN = re.compile(r"project\(VoiceRack VERSION (\d+)\.(\d+)")


def main() -> int:
    dry = "--dry-run" in sys.argv
    text = io.open(CMAKE, encoding="utf-8").read()
    match = PATTERN.search(text)

    if match is None:
        print("bump: project(VoiceRack VERSION x.y) not found", file=sys.stderr)
        return 1

    major, minor = int(match.group(1)), int(match.group(2))
    new_version = f"{major}.{minor + 1}"
    old_version = f"{major}.{minor}"

    print(f"bump: {old_version} -> {new_version}")

    if not dry:
        io.open(CMAKE, "w", encoding="utf-8", newline="\n").write(
            PATTERN.sub(f"project(VoiceRack VERSION {new_version}", text, count=1))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
