#!/usr/bin/env python3

import re
import sys


def is_ident_char(ch):
    return ch.isalnum() or ch == "_"


def occurrences(text, symbol, strict=False):
    """
    strict=True only accepts occurrences that look like a definition:
    the line starts in column 0 (not indented, not a preprocessor line) and
    nothing that looks like a call or an assignment precedes the symbol.
    This keeps calls such as "if (foo(x))\n{" from being mistaken for the
    definition of foo when foo is used before it is defined.
    """
    occs = []
    pos = 0

    while True:
        idx = text.find(symbol, pos)
        if idx == -1:
            break

        before_ok = (idx == 0) or (not is_ident_char(text[idx - 1]))
        end = idx + len(symbol)
        after_ok = (end >= len(text)) or (not is_ident_char(text[end]))

        if before_ok and after_ok:
            line_start = text.rfind("\n", 0, idx) + 1
            prefix = text[line_start:idx]

            # Very simple comment avoidance.
            if "//" not in prefix:
                if not strict:
                    occs.append(idx)
                else:
                    line = text[line_start:text.find("\n", idx) if text.find("\n", idx) != -1 else len(text)]
                    if (line[:1] not in (" ", "\t", "#", "{", "}", "/", "*", "")
                            and "(" not in prefix and "=" not in prefix):
                        occs.append(idx)

        pos = idx + 1

    return occs


def find_body_start(text, start):
    """
    Scan forward from 'start' until we find '{' or ';'.
    If we find ';', this is probably only a prototype.
    """
    in_block = False
    in_line = False
    in_str = False
    in_char = False

    i = start
    while i < len(text):
        c = text[i]

        if in_line:
            if c == "\n":
                in_line = False

        elif in_block:
            if c == "*" and i + 1 < len(text) and text[i + 1] == "/":
                in_block = False
                i += 1

        elif in_str:
            if c == "\\":
                i += 1
            elif c == '"':
                in_str = False

        elif in_char:
            if c == "\\":
                i += 1
            elif c == "'":
                in_char = False

        else:
            if c == "/" and i + 1 < len(text):
                if text[i + 1] == "/":
                    in_line = True
                    i += 1
                elif text[i + 1] == "*":
                    in_block = True
                    i += 1

            elif c == '"':
                in_str = True

            elif c == "'":
                in_char = True

            elif c == "{":
                return i

            elif c == ";":
                return None

        i += 1

    return None


def find_matching_brace(text, brace_pos):
    depth = 0

    in_block = False
    in_line = False
    in_str = False
    in_char = False

    i = brace_pos
    while i < len(text):
        c = text[i]

        if in_line:
            if c == "\n":
                in_line = False

        elif in_block:
            if c == "*" and i + 1 < len(text) and text[i + 1] == "/":
                in_block = False
                i += 1

        elif in_str:
            if c == "\\":
                i += 1
            elif c == '"':
                in_str = False

        elif in_char:
            if c == "\\":
                i += 1
            elif c == "'":
                in_char = False

        else:
            if c == "/" and i + 1 < len(text):
                if text[i + 1] == "/":
                    in_line = True
                    i += 1
                elif text[i + 1] == "*":
                    in_block = True
                    i += 1

            elif c == '"':
                in_str = True

            elif c == "'":
                in_char = True

            elif c == "{":
                depth += 1

            elif c == "}":
                depth -= 1
                if depth == 0:
                    return i

        i += 1

    return None


def extract_function(text, symbol, strict=False):
    span = function_span(text, symbol, strict)
    if span is None:
        return None
    return text[span[0]:span[1]]


def function_span(text, symbol, strict=False):
    lines = text.splitlines(True)

    offsets = [0]
    for line in lines:
        offsets.append(offsets[-1] + len(line))

    for occ in occurrences(text, symbol, strict):
        body_start = find_body_start(text, occ + len(symbol))
        if body_start is None:
            continue

        body_end = find_matching_brace(text, body_start)
        if body_end is None:
            continue

        occ_line = text.count("\n", 0, occ)

        # Try to include the return type / JNIEXPORT line(s) before the symbol.
        #
        # We walk backwards a limited number of lines until we hit something
        # that looks like a separator: blank line, preprocessor line, ';' or '}'.
        start_line = 0
        for i in range(occ_line - 1, max(-1, occ_line - 201), -1):
            if i < 0:
                break

            s = lines[i].strip()

            if s == "" or s.startswith("#") or s.endswith("}") or s.endswith(";"):
                start_line = i + 1
                break

        # Skip leading blank lines.
        while start_line < occ_line and lines[start_line].strip() == "":
            start_line += 1

        end_line = text.count("\n", 0, body_end)

        return (offsets[start_line], offsets[end_line + 1])

    return None


