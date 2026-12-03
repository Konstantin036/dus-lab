"""Pravi stranice reference (docs/t03/referenca/*.md) iz Doxygen XML opisa koda.

Za svaku funkciju: deklaracija, parametri, povratna vrednost, odakle se poziva,
sta poziva (funkcije projekta i C2000Ware, sa opisom iz c2000ware.py), mesto definicije i
izvorni kod. Opisi se uzimaju iz komentara u kodu, pa referenca uvek odgovara kodu. Tekst
komentara dobija dijakritike (dijakritika.py), a izvorni kod se prikazuje kakav jeste.

Pokretanje: python tools/docs/gen_reference.py  (posle doxygen tools/docs/Doxyfile)
Poziva se automatski pri mkdocs build (tools/docs/hooks.py).
"""
import os
import re
import xml.etree.ElementTree as ET

from c2000ware import DESCRIPTIONS
from dijakritika import restore

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
PROJECT = os.path.join(ROOT, "T03_regulator", "dus_regulator")
XML_DIR = os.path.join(ROOT, "build", "doxygen", "xml")
OUT_DIR = os.path.join(ROOT, "docs", "t03", "referenca")
SOURCE_URL = "https://github.com/Konstantin036/dus-lab/blob/main/T03_regulator/dus_regulator/"

# stranica, naslov, fajlovi modula (prvi je zaglavlje)
MODULES = [
    ("main", "Glavni program", ["main.c"]),
    ("regulator", "Regulator", ["control/regulator.h", "control/regulator.c"]),
    ("discretization", "Perioda odabiranja i rezolucija", ["discretization/discretization.h"]),
    ("ad-converter", "A/D konverzija", ["discretization/ad_converter.h", "discretization/ad_converter.c"]),
    ("da-converter", "D/A konverzija", ["discretization/da_converter.h", "discretization/da_converter.c"]),
    ("control-loop", "Upravljačka petlja", ["board/control_loop.h", "board/control_loop.c"]),
    ("heartbeat", "Signal „program radi“", ["board/heartbeat.h", "board/heartbeat.c"]),
    ("power-stage", "Signal „pretvarač spreman“", ["board/power_stage.h", "board/power_stage.c"]),
    ("board", "Ploča", ["board/board.h", "board/board.c"]),
    ("led", "LED diode", ["board/led.h", "board/led.c"]),
]

TI_CALL = re.compile(r"\b((?:ADC|EPWM|GPIO|CPUTimer|Interrupt|SysCtl|Device)_[A-Za-z0-9]+|DEVICE_DELAY_US)\s*\(")
TI_MACRO = re.compile(r"\b(EINT|ERTM|DINT)\b")
TRAILING_COMMENT = re.compile(r"/\*\s*(.*?)\s*\*/")


# ---------------- citanje izvornog koda ----------------

def rel(path):
    return os.path.relpath(path, PROJECT).replace("\\", "/")


_lines = {}


def source_lines(relpath):
    if relpath not in _lines:
        with open(os.path.join(PROJECT, relpath), encoding="utf-8") as fh:
            _lines[relpath] = fh.read().splitlines()
    return _lines[relpath]


def esc(s):
    """Markdown escape za tekst iz komentara (formule sa * i _), osim unutar `...`."""
    parts = s.split("`")
    for i in range(0, len(parts), 2):
        parts[i] = re.sub(r"([*_|<>])", r"\\\1", restore(parts[i]))
    return "`".join(parts)


def nearby_comment(relpath, line):
    """Komentar /* ... */ u istoj liniji ili neposredno iznad deklaracije
    (polja struktura, makroi, promenljive)."""
    lines = source_lines(relpath)
    m = TRAILING_COMMENT.search(lines[line - 1])
    if m:
        return esc(m.group(1))
    k = line - 2
    if k < 0 or not lines[k].rstrip().endswith("*/"):
        return ""
    block = []
    while k >= 0:
        stripped = lines[k].strip()
        if not stripped.startswith("/*") and re.search(r"[;{}]", stripped):
            return ""                       # komentar na kraju linije sa kodom
        block.insert(0, stripped)
        if stripped.startswith("/*"):
            break
        k -= 1
    if not block or not block[0].startswith("/*") or block[0].startswith("/**"):
        return ""
    joined = " ".join(block)
    return esc(re.sub(r"^/\*\s*|\s*\*/$", "", joined).strip())


