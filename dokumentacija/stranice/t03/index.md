(termin-3)=
# Termin 3: projekat `dus_regulator`

Program koji se izvršava na mikrokontroleru meri (očitava) izlazni napon pretvarača i zadatu
referencu. Iz greške, tj. razlike željene i izmerene vrednosti, računa upravljanje (faktor
ispune) i šalje ga nazad na HIL simulator, periodično svakih T = 100 µs. Isti program se koristi za sve pretvarače,
jer svi HIL modeli imaju isto skaliranje signala.

## Redosled rada

1. Preuzeti repozitorijum i otvoriti projekat i model zadatog pretvarača, kako je opisano u
   [README fajlu foldera `T03_regulator`](https://github.com/Konstantin036/dus-lab/tree/main/T03_regulator).
2. Projektovati parametre regulatora za zadati pretvarač po uputstvu za termin na Canvas-u.
3. Pre pisanja funkcije {c:func}`Regulator_PID` pročitati stranicu
   [Jedan korak upravljanja](korak-upravljanja.md): šta program radi svakih T i šta funkcija
   dobija, računa i vraća.
4. Upisati parametre, dopisati jednačine, pokrenuti program na postavci, zatvoriti spregu
   upisom `loop.closed = 1` i snimiti odziv, po
   postupku sa stranice [Rad sa C-HIL okruženjem](rad-sa-postavkom.md). Ako zaštita isključi
   pretvarač, postupak je u odeljku {ref}`Posle greške <posle-greske>`.
5. Zašto je postupak baš takav, objašnjeno je na stranici [Zaštita i redosled rada](zastita.md).

## Šta je potrebno izmeniti

| Šta | Gde |
|---|---|
| parametri regulatora `d0`, `K`, `Ti`, `Td`, `N` | [`main.c`](referenca/main.md), {c:var}`REGULATOR_PARAMS` |
| jednačine regulatora | [`control/regulator.c`](referenca/regulator.md), {c:func}`Regulator_PID` |
| izbor regulatora | [`main.c`](referenca/main.md), jedan poziv u {c:func}`controlStep` |

Parametri se projektuju za zadati pretvarač po uputstvu na Canvas-u i upisuju u
{c:var}`REGULATOR_PARAMS`, a `T`, `dMin` i `dMax` se ne menjaju. Koeficijente regulatora računa
{c:func}`Regulator_init` pri pokretanju programa, pa se oni ne upisuju. U funkciji
{c:func}`Regulator_PID` potrebno je napisati jednačine iz opisa modula
[regulator](referenca/regulator.md). Za zadatak se drugi fajlovi ne menjaju. Perioda odabiranja
i rezolucija A/D i D/A konverzije mogu da se menjaju, ali to nije deo zadatka u terminu 3.
Dodavanje nove varijante regulatora je opisano u odeljku
{ref}`Promena regulatora <promena-regulatora>`.

## Struktura projekta

```text
dus_regulator/
├── main.c                  parametri regulatora i jedan korak upravljanja
├── control/
│   └── regulator.h, .c     regulator: strukture, koeficijenti, Regulator_PID
├── discretization/
│   ├── discretization.h    perioda odabiranja, rezolucija A/D i D/A
│   ├── ad_converter.h, .c  A/D: napon sa HIL-a → broj u programu
│   └── da_converter.h, .c  D/A: broj u programu → napon ka HIL-u
├── board/
│   ├── board.h, .c         pokretanje mikrokontrolera
│   ├── control_loop.h, .c  tajmer koji poziva korak upravljanja svakih T
│   ├── heartbeat.h, .c     signal „program radi“ ka HIL-u (GPIO1)
│   ├── power_stage.h, .c   signal „pretvarač spreman“ sa HIL-a (GPIO61)
│   └── led.h, .c           LED diode
└── device/                 fajlovi iz TI biblioteke C2000Ware, ne menjaju se
```

Na dijagramu strelica označava da modul uključuje (`#include`) zaglavlje modula ka kome
pokazuje, tj. koristi njegove funkcije ili konstante. `main.c` direktno uključuje sve module
osim `heartbeat`, `control/` ne zna ništa o hardveru, a `board/` i `discretization/` ne znaju
ništa o regulatoru. Tajmer iz `control_loop` poziva {c:func}`controlStep` iz `main.c` preko
pokazivača na funkciju, što je objašnjeno na stranici
[Jedan korak upravljanja](korak-upravljanja.md).

```mermaid
flowchart TD
    MAIN["main.c"]
    subgraph CTRL["control/"]
        REG["regulator"]
    end
    subgraph DISCR["discretization/"]
        AD["ad_converter"] --> DISC["discretization.h"]
        DA["da_converter"] --> DISC
    end
    subgraph BRD["board/"]
        LOOP["control_loop"] --> BOARD["board"]
        LOOP --> HB["heartbeat"]
        LED["led"]
        PS["power_stage"]
    end
    TI["C2000Ware"]
    MAIN --> REG
    MAIN --> DISC
    MAIN --> AD
    MAIN --> DA
    MAIN --> LOOP
    MAIN --> BOARD
    MAIN --> LED
    MAIN --> PS
    AD --> TI
    DA --> TI
    BRD --> TI
```

(signali)=
## Signali

| Signal | Pin na HIL-u | Na mikrokontroleru | Skaliranje |
|---|---|---|---|
| izlazni napon `y` | AO1 | [`MCU_AI1`](referenca/ad-converter.md) | `y = 25 × napon na pinu` |
| referenca `r` | AO2 | [`MCU_AI2`](referenca/ad-converter.md) | `r = 25 × napon na pinu` |
| faktor ispune `d` | AI3 | [`MCU_AO3`](referenca/da-converter.md) | `napon na pinu = 3.3 × d` |
| program radi | DI2 | GPIO1 | pin menja stanje svake 1 ms, na SCADA panelu svetli lampica **MCU radi** |
| pretvarač spreman | DO1 | GPIO61 | 1 = PWM radi i meki start je završen, u programu `loop.ready` |

Oznake u koloni „Pin na HIL-u“ su date iz ugla HIL simulatora, pa je izlaz AO1 vezan na A/D ulaz
mikrokontrolera, a D/A izlaz mikrokontrolera na ulaz AI3. Faktori 25 i 3.3 su u `main.c`
konstante `VOLTS_PER_PIN_VOLT` i `DUTY_PIN_VOLTS`. Signali „program radi“ i „pretvarač
spreman“, kao i meki start, objašnjeni su na stranici [Zaštita i redosled rada](zastita.md) i za
njih nije potrebno ništa podešavati.

Sledeća stranica je [Jedan korak upravljanja](korak-upravljanja.md).

```{toctree}
:caption: Uputstva
:hidden:

korak-upravljanja
rad-sa-postavkom
```

```{toctree}
:caption: Objašnjenja
:hidden:

zastita
```

```{toctree}
:caption: Referenca
:hidden:

Pregled modula <referenca/index>
referenca/main
referenca/regulator
referenca/discretization
referenca/ad-converter
referenca/da-converter
referenca/control-loop
referenca/heartbeat
referenca/power-stage
referenca/board
referenca/led
```
