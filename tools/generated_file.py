"""Writing generated sources only when they changed.

A rewritten header with the same text still gets a new time stamp, and the
build then compiles everything that includes it again (about 15 minutes)."""


def write(path: str, text: str) -> bool:
    """Writes text (UTF-8, LF) to path unless the file holds it already;
    returns whether it wrote. A file with CRLF counts as different."""
    data = text.encode("utf-8")
    try:
        with open(path, "rb") as f:
            if f.read() == data:
                return False
    except FileNotFoundError:
        pass
    with open(path, "wb") as f:
        f.write(data)
    return True