def extract_define(text, name):
    """
    '#define NAME ...' including backslash continuation lines.
    """
    lines = text.splitlines(True)
    pat = re.compile(r"^#\s*define\s+" + re.escape(name) + r"\b")

    for n, line in enumerate(lines):
        if pat.match(line):
            end = n
            while lines[end].rstrip("\r\n").endswith("\\") and end + 1 < len(lines):
                end += 1
            return "".join(lines[n:end + 1])

    return None


def extract_var(text, name):
    """
    A one line global variable definition in column 0, for example
        uint8_t *video_buffer_1 = NULL;
        pthread_mutex_t group_audio___mutex;
    Prototypes and function definitions do not match.
    """
    pat = re.compile(
        r"^[A-Za-z_][\w \t\*]*[ \t\*]" + re.escape(name) +
        r"\b[ \t]*(\[[^\]]*\])?[ \t]*(=[^;]*)?;[ \t]*(//.*|/\*.*\*/)?[ \t]*$"
    )

    for line in text.splitlines(True):
        # "extern int foo;" only declares foo, we want the line that defines it
        if line.startswith("extern "):
            continue

        if pat.match(line.rstrip("\r\n")):
            return line if line.endswith("\n") else line + "\n"

    return None


def extract_region(text, start_token, end_symbol):
    """
    Everything from the first column-0 line that mentions start_token
    (typically '#define START') up to the end of the function end_symbol.
    Used for the block of file level state that sits in front of a function.
    """
    lines = text.splitlines(True)
    offsets = [0]
    for line in lines:
        offsets.append(offsets[-1] + len(line))

    pat = re.compile(r"\b" + re.escape(start_token) + r"\b")
    start_line = None
    for n, line in enumerate(lines):
        if line[:1] not in (" ", "\t", "/", "*", "\n", "\r", "") and pat.search(line):
            start_line = n
            break

    if start_line is None:
        return None

    span = function_span(text, end_symbol, True) or function_span(text, end_symbol, False)
    if span is None or span[1] <= offsets[start_line]:
        return None

    return text[offsets[start_line]:span[1]]


def extract_one(text, token):
    """
    Token syntax:
        NAME            a function definition
        NAME=ALIAS      a function definition, defined under the name ALIAS
        define:NAME     a #define
        var:NAME        a one line global variable definition
        region:A..B     file level state starting at A, up to the end of function B
    Returns (text, label) or (None, label).
    """
    if token.startswith("define:"):
        return extract_define(text, token[len("define:"):]), token

    if token.startswith("var:"):
        return extract_var(text, token[len("var:"):]), token

    if token.startswith("region:"):
        a, _, b = token[len("region:"):].partition("..")
        return extract_region(text, a, b), token

    alias = None
    name = token
    if "=" in token:
        name, alias = token.split("=", 1)

    # Prefer something that looks like a real definition. Fall back to the
    # old, looser search so existing groups keep extracting as before.
    func = extract_function(text, name, True)
    if func is None:
        func = extract_function(text, name, False)

    if func is not None and alias:
        func = re.sub(r"\b" + re.escape(name) + r"\b(?=\s*\()", alias, func, count=1)

    return func, token


WHITEBOX_GUARD = "FUNCTION_FILE_INCLUDED_BY_TEST"


def main():
    if len(sys.argv) < 3:
        sys.stderr.write("usage: extract_function.py <file> <symbol> [<symbol> ...]\n")
        return 2

    filename = sys.argv[1]
    tokens = sys.argv[2:]

    # "@whitebox" as a token: the test file #includes the generated file
    # itself, so it can reach static functions and static state. To keep the
    # Makefile from also compiling the file on its own (duplicate symbols),
    # the whole content is wrapped in an #ifdef that only the test file sets.
    whitebox = "@whitebox" in tokens
    tokens = [t for t in tokens if t != "@whitebox"]

    if not tokens:
        sys.stderr.write("error: no symbols given\n")
        return 2

    try:
        with open(filename, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
    except OSError as e:
        sys.stderr.write(f"error: cannot read {filename}: {e}\n")
        return 1

    out = []
    for token in tokens:
        piece, label = extract_one(text, token)

        if piece is None:
            sys.stderr.write(
                f"error: could not find definition for {label} in {filename}\n"
            )
            return 1

        if not piece.endswith("\n"):
            piece += "\n"

        out.append(f"/* Extracted from {filename}: {label} */\n{piece}")

    body = "\n".join(out)

    if whitebox:
        sys.stdout.write(
            f"#ifdef {WHITEBOX_GUARD}\n"
            "/* whitebox group: included by the test file, not compiled on its own */\n"
            f"{body}"
            f"#endif /* {WHITEBOX_GUARD} */\n"
        )
    else:
        sys.stdout.write(body)

    return 0


if __name__ == "__main__":
    sys.exit(main())
