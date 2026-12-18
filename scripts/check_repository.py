#!/usr/bin/env python3
"""Validate tracked text and path portability without rewriting content."""
import pathlib
import subprocess
import sys
import unicodedata

TEXT_SUFFIXES = {".cpp", ".h", ".cl", ".md", ".txt", ".yml", ".yaml", ".sh", ".py", ".in", ".cmake"}
TEXT_NAMES = {"RELEASE", "CMakeLists.txt", ".gitattributes", ".gitignore"}

def main():
    raw = subprocess.check_output(["git", "ls-files", "-z"])
    errors = []
    paths = {}
    for key in raw.split(b"\0"):
        if not key:
            continue
        try:
            name = key.decode("ascii")
        except UnicodeDecodeError:
            errors.append(f"Non-ASCII path: {key!r}")
            continue
        if any(c.isspace() or ord(c) < 32 or ord(c) == 127 for c in name):
            errors.append(f"Whitespace/control character in path: {name!r}")
        parts = pathlib.PurePosixPath(name).parts
        for i in range(1, len(parts) + 1):
            component = "/".join(parts[:i])
            folded = component.casefold()
            if paths.setdefault(folded, component) != component:
                errors.append(f"Case-insensitive path collision: {paths[folded]!r} / {component!r}")
        path = pathlib.Path(name)
        if path.is_symlink() or (path.suffix not in TEXT_SUFFIXES and path.name not in TEXT_NAMES):
            continue
        try:
            data = path.read_bytes()
            text = data.decode("utf-8")
        except (OSError, UnicodeDecodeError) as exc:
            errors.append(f"{name}: {exc}")
            continue
        if text.startswith("\ufeff"):
            errors.append(f"{name}: UTF-8 BOM")
        if "\ufffd" in text:
            errors.append(f"{name}: Unicode replacement character")
        if unicodedata.normalize("NFC", text) != text:
            errors.append(f"{name}: not NFC-normalized")
    for error in sorted(set(errors)):
        print(error, file=sys.stderr)
    return int(bool(errors))

if __name__ == "__main__":
    sys.exit(main())