def header_comment(relpath):
    """Uvodni komentar fajla bez @file i @brief, podeljen na pasuse i blokove."""
    lines = source_lines(relpath)
    if not lines or not lines[0].startswith("/**"):
        return []
    body = []
    for line in lines[1:]:
        if line.strip().startswith("*/"):
            break
        text = line[3:] if line.startswith(" * ") else line.lstrip(" *")
        body.append(text.rstrip())
    while body and (body[0].startswith("@file") or body[0].startswith("@brief") or not body[0]):
        # @brief moze imati nastavak u sledecim linijama
        if body[0].startswith("@brief"):
            body.pop(0)
            while body and body[0] and not body[0].startswith("@"):
                body.pop(0)
            continue
        body.pop(0)
    blocks, cur = [], []
    for text in body + [""]:
        if text:
            cur.append(text)
        elif cur:
            blocks.append(cur)
            cur = []
    out, code = [], []
    for block in blocks:
        indented = [t for t in block if t.startswith(" ")]
        if indented and not all(re.match(r"^\s+- ", t) for t in indented):
            # uzastopni blokovi formula i tabela idu u jedan okvir, bez dugmeta za kopiranje
            code += ([""] if code else []) + [restore(t) for t in block]
            continue
        if code:
            out.append("``` { .text .no-copy }\n" + "\n".join(code) + "\n```")
            code = []
        if indented:
            head = " ".join(t for t in block if not t.startswith(" "))
            items = "\n".join("- " + esc(t.strip()[2:]) for t in indented)
            out.append(esc(head) + "\n\n" + items)
        else:
            out.append(esc(" ".join(block)))
    if code:
        out.append("``` { .text .no-copy }\n" + "\n".join(code) + "\n```")
    return out


def body_of(member):
    loc = member.find("location")
    if loc is None or loc.get("bodyfile") is None or loc.get("bodystart") is None:
        return None, None, None
    path = rel(loc.get("bodyfile"))
    start, end = int(loc.get("bodystart")), int(loc.get("bodyend"))
    return path, start, source_lines(path)[start - 1:end]


# ---------------- Doxygen XML ----------------

def text(node):
    """Tekst opisa; parametri i povratna vrednost se ne ukljucuju."""
    if node is None:
        return ""
    parts = [node.text or ""]
    for child in node:
        if child.tag in ("parameterlist", "simplesect"):
            pass
        elif child.tag == "computeroutput":
            parts.append("`" + text(child) + "`")
        elif child.tag == "linebreak":
            parts.append("\n")
        else:
            parts.append(text(child))
        parts.append(child.tail or "")
    return "".join(parts)


def paragraphs(node):
    if node is None:
        return []
    out = []
    for para in node.findall("para"):
        t = re.sub(r"[ \t]+", " ", text(para)).strip()
        if t:
            out.append(esc(t))
    return out


def params_of(member):
    docs = {}
    for item in member.iter("parameteritem"):
        name = item.find("parameternamelist/parametername")
        desc = item.find("parameterdescription")
        if name is not None:
            docs[name.text] = " ".join(paragraphs(desc))
    out = []
    for p in member.findall("param"):
        ptype = re.sub(r"\s+", " ", "".join(p.find("type").itertext())).strip() if p.find("type") is not None else ""
        pname = p.findtext("declname") or ""
        if ptype == "void" and not pname:
            continue
        out.append((pname, ptype, docs.get(pname, "")))
    return out


def returns_of(member):
    for s in member.iter("simplesect"):
        if s.get("kind") == "return":
            return " ".join(paragraphs(s))
    return ""


def load():
    files, structs, members = {}, {}, {}
    index = ET.parse(os.path.join(XML_DIR, "index.xml")).getroot()
    for comp in index.findall("compound"):
        kind = comp.get("kind")
        if kind not in ("file", "struct"):
            continue
        root = ET.parse(os.path.join(XML_DIR, comp.get("refid") + ".xml")).getroot()
        cdef = root.find("compounddef")
        loc = cdef.find("location")
        if kind == "file":
            files[rel(loc.get("file"))] = cdef
        else:
            structs[cdef.findtext("compoundname")] = cdef
        for m in cdef.iter("memberdef"):
            members.setdefault(m.get("id"), m)
    return files, structs, members


# ---------------- pisanje stranica ----------------

def anchor(name):
    return name


