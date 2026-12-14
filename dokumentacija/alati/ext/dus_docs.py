"""Sphinx ekstenzija sajta dokumentacije.

1. Referenca koda: pre citanja stranica pokrece Doxygen (XML) i gen_reference.py, koji pravi
   stranice dokumentacija/stranice/t03/referenca/*.md sa unosima Sphinx C domena.
2. Isecci koda: blok ```{code-block} c sa opcijom :caption: putanja mora postojati u tom
   fajlu, red po red. Inace build ne prolazi, pa tekst ne moze da zastari u odnosu na kod.
3. Napomene u kodu: oznaka // (n)! na kraju reda u isecku postaje numerisano dugme koje
   pokazuje n-tu stavku liste ispod isecka (lista ima klasu dus-annotations).
4. Pojmovi: skracenice iz recnika (dokumentacija/stranice/pojmovi.md) dobijaju objasnjenje na svakom mestu u
   tekstu, sem u naslovima, kodu i vezama.
"""
import os
import re
import subprocess
import sys

from docutils import nodes
from sphinx.transforms import SphinxTransform
from sphinx.util import logging

HERE = os.path.dirname(__file__)
sys.path.insert(0, os.path.dirname(HERE))
import gen_reference  # noqa: E402

logger = logging.getLogger(__name__)

ROOT = gen_reference.ROOT

# ---- 1. referenca --------------------------------------------------------------------------


def build_reference(app):
    doxygen = os.environ.get("DOXYGEN", "doxygen")
    os.makedirs(os.path.join(ROOT, "dokumentacija", "_build", "doxygen"), exist_ok=True)
    try:
        subprocess.run([doxygen, os.path.join("dokumentacija", "alati", "Doxyfile")], cwd=ROOT, check=True)
    except FileNotFoundError:
        raise RuntimeError("Doxygen nije pronadjen: instalirati ga ili zadati putanju u DOXYGEN")
    gen_reference.main()


# ---- 2. isecci koda --------------------------------------------------------------------------

SNIPPET = re.compile(r"^```\{code-block\} c\n((?::[\w-]+:[^\n]*\n)*)\n(.*?)\n```", re.M | re.S)
CAPTION = re.compile(r"^:caption:\s*(\S+)\s*$", re.M)
MARKER = re.compile(r"\s*// \(\d+\)!$")


def check_snippets(app, docname, source):
    text = source[0].replace("\r\n", "\n")
    for options, code in SNIPPET.findall(text):
        m = CAPTION.search(options)
        if not m:
            continue
        path = os.path.join(ROOT, m.group(1))
        if not os.path.isfile(path):
            logger.warning(f"isecak: fajl {m.group(1)} ne postoji", location=docname)
            continue
        with open(path, encoding="utf-8") as fh:
            original = fh.read().replace("\r\n", "\n")
        snippet = "\n".join(MARKER.sub("", line) for line in code.split("\n"))
        if snippet not in original:
            logger.warning(f"isecak iz {m.group(1)} vise ne odgovara kodu", location=docname)


# ---- 3. napomene u kodu ----------------------------------------------------------------------

ANN_HTML = re.compile(r'(<span class="w">\s*</span>)?<span class="c1">//\s\((\d+)\)!</span>')


def annotations(app, pagename, templatename, context, doctree):
    body = context.get("body")
    if body and "!</span>" in body:
        context["body"] = ANN_HTML.sub(
            lambda m: f'<button type="button" class="dus-ann" data-ann="{m.group(2)}" '
                      f'aria-label="Napomena {m.group(2)}">{m.group(2)}</button>', body)


# ---- 4. pojmovi ------------------------------------------------------------------------------

GLOSSARY_PAGE = "pojmovi"


def read_glossary():
    """Pojam -> objasnjenje, iz direktive glossary u dokumentacija/stranice/pojmovi.md."""
    with open(os.path.join(ROOT, "dokumentacija", "stranice", GLOSSARY_PAGE + ".md"), encoding="utf-8") as fh:
        text = fh.read()
    m = re.search(r"^```\{glossary\}\n(.*?)^```", text, re.M | re.S)
    terms, current = {}, None
    for line in (m.group(1) if m else "").splitlines():
        if line and not line[0].isspace() and not line.startswith(":"):
            current = line.strip()
            terms[current] = ""
        elif current and line.strip():
            terms[current] = (terms[current] + " " + line.strip()).strip()
    # objasnjenje u oblaciću je obican tekst
    return {k: re.sub(r"[*`]", "", v) for k, v in terms.items()}


SKIP = (nodes.literal, nodes.literal_block, nodes.title, nodes.reference, nodes.abbreviation,
        nodes.term, nodes.raw, nodes.FixedTextElement)


class Abbreviations(SphinxTransform):
    default_priority = 900

    def apply(self):
        if self.env.docname == GLOSSARY_PAGE:
            return
        terms = self.env.app.dus_terms
        if not terms:
            return
        pattern = re.compile(r"(?<![\w/-])(" + "|".join(
            re.escape(t) for t in sorted(terms, key=len, reverse=True)) + r")(?![\w/-])")
        for text in list(self.document.findall(nodes.Text)):
            parent = text.parent
            if parent is None or any(isinstance(a, SKIP) for a in _ancestors(text)):
                continue
            if "desc_signature" in type(parent).__name__:
                continue
            value = str(text)
            if not pattern.search(value):
                continue
            new, pos = [], 0
            for m in pattern.finditer(value):
                new.append(nodes.Text(value[pos:m.start()]))
                new.append(nodes.abbreviation(m.group(1), m.group(1), explanation=terms[m.group(1)]))
                pos = m.end()
            new.append(nodes.Text(value[pos:]))
            parent.replace(text, [n for n in new if not (isinstance(n, nodes.Text) and not str(n))])


def _ancestors(node):
    node = node.parent
    while node is not None:
        yield node
        node = node.parent


def load_terms(app):
    app.dus_terms = read_glossary()


def setup(app):
    app.connect("builder-inited", build_reference)
    app.connect("builder-inited", load_terms)
    app.connect("source-read", check_snippets)
    app.connect("html-page-context", annotations)
    app.add_transform(Abbreviations)
    return {"version": "1.0", "parallel_read_safe": True, "parallel_write_safe": True}
