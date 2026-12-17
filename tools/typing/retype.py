"""Changes parameter types and the return type of functions in every
declaration and definition (duplicate declarations must agree).

A file with one line per function:
    Function  0=type  3=type  ret=type
Parameter numbers count self as 0 and EDX as 1. Usage: retype.py SPECFILE
"""
import pathlib
import re
import sys


def split_parameters(text):
    parts, depth, start = [], 0, 0
    for i, c in enumerate(text):
        depth += c in "(<[" 
        depth -= c in ")>]"
        if c == "," and depth == 0:
            parts.append(text[start:i])
            start = i + 1
    return parts + [text[start:]]


def retype_parameter(text, new):
    match = re.fullmatch(r"(\s*)(.*?)(\s*)", text, re.S)
    lead, body, tail = match.groups()
    name = re.fullmatch(r"(?:.*[\s\*&])?(/\*\s*\w+\s*\*/|\w+)", body, re.S)
    type_only = re.fullmatch(r"(?:const\s+)?[\w:]+\s*\*?", body)
    if type_only and (not name or body.endswith("*") or not re.search(r"\s", body.replace("const ", ""))):
        return lead + new + tail
    return lead + new + " " + name[1] + tail


def main():
    specs = {}
    for line in pathlib.Path(sys.argv[1]).read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            name, *changes = re.split(r"\s{2,}", line.strip())
            specs[name] = dict(c.split("=", 1) for c in changes)
    pattern = re.compile(r"((?:const\s+)?(?:::)?[\w:]+\*?)(\s+__fastcall\s+)(" + "|".join(map(re.escape, specs)) + r")\(")
    counts = dict.fromkeys(specs, 0)
    for path in pathlib.Path("src").rglob("*"):
        if path.suffix not in (".cpp", ".h"):
            continue
        text = path.read_bytes().decode("utf-8")
        out, at = [], 0
        for match in pattern.finditer(text):
            end, depth = match.end(), 1
            while depth:
                depth += text[end] == "("
                depth -= text[end] == ")"
                end += 1
            spec = specs[match[3]]
            parameters = split_parameters(text[match.end():end - 1])
            for index, new in spec.items():
                if index != "ret":
                    parameters[int(index)] = retype_parameter(parameters[int(index)], new)
            out += [text[at:match.start()], spec.get("ret", match[1]), match[2], match[3], "(", ",".join(parameters), ")"]
            at = end
            counts[match[3]] += 1
        if out:
            new = "".join(out) + text[at:]
            if new != text:
                path.write_bytes(new.encode("utf-8"))
    for name, count in counts.items():
        if count < 1:
            print("not found:", name)
    print(sum(counts.values()), "declarations")


if __name__ == "__main__":
    main()
