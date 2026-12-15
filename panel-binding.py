#!/usr/bin/env python3
"""Set the RightButton;NoModifier binding in [ActionPlugins][1] of a Plasma appletsrc file.

Only touches the panel binding section; desktop [ActionPlugins][0] is left alone.
Usage: panel-binding.py <appletsrc> <plugin-id>
"""
import sys
from pathlib import Path

SECTION = "[ActionPlugins][1]"
KEY = "RightButton;NoModifier"


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2

    path = Path(sys.argv[1])
    binding = sys.argv[2]

    if path.exists():
        text = path.read_text(encoding="utf-8")
        lines = text.splitlines(keepends=True)
    else:
        lines = []

    start = None
    for i, line in enumerate(lines):
        if line.rstrip("\r\n") == SECTION:
            start = i
            break

    if start is None:
        if lines and not lines[-1].endswith("\n"):
            lines[-1] += "\n"
        if lines and lines[-1].strip() != "":
            lines.append("\n")
        lines.append(f"{SECTION}\n")
        lines.append(f"{KEY}={binding}\n")
    else:
        end = len(lines)
        for i in range(start + 1, len(lines)):
            stripped = lines[i].lstrip()
            if stripped.startswith("[") and stripped.rstrip().endswith("]"):
                end = i
                break

        replaced = False
        for i in range(start + 1, end):
            line = lines[i]
            if line.startswith(f"{KEY}="):
                ending = "\r\n" if line.endswith("\r\n") else "\n"
                lines[i] = f"{KEY}={binding}{ending}"
                replaced = True
                break

        if not replaced:
            # Insert after the section header (before any other keys) to keep it visible.
            lines.insert(start + 1, f"{KEY}={binding}\n")

    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join(lines), encoding="utf-8")
    print(f"{path}: [{SECTION}] {KEY}={binding}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
