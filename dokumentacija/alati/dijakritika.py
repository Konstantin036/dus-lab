"""Vraca dijakritike u tekst iz komentara koda pri pravljenju reference.

Komentari u kodu pisu se bez dijakritika (ASCII), jer ih tako ispravno prikazuje svaki
editor i prevodilac. Na sajtu se isti tekst prikazuje sa dijakriticima. Recnik sadrzi samo
reci iz komentara kojima su dijakritici potrebni; nepoznate reci ostaju kakve jesu.
Kada nova rec u komentaru treba dijakritike, dodaje se ovde.
"""
import re

WORDS = {
    "azurira": "ažurira", "brise": "briše", "brisu": "brišu", "brojac": "brojač",
    "brojaca": "brojača", "ceka": "čeka", "cekanja": "čekanja", "cekanje": "čekanje",
    "cije": "čije", "cita": "čita", "citanje": "čitanje", "cuva": "čuva", "dodje": "dođe",
    "drzi": "drži", "fabricke": "fabričke", "granicna": "granična", "granicne": "granične",
    "greska": "greška", "gresku": "grešku", "inace": "inače", "iskljucen": "isključen",
    "iskljucuje": "isključuje", "izmedju": "između", "izracunate": "izračunate",
    "izvrsava": "izvršava", "izvrsavaju": "izvršavaju", "izvrsen": "izvršen",
    "jednacina": "jednačina", "jednacine": "jednačine", "kasnjenje": "kašnjenje", "kaze": "kaže",
    "korisnicka": "korisnička", "korisnicke": "korisničke", "krece": "kreće",
    "mnozenja": "množenja", "moze": "može", "nacin": "način", "najblizi": "najbliži",
    "najnizi": "najniži", "najveca": "najveća", "najveci": "najveći", "navise": "naviše",
    "nista": "ništa", "niza": "niža", "obican": "običan", "obradjuje": "obrađuje",
    "odbaceni": "odbačeni", "odredjuje": "određuje", "ogranicava": "ograničava",
    "ogranicen": "ograničen", "ogranicenje": "ograničenje", "operisu": "operišu",
    "osvezava": "osvežava", "otkljucava": "otključava", "ozicenje": "ožičenje",
    "periodicno": "periodično", "ploci": "ploči", "pocetka": "početka", "pocetku": "početku",
    "pocetno": "početno", "pocetnog": "početnog", "pocetnom": "početnom", "pocinje": "počinje", "podesava": "podešava",
    "podesavaju": "podešavaju", "podesavanje": "podešavanje", "podesen": "podešen",
    "podeseni": "podešeni", "pojacanje": "pojačanje", "pokazivac": "pokazivač",
    "pokrece": "pokreće", "potvrdjena": "potvrđena", "potvrdjuje": "potvrđuje",
    "pracenja": "praćenja", "pracenje": "praćenje", "prekidac": "prekidač",
    "preracunava": "preračunava", "pretvarac": "pretvarač", "pretvaraca": "pretvarača",
    "pretvarace": "pretvarače", "racuna": "računa", "racunaju": "računaju",
    "racunanja": "računanja", "racunari": "računari", "racunaru": "računaru", "sadrzi": "sadrži",
    "salje": "šalje", "sledece": "sledeće", "sledeceg": "sledećeg", "sledeci": "sledeći",
    "slucajnog": "slučajnog", "sluzi": "služi", "sta": "šta", "stize": "stiže", "stizu": "stižu",
    "tacke": "tačke", "tacki": "tački", "tacno": "tačno", "trazi": "traži", "trepce": "trepće",
    "ucestanost": "učestanost", "ucestanosti": "učestanosti", "ucitava": "učitava",
    "ucitavanje": "učitavanje", "ugasena": "ugašena", "ugasene": "ugašene", "ugrozen": "ugrožen",
    "ukljucen": "uključen", "ukljucena": "uključena", "ukljucene": "uključene",
    "ukljucenja": "uključenja", "ukljucuje": "uključuje", "uticu": "utiču", "vaze": "važe",
    "vazi": "važi", "veci": "veći", "vise": "više", "vraca": "vraća", "vuce": "vuče",
    "zadrske": "zadrške", "zadrzan": "zadržan", "zadrzao": "zadržao",
    "zajednickim": "zajedničkim", "zakljucane": "zaključane", "zaokruzen": "zaokružen",
    "zaokruzuje": "zaokružuje", "zapamceno": "zapamćeno", "zasicenja": "zasićenja",
    "zasicenje": "zasićenje", "zastita": "zaštita", "zastite": "zaštite", "zavrsen": "završen", "zavrsi": "završi",
    "zavrsenog": "završenog", "zeljeni": "željeni",
    "duze": "duže", "duzeg": "dužeg", "mnozi": "množi", "pise": "piše", "pocinju": "počinju",
    "sledecem": "sledećem", "sluze": "služe", "sto": "što", "vezbi": "vežbi",
    "zavrsenih": "završenih", "znaci": "znači",
    "napise": "napiše", "najvise": "najviše", "priblizno": "približno",
    "podesavanja": "podešavanja", "upravljacka": "upravljačka", "vece": "veće",
}

_WORD = re.compile(r"[A-Za-z]+")
# jedinice i navodnici, kao na ostalim stranicama
_TYPO = [
    (re.compile(r"(?<=\d) us\b"), " µs"),
    (re.compile(r"(?<=\d) kOhm\b"), " kΩ"),
    (re.compile(r'"([^"]+)"'), "„\\1“"),
]


def _fix(match):
    word = match.group(0)
    new = WORDS.get(word.lower())
    if new is None:
        return word
    if word.isupper() and len(word) > 1:
        return new.upper()
    if word[0].isupper():
        return new[0].upper() + new[1:]
    return new


def restore(text):
    """Dijakritici u reci iz recnika; tekst izmedju ` ` (kod) ostaje kakav jeste."""
    parts = text.split("`")
    for i in range(0, len(parts), 2):
        parts[i] = _WORD.sub(_fix, parts[i])
        for pattern, new in _TYPO:
            parts[i] = pattern.sub(new, parts[i])
    return "`".join(parts)
