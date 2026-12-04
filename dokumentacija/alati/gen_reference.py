"""Pravi stranice reference (dokumentacija/stranice/t03/referenca/*.md, MyST) iz Doxygen XML opisa koda.

Za svaku funkciju: deklaracija, parametri, povratna vrednost, odakle se poziva,
sta poziva (funkcije projekta i C2000Ware, sa opisom iz c2000ware.py), mesto definicije i
izvorni kod. Opisi se uzimaju iz komentara u kodu, pa referenca uvek odgovara kodu. Tekst
komentara dobija dijakritike (dijakritika.py), a izvorni kod se prikazuje kakav jeste.

Pokretanje: python dokumentacija/alati/gen_reference.py  (posle doxygen dokumentacija/alati/Doxyfile)
Poziva se automatski pri sphinx-build (dokumentacija/alati/ext/dus_docs.py).
"""
import os
import re
import xml.etree.ElementTree as ET

from c2000ware import DESCRIPTIONS
from dijakritika import restore

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
PROJECT = os.path.join(ROOT, "T03_regulator", "dus_regulator")
XML_DIR = os.path.join(ROOT, "dokumentacija", "_build", "doxygen", "xml")
OUT_DIR = os.path.join(ROOT, "dokumentacija", "stranice", "t03", "referenca")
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
    """Putanja u odnosu na projekat; Doxygen daje putanje u odnosu na koren repozitorijuma."""
    return os.path.relpath(os.path.join(ROOT, path), PROJECT).replace("\\", "/")


_lines = {}


def source_lines(relpath):
    if relpath not in _lines:
        with open(os.path.join(PROJECT, relpath), encoding="utf-8") as fh:
            _lines[relpath] = fh.read().splitlines()
    return _lines[relpath]


def esc(s):
    """MyST (Markdown) escape za tekst iz komentara (formule sa * i _), osim unutar `...`."""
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
            out.append(text_block(code))
            code = []
        if indented:
            head = " ".join(t for t in block if not t.startswith(" "))
            items = "\n".join("- " + esc(t.strip()[2:]) for t in indented)
            out.append(esc(head) + "\n\n" + items)
        else:
            out.append(esc(" ".join(block)))
    if code:
        out.append(text_block(code))
    return out


def text_block(lines):
    """Formule i tabele iz komentara: okvir sa fiksnom sirinom slova, bez dugmeta za kopiranje."""
    return "```{code-block} text\n:class: no-copy\n\n" + "\n".join(lines) + "\n```"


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


# ---------------- pisanje stranica (MyST, Sphinx C domen) ----------------
#
# Svaka funkcija, tip, makro i promenljiva postaje unos Sphinx C domena (c:function,
# c:struct, c:macro ...). Zato Sphinx sam pravi indeks, sidra i unakrsne veze: u tekstu
# {c:func}`Regulator_PID` vodi na opis funkcije, a neispravna veza obara build.

def page_of_member(member, file_page):
    loc = member.find("location")
    for f in (loc.get("file"), loc.get("bodyfile")):
        if f and rel(f) in file_page:
            return file_page[rel(f)]
    return None


def link(name, known):
    return f"{{c:func}}`{name}`" if name in known else f"`{name}`"


def flat(node):
    return re.sub(r"\s+", " ", "".join(node.itertext())).strip() if node is not None else ""


def signature(member):
    mtype = flat(member.find("type")).replace("static ", "")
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


def description(member):
    loc = member.find("location")
    return " ".join(paragraphs(member.find("briefdescription"))) or nearby_comment(
        rel(loc.get("file")), int(loc.get("line")))


def code_dropdown(body, colons=4):
    fence = ":" * colons
    return [f"{fence}{{dropdown}} Izvorni kod", ":icon: code", ":class-container: dus-source", "",
            "```c"] + body + ["```", fence, ""]


