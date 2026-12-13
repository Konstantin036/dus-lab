# Izvor sajta dokumentacije

Ovaj folder služi samo za održavanje sajta https://konstantin036.github.io/dus-lab/.
Za rad na vežbama nije potreban.

Sajt pravi se alatom [Sphinx](https://www.sphinx-doc.org/), sa temom
[PyData Sphinx Theme](https://pydata-sphinx-theme.readthedocs.io/). Stranice se pišu u
Markdown-u ([MyST](https://myst-parser.readthedocs.io/)). Referenca koda pravi se automatski iz
komentara u kodu: Doxygen opisuje kod u XML-u, a `gen_reference.py` od toga pravi stranice u
`stranice/t03/referenca/`, sa unosima Sphinx C domena (indeks, sidra i unakrsne veze ka svakoj
funkciji, tipu, makrou i promenljivoj).

| Fajl | Namena |
|---|---|
| `stranice/conf.py` | podešavanja sajta |
| `stranice/` | stranice pisane ručno, navigacija je u `toctree` blokovima |
| `stranice/_static/` | stil (`css/dus.css`), ponašanje (`js/dus.js`), fontovi, slike |
| `stranice/locales/` | natpisi teme na srpskom |
| `alati/Doxyfile` | podešavanja Doxygen-a (samo XML) |
| `alati/gen_reference.py` | stranice reference iz Doxygen XML-a |
| `alati/c2000ware.py` | opis svake pozvane funkcije iz C2000Ware (generator prijavljuje funkciju bez opisa) |
| `alati/dijakritika.py` | dijakritici u tekstu iz komentara koda |
| `alati/ext/dus_docs.py` | Sphinx ekstenzija: pokreće Doxygen i generator, proverava isečke koda, pravi napomene u kodu i oblačiće pojmova |
| `alati/ext/dus_pygments.py` | boje isticanja koda |

## Pisanje

- Veza ka funkciji, tipu ili promenljivoj: ``{c:func}`Regulator_PID` ``,
  ``{c:struct}`Regulator` ``, ``{c:type}`ControlStepFunction` ``, ``{c:var}`REGULATOR_PARAMS` ``.
- Veza ka odeljku: oznaka `(ime)=` iznad naslova, pa ``{ref}`tekst <ime>` ``.
- Isečak koda koji mora biti jednak kodu u projektu:

  ````
  ```{code-block} c
  :caption: T03_regulator/dus_regulator/main.c

  ...
  ```
  ````

  Oznaka `// (n)!` na kraju reda postaje dugme koje prikazuje n-tu stavku liste ispod isečka.
  Listi prethodi red `{.dus-annotations}`.
- Pojmovi: rečnik je u `stranice/pojmovi.md` (direktiva `glossary`). Svaki pojam iz rečnika dobija
  objašnjenje na svim stranicama, bez posebnog označavanja u tekstu.

## Lokalno

Komande se pokreću iz korena repozitorijuma. Potrebni su Python 3 i [Doxygen](https://www.doxygen.nl/download.html).

```
pip install -r dokumentacija/alati/requirements.txt
sphinx-build -E -W --keep-going -b html dokumentacija/stranice dokumentacija/_build/html
python -m http.server -d dokumentacija/_build/html 8000
```

Sajt je na `http://127.0.0.1:8000`. Ako `doxygen` nije u `PATH`-u, putanja se zadaje
promenljivom okruženja `DOXYGEN`. Opcija `-E` prevodi sve stranice iz početka, `-W` pretvara
svako upozorenje u grešku.

## Objavljivanje

Posle svakog push-a na `main`, GitHub Actions (`.github/workflows/docs.yml`) prevodi sajt i
objavljuje ga na GitHub Pages. Build ne prolazi ako postoji neispravna veza, veza ka
nepostojećoj funkciji ili isečak koda koji više ne odgovara kodu.
