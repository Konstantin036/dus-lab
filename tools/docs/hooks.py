"""MkDocs hook: pre build-a pokrece Doxygen i pravi stranice reference, a pri build-u
proverava da su isecci koda u tekstu jednaki kodu u projektu."""
import os
import re
import subprocess
import sys

from mkdocs.exceptions import PluginError

sys.path.insert(0, os.path.dirname(__file__))
import gen_reference  # noqa: E402

CODE_BLOCK = re.compile(r'^```c title="([^"]+)"\n(.*?)\n```', re.M | re.S)
ANNOTATION = re.compile(r"\s*// \(\d+\)!$")


def on_pre_build(config, **kwargs):
    doxygen = os.environ.get("DOXYGEN", "doxygen")
    os.makedirs(os.path.join(gen_reference.ROOT, "build", "doxygen"), exist_ok=True)
    subprocess.run([doxygen, os.path.join("tools", "docs", "Doxyfile")], cwd=gen_reference.ROOT, check=True)
    gen_reference.main()


def on_page_markdown(markdown, page, config, files, **kwargs):
    """Isecak sa title="putanja" mora postojati u tom fajlu, red po red (bez oznaka napomena)."""
    for path, code in CODE_BLOCK.findall(markdown):
        with open(os.path.join(gen_reference.ROOT, path), encoding="utf-8") as fh:
            source = fh.read().replace("\r\n", "\n")
        snippet = "\n".join(ANNOTATION.sub("", line) for line in code.split("\n"))
        if snippet not in source:
            raise PluginError(f"{page.file.src_path}: isecak iz {path} vise ne odgovara kodu")
    return markdown