def function_section(group, members, known):
    member = documented(group)
    name = member.findtext("name")
    out = [f":::::{{c:function}} {signature(member)}", ""]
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
        rows.append(("Poziva se iz", ", ".join(link(c, known) for c in callers)))
    if callees:
        rows.append(("Poziva", ", ".join(link(c, known) for c in callees)))
    if path:
        rows.append(("Definicija", f"[`{path}`, linija {start}]({SOURCE_URL}{path}#L{start})"))
    if rows:
        out += ["| | |", "|---|---|"] + [f"| **{k}** | {v} |" for k, v in rows] + [""]
    if ti:
        missing = [t for t in ti if t not in DESCRIPTIONS]
        if missing:
            raise KeyError(f"{name}: nema opisa u c2000ware.py za {', '.join(missing)}")
        out += ["| Funkcija iz C2000Ware | Šta radi |", "|---|---|"]
        out += [f"| `{t}` | {DESCRIPTIONS[t]} |" for t in ti] + [""]
    if body:
        out += code_dropdown(body)
    return out + [":::::", ""]


def struct_section(cdef):
    name = cdef.findtext("compoundname")
    out = [f"::::{{c:struct}} {name}", ""]
    out += paragraphs(cdef.find("briefdescription")) + paragraphs(cdef.find("detaileddescription")) + [""]
    out += ["| Polje | Tip | Opis |", "|---|---|---|"]
    for m in cdef.iter("memberdef"):
        out.append(f"| `{m.findtext('name')}` | `{flat(m.find('type'))}` | {description(m)} |")
    return out + ["", "::::", ""]


def enum_section(member):
    name = member.findtext("name")
    out = [f"::::{{c:enum}} {name}", ""]
    out += paragraphs(member.find("briefdescription")) + [""]
    for v in member.findall("enumvalue"):
        out += [f":::{{c:enumerator}} {v.findtext('name')}"]
        desc = " ".join(paragraphs(v.find("briefdescription")))
        out += ["", desc, ":::"] if desc else [":::"]
    return out + ["", "::::", ""]


def typedef_section(member):
    name = member.findtext("name")
    mtype = flat(member.find("type"))
    if mtype.endswith("(*)"):                        # pokazivac na funkciju
        decl = f"{mtype[:-3].strip()} (*{name}){member.findtext('argsstring')}"
    else:
        decl = f"{mtype} {name}"
    out = [f"::::{{c:type}} {decl}", ""]
    out += paragraphs(member.find("briefdescription")) + paragraphs(member.find("detaileddescription"))
    return out + ["", "::::", ""]


def macro_section(member):
    name = member.findtext("name")
    params = [p.findtext("defname") for p in member.findall("param")]
    decl = f"{name}({', '.join(params)})" if member.findall("param") else name
    value = flat(member.find("initializer"))
    out = [f"::::{{c:macro}} {decl}", ""]
    if value:
        out += [f"`{value}`", ""]
    desc = description(member)
    if desc:
        out += [desc, ""]
    return out + ["::::", ""]


SHARED_STATIC_NAMES = set()     # static promenljive sa istim imenom u vise .c fajlova


def variable_section(member):
    name = member.findtext("name")
    mtype = flat(member.find("type"))
    static = "static " if member.get("static") == "yes" and "static" not in mtype else ""
    out = [f"::::{{c:var}} {static}{mtype} {name}{member.findtext('argsstring') or ''}", ""]
    scoped = static and name in SHARED_STATIC_NAMES
    if scoped:
        # static promenljive iz razlicitih .c fajlova smeju imati isto ime: takva promenljiva
        # dobija prostor imena svog fajla u C domenu
        scope = re.sub(r"\W", "_", os.path.splitext(rel(member.find("location").get("file")))[0])
        out = ["```{c:namespace-push} " + scope, "```", ""] + out
    desc = description(member)
    if desc:
        out += [desc, ""]
    out += ["::::", ""]
    if scoped:
        out += ["```{c:namespace-pop}", "```", ""]
    return out


