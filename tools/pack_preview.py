#!/usr/bin/env python3
"""Genera preview/index.html (autocontenido) a partir de preview/src y Resources."""
import base64, pathlib, re
root = pathlib.Path(__file__).resolve().parent.parent
def load(m):
    name = m.group(1)
    if name.endswith(".js"):
        return (root / "preview/src" / name).read_text(encoding="utf-8")
    return base64.b64encode((root / "Resources" / name).read_bytes()).decode()
html = (root / "preview/src/template.html").read_text(encoding="utf-8")
out = re.sub(r"\{\{([\w.-]+)\}\}", load, html)
(root / "preview/index.html").write_text(out, encoding="utf-8")
print("preview/index.html", len(out) // 1024, "KB")
