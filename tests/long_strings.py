"""Raw strings of the C++ sources that MSVC cannot take: more than 16380 bytes in one literal
(error C2026) or 65535 in all its neighbours together. Linux and macOS accept them, so without
this check a long shader breaks only the Windows build. Cure: end the literal at a line break and
start the next one on the following line, the compiler joins them."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PIECE, WHOLE = 16380, 65535
RAW = re.compile(r'R"([^\s()\\]{0,16})\((.*?)\)\1"', re.S)


def check(text):
    found, end, total = [], -1, 0
    for m in RAW.finditer(text):
        size = len(m[2].encode())
        total = total + size if end >= 0 and not text[end:m.start()].strip() else size
        end = m.end()
        line = text.count("\n", 0, m.start()) + 1
        if size > PIECE:
            found.append((line, f"{size} bytes in one string, MSVC takes {PIECE}"))
        elif total > WHOLE:
            found.append((line, f"{total} bytes in joined strings, MSVC takes {WHOLE}"))
    return found


def main():
    assert check('R"(' + "a" * PIECE + ')"') == []
    assert check('R"X(' + "a" * (PIECE + 1) + ')X"')
    assert check("\n".join('R"(' + "a" * 16000 + ')"' for _ in range(5)))
    bad = files = 0
    for folder in ("src", "examples", "studio", "tests", "tools", "templates"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix not in (".h", ".cpp", ".inc", ".hpp") or not path.is_file():
                continue
            files += 1
            for line, why in check(path.read_text(encoding="utf-8")):
                bad += 1
                print(f"{path.relative_to(ROOT).as_posix()}:{line}: {why}")
    print(f"long strings: {files} files, {bad} too long")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