def module_page(slug, title, paths, files, structs, members, known):
    head = files[paths[0]]
    out = [f"(ref-{slug})=", f"# {title}", ""]
    brief = paragraphs(head.find("briefdescription"))
    if brief:
        out += ["{.dus-lead}", brief[0], ""]
    out += ["**Fajlovi:** " + ", ".join(f"[`{p}`]({SOURCE_URL}{p})" for p in paths), ""]
    intro = header_comment(paths[0])
    if intro:
        out += intro[:1] + [""] + sum(([b, ""] for b in intro[1:]), [])

    groups, enums, defines, variables, typedefs = {}, [], [], [], []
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
                elif kind == "typedef":
                    typedefs.append(m)
    is_main = paths[0].endswith("main.c")
    public = [g for g in groups.values() if not is_main and all(m.get("static") != "yes" for m in g)]
    internal = [g for g in groups.values() if g not in public]
    mod_structs = [s for s in structs.values() if rel(s.find("location").get("file")) in paths]

    if public:
        out += ["## Pregled", "", "| Funkcija | Opis |", "|---|---|"]
        for g in public:
            m = documented(g)
            out.append(f"| {link(m.findtext('name'), known)} | "
                       f"{' '.join(paragraphs(m.find('briefdescription')))} |")
        out.append("")
    if mod_structs or enums or typedefs:
        out += ["## Tipovi", ""]
        for s in mod_structs:
            out += struct_section(s)
        for e in enums:
            out += enum_section(e)
        for t in typedefs:
            out += typedef_section(t)
    if defines:
        out += ["## Makroi", ""]
        for m in defines:
            out += macro_section(m)
    if variables:
        out += ["## Promenljive", ""]
        for m in variables:
            out += variable_section(m)
    if public:
        out += ["## Funkcije", ""]
        for g in public:
            out += function_section(g, members, known)
    if internal:
        out += ["## Interne funkcije" if not is_main else "## Funkcije", ""]
        if not is_main:
            out += ["Funkcije označene sa `static` vidljive su samo unutar svog `.c` fajla.", ""]
        for g in internal:
            out += function_section(g, members, known)
    return "\n".join(out).rstrip() + "\n"


def index_page():
    out = ["(referenca)=", "# Referenca", "",
           "{.dus-lead}",
           "Svaka funkcija, struktura, makro i promenljiva projekta, sa parametrima, povratnom "
           "vrednošću, pozivima i izvornim kodom. Stranice se prave iz komentara u kodu pri "
           "svakom prevođenju dokumentacije, pa uvek odgovaraju kodu.", "",
           "| Modul | Fajlovi |", "|---|---|"]
    for slug, title, paths in MODULES:
        out.append(f"| [{title}]({slug}.md) | " + ", ".join(f"`{p}`" for p in paths) + " |")
    # navigacija ka modulima je u dokumentacija/stranice/t03/index.md (toctree, istim redom kao MODULES);
    # modul koji tamo nedostaje obara build (-W)
    return "\n".join(out) + "\n"


def write(path, content):
    """Upis samo kada se sadrzaj promeni, da Sphinx ne prevodi stranice bez potrebe."""
    if os.path.exists(path):
        with open(path, encoding="utf-8") as fh:
            if fh.read() == content:
                return
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(content)


def main():
    files, structs, members = load()
    file_page = {p: slug for slug, _, paths in MODULES for p in paths}
    known = {m.findtext("name") for m in members.values()
             if m.get("kind") == "function" and page_of_member(m, file_page)}
    statics = [m.findtext("name") for m in members.values()
               if m.get("kind") == "variable" and m.get("static") == "yes"]
    SHARED_STATIC_NAMES.clear()
    SHARED_STATIC_NAMES.update(n for n in statics if statics.count(n) > 1)
    os.makedirs(OUT_DIR, exist_ok=True)
    for slug, title, paths in MODULES:
        write(os.path.join(OUT_DIR, slug + ".md"),
              module_page(slug, title, paths, files, structs, members, known))
    write(os.path.join(OUT_DIR, "index.md"), index_page())


if __name__ == "__main__":
    main()
