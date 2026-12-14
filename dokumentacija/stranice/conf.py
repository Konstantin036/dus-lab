"""Podešavanja sajta dokumentacije (Sphinx).

Prevođenje: sphinx-build -W -b html docs site   (iz korena repozitorijuma)
Opis alata i lokalnog pregleda: dokumentacija/alati/README.md
"""
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "dokumentacija", "alati", "ext"))

# ---- projekat --------------------------------------------------------------------------
project = "Digitalni upravljački sistemi"
author = "Fakultet tehničkih nauka, Univerzitet u Novom Sadu"
copyright = "Fakultet tehničkih nauka, Univerzitet u Novom Sadu"
language = "sr@latin"
locale_dirs = ["locales"]

REPO = "https://github.com/Konstantin036/dus-lab"

extensions = [
    "myst_parser",
    "sphinx_design",
    "sphinx_copybutton",
    "sphinxcontrib.mermaid",
    "sphinx_last_updated_by_git",
    "dus_docs",                       # dokumentacija/alati/ext: referenca iz koda, provere, pojmovi
]

exclude_patterns = ["_build", "locales"]
root_doc = "index"

# Svako upozorenje obara build (-W): neispravna veza, nepoznata funkcija, isečak koji ne
# odgovara kodu. nitpicky proverava i veze ka tipovima u deklaracijama funkcija.
nitpicky = True
nitpick_ignore_regex = [
    # standardni tipovi i tipovi iz C2000Ware, nisu deo projekta
    ("c:identifier", r"u?int(8|16|32|64)_t|bool|size_t"),
    ("c:identifier", r"(ADC|EPWM|GPIO|SysCtl)_\w+"),
]

# ---- MyST (Markdown) ---------------------------------------------------------------------
myst_enable_extensions = [
    "colon_fence",       # ::: direktive
    "attrs_block",       # {.klasa} iznad pasusa
    "attrs_inline",
    "deflist",
    "fieldlist",
    "substitution",
    "dollarmath",
]
myst_heading_anchors = 3
myst_fence_as_directive = ["mermaid"]

# ---- C domen -----------------------------------------------------------------------------
primary_domain = "c"
highlight_language = "c"
c_id_attributes = ["__interrupt"]
add_function_parentheses = True

# ---- izgled ------------------------------------------------------------------------------
# Tema Read the Docs u osnovnom izgledu; sajt dodaje samo znak i boju zaglavlja iz znaka.
NAVY = "#16202c"

html_theme = "sphinx_rtd_theme"
html_theme_options = {
    "style_nav_header_background": NAVY,
}
html_logo = "_static/img/logo-dark.svg"
html_title = project
html_short_title = "DUS"
html_baseurl = os.environ.get("SITE_URL", "https://konstantin036.github.io/dus-lab/")
html_static_path = ["_static"]
html_css_files = ["css/funkcije.css", "css/postavka3d.css"]
html_js_files = ["js/dus.js", ("js/postavka3d.js", {"type": "module"})]
html_favicon = "_static/img/favicon.svg"
html_show_sphinx = False
html_show_sourcelink = False
html_copy_source = False
html_last_updated_fmt = "%d. %m. %Y."

html_context = {
    "github_user": "Konstantin036",
    "github_repo": "dus-lab",
    "github_version": "main",
    "doc_path": "dokumentacija/stranice",
}

# ---- dodaci ------------------------------------------------------------------------------
copybutton_selector = "div:not(.no-copy) > div.highlight > pre"
copybutton_exclude = ".linenos, .dus-ann"

mermaid_version = "11.12.1"
mermaid_light_theme = "neutral"
mermaid_dark_theme = "neutral"      # tema nema tamni režim
mermaid_init_config = {
    "startOnLoad": False,
    # ID dijagrama kao redni broj: podrazumevani ID je Date.now(), pa dva dijagrama iscrtana u istoj
    # milisekundi dobiju isti ID i drugi ostane prazan (dijagram stanja na strani Zaštita)
    "deterministicIds": True,
    "fontFamily": "system-ui, sans-serif",
    # Redovi u čvorovima se zadaju ručno (<br/>). Automatsko prelamanje (podrazumevano na 200 px)
    # u nekim browser-ima ne prelomi tekst, a okvir ostane širok 200 px, pa tekst izađe iz okvira.
    # Sa većom širinom Mermaid ne prelama sam, nego okvir pravi po izmerenoj širini teksta.
    "flowchart": {"curve": "basis", "padding": 12, "wrappingWidth": 400},
    "state": {"wrappingWidth": 400},
    "sequence": {"actorMargin": 24, "width": 120, "messageFontSize": 15, "actorFontSize": 15,
                 "noteFontSize": 15, "mirrorActors": False},
}

git_last_updated_timezone = "Europe/Belgrade"