def page_of_member(member, file_page):
    loc = member.find("location")
    for f in (loc.get("file"), loc.get("bodyfile")):
        if f and rel(f) in file_page:
            return file_page[rel(f)]
    return None


def link(name, func_page, here):
    page = func_page.get(name)
    if page is None:
        return f"`{name}`"
    target = f"#{anchor(name)}" if page == here else f"{page}.md#{anchor(name)}"
    return f"[`{name}`]({target})"


def signature(member):
    mtype = re.sub(r"\s+", " ", "".join(member.find("type").itertext())).strip()
    mtype = mtype.replace("static ", "")
    static = "static " if member.get("static") == "yes" else ""
    return f"{static}{mtype} {member.findtext('name')}{member.findtext('argsstring')}"


def documented(group):
    """Clan sa opisom (deklaracija u .h); ako ga nema, prvi."""
    for m in group:
        if paragraphs(m.find("briefdescription")) or paragraphs(m.find("detaileddescription")):
            return m
    return group[0]


def related(group, tag, members):
    names = []
    own = group[0].findtext("name")
    for m in group:
        for r in m.findall(tag):
            other = members.get(r.get("refid"))
            if other is not None and other.get("kind") == "function":
                n = other.findtext("name")
                if n != own and n not in names:
                    names.append(n)
    return names


def function_section(group, members, func_page, here):
    member = documented(group)
    name = member.findtext("name")
    out = [f"### `{name}` {{ #{anchor(name)} }}", "", "```c", signature(member) + ";", "```", ""]
    out += paragraphs(member.find("briefdescription")) + [""]
    detail = paragraphs(member.find("detaileddescription"))
    if detail:
        out += detail + [""]
    params = params_of(member)
    if any(d for _, _, d in params):
        out += ["| Parametar | Tip | Opis |", "|---|---|---|"]
        out += [f"| `{n}` | `{t}` | {d} |" for n, t, d in params]
        out.append("")
    ret = returns_of(member)
    if ret:
        out += [f"**Vraća:** {ret}", ""]

    callers = related(group, "referencedby", members)
    callees = related(group, "references", members)
    path, start, body = None, None, None
    for m in group:
        path, start, body = body_of(m)
        if body:
            break
    ti, seen = [], set()
    for line in body or []:
        for m in list(TI_CALL.finditer(line)) + list(TI_MACRO.finditer(line)):
            if m.group(1) not in seen:
                seen.add(m.group(1))
                ti.append(m.group(1))
    rows = []
    if callers:
        rows.append(("Poziva se iz", ", ".join(link(c, func_page, here) for c in callers)))
    if callees:
        rows.append(("Poziva", ", ".join(link(c, func_page, here) for c in callees)))
    if path:
        rows.append(("Definicija", f"[`{path}`, linija {start}]({SOURCE_URL}{path}#L{start})"))
    if rows:
        out += ["| | |", "|---|---|"] + [f"| **{k}** | {v} |" for k, v in rows] + [""]
    if ti:
        missing = [t for t in ti if t not in DESCRIPTIONS]
        if missing:
            raise KeyError(f"{name}: nema opisa u c2000ware.py za {', '.join(missing)}")
        out += ["**Funkcije iz C2000Ware**", "", "| Funkcija | Šta radi |", "|---|---|"]
        out += [f"| `{t}` | {DESCRIPTIONS[t]} |" for t in ti] + [""]
    if body:
        out += ['??? example "Izvorni kod"', "", "    ```c"]
        out += ["    " + line if line else "" for line in body]
        out += ["    ```", ""]
    return out


def struct_section(cdef):
    name = cdef.findtext("compoundname")
    out = [f"### `{name}` {{ #{anchor(name)} }}", ""]
    out += paragraphs(cdef.find("briefdescription")) + paragraphs(cdef.find("detaileddescription")) + [""]
    out += ["| Polje | Tip | Opis |", "|---|---|---|"]
    for m in cdef.iter("memberdef"):
        loc = m.find("location")
        desc = " ".join(paragraphs(m.find("briefdescription"))) or nearby_comment(rel(loc.get("file")),
                                                                                int(loc.get("line")))
        mtype = re.sub(r"\s+", " ", "".join(m.find("type").itertext())).strip()
        out.append(f"| `{m.findtext('name')}` | `{mtype}` | {desc} |")
    return out + [""]


