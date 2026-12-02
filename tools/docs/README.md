# Dokumentacija

Sajt dokumentacije pravi se alatom [MkDocs](https://www.mkdocs.org/) sa temom
[Material for MkDocs](https://squidfunk.github.io/mkdocs-material/). Referenca koda pravi se
automatski iz komentara u kodu: Doxygen opisuje kod u XML-u, a `gen_reference.py` od toga
pravi stranice u `docs/t03/referenca/`.

| Fajl | Namena |
|---|---|
| `../../mkdocs.yml` | podešavanja sajta i navigacija |
| `../../docs/` | stranice pisane ručno |
| `Doxyfile` | podešavanja Doxygen-a (samo XML) |
| `gen_reference.py` | stranice reference iz Doxygen XML-a |
| `hooks.py` | pokreće Doxygen i generator pri svakom build-u i proverava da su isečci koda u tekstu jednaki kodu |

## Lokalno

Potrebni su Python 3 i [Doxygen](https://www.doxygen.nl/download.html).

```
pip install -r tools/docs/requirements.txt
mkdocs serve
```

Sajt je na `http://127.0.0.1:8000`. Ako `doxygen` nije u `PATH`-u, putanja se zadaje
promenljivom okruženja `DOXYGEN`.

## Objavljivanje

Posle svakog push-a na `main`, GitHub Actions (`.github/workflows/docs.yml`) prevodi sajt sa
`mkdocs build --strict` i objavljuje ga na GitHub Pages. Build ne prolazi ako postoji
neispravan link ili ako isečak koda u tekstu više ne odgovara kodu.