def enum_section(member):
    name = member.findtext("name")
    out = [f"### `{name}` {{ #{anchor(name)} }}", ""]
    out += paragraphs(member.find("briefdescription")) + [""]
    values = [v.findtext("name") for v in member.findall("enumvalue")]
    out += ["Vrednosti: " + ", ".join(f"`{v}`" for v in values), ""]
    return out


def module_page(slug, title, paths, files, structs, members, func_page):
    head = files[paths[0]]
    out = [f"# {title}", ""]
    brief = paragraphs(head.find("briefdescription"))
    if brief:
        out += [f"*{brief[0]}*", ""]
    out += ["**Fajlovi:** " + ", ".join(f"[`{p}`]({SOURCE_URL}{p})" for p in paths), ""]
    intro = header_comment(paths[0])
    if intro:
        out += intro[:1] + [""] + sum(([b, ""] for b in intro[1:]), [])

    groups, enums, defines, variables = {}, [], [], []
    seen = set()
    for p in paths:
        for sect in files[p].findall("sectiondef"):
            for m in sect.findall("memberdef"):
                if m.get("id") in seen:
                    continue
                seen.add(m.get("id"))
                kind = m.get("kind")
                if kind == "function":
                    groups.setdefault(m.findtext("name"), []).append(m)
                elif kind == "enum":
                    enums.append(m)
                elif kind == "define":
                    defines.append(m)
                elif kind == "variable":
                    variables.append(m)
    is_main = paths[0].endswith("main.c")
    public = [g for g in groups.values() if not is_main and all(m.get("static") != "yes" for m in g)]
    internal = [g for g in groups.values() if g not in public]
    mod_structs = [s for s in structs.values() if rel(s.find("location").get("file")) in paths]

    if public:
        out += ["## Funkcije", "", "| Funkcija | Opis |", "|---|---|"]
        for g in public:
            m = documented(g)
            out.append(f"| [`{m.findtext('name')}`](#{anchor(m.findtext('name'))}) | "
                       f"{' '.join(paragraphs(m.find('briefdescription')))} |")
        out.append("")
    if mod_structs or enums:
        out += ["## Tipovi", ""]
        for s in mod_structs:
            out += struct_section(s)
        for e in enums:
            out += enum_section(e)
    if defines:
        out += ["## Makroi", "", "| Makro | Vrednost | Opis |", "|---|---|---|"]
        for m in defines:
            loc = m.find("location")
            value = re.sub(r"\s+", " ", "".join(m.find("initializer").itertext())).strip() \
                if m.find("initializer") is not None else ""
            desc = " ".join(paragraphs(m.find("briefdescription"))) or nearby_comment(
                rel(loc.get("file")), int(loc.get("line")))
            out.append(f"| `{m.findtext('name')}` | `{value}` | {desc} |")
        out.append("")
    if variables:
        out += ["## Promenljive", "", "| Promenljiva | Tip | Opis |", "|---|---|---|"]
        for m in variables:
            loc = m.find("location")
            mtype = re.sub(r"\s+", " ", "".join(m.find("type").itertext())).strip()
            desc = " ".join(paragraphs(m.find("briefdescription"))) or nearby_comment(
                rel(loc.get("file")), int(loc.get("line")))
            out.append(f"| `{m.findtext('name')}` | `{mtype}` | {desc} |")
        out.append("")
    if public:
        out += ["## Opis funkcija", ""]
        for m in public:
            out += function_section(m, members, func_page, slug)
    if internal:
        out += ["## Interne funkcije" if not paths[0].endswith("main.c") else "## Funkcije", ""]
        if not paths[0].endswith("main.c"):
            out += ["Funkcije označene sa `static` vidljive su samo unutar svog `.c` fajla.", ""]
        for m in internal:
            out += function_section(m, members, func_page, slug)
    return "\n".join(out).rstrip() + "\n"


def main():
    files, structs, members = load()
    file_page = {p: slug for slug, _, paths in MODULES for p in paths}
    func_page = {}
    for m in members.values():
        if m.get("kind") == "function":
            page = page_of_member(m, file_page)
            if page and m.findtext("name") not in func_page:
                func_page[m.findtext("name")] = page
    os.makedirs(OUT_DIR, exist_ok=True)
    for slug, title, paths in MODULES:
        with open(os.path.join(OUT_DIR, slug + ".md"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(module_page(slug, title, paths, files, structs, members, func_page))


if __name__ == "__main__":
    main()
