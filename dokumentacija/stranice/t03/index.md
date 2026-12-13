(termin-3)=
# Termin 3: projekat `dus_regulator`

Program koji se izvršava na mikrokontroleru meri (očitava) izlazni napon pretvarača, zadatu
referencu, računa upravljanje (faktor ispune) na osnovu greške tj. razlike željene i izmerene
vrednosti i tako izračunato upravljanje šalje nazad na HIL simulator periodično svakih
T = 100 µs. Isti program se koristi za sve pretvarače,
jer svi HIL modeli imaju isto skaliranje signala.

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
└── device/                 fajlovi iz C2000Ware-a, ne menjaju se
```

Moduli zavise samo „naniže": `main.c` koristi sve ostale, `control/` ne zna ništa o hardveru,
a `board/` i `discretization/` ne znaju ništa o regulatoru. Zato se regulator može menjati bez
diranja ostatka programa.

```mermaid
flowchart TD
    MAIN["main.c"] --> REG["control/regulator"]
    MAIN --> AD["discretization/ad_converter"]
    MAIN --> DA["discretization/da_converter"]
    MAIN --> LOOP["board/control_loop"]
    MAIN --> LED["board/led"]
    MAIN --> BOARD["board/board"]
    MAIN --> PS["board/power_stage"]
    AD --> DISC["discretization.h"]
    DA --> DISC
    LOOP --> BOARD
    LOOP --> HB["board/heartbeat"]
    AD --> TI["C2000Ware: driverlib, device"]
    DA --> TI
    LOOP --> TI
    LED --> TI
    HB --> TI
    PS --> TI
    BOARD --> TI
```

## Šta je potrebno izmeniti

| Šta | Gde |
|---|---|
| parametri regulatora `d0`, `K`, `Ti`, `Td`, `N` | `main.c`, {c:var}`REGULATOR_PARAMS` |
| jednačine regulatora | `control/regulator.c`, {c:func}`Regulator_PID` |
| izbor regulatora | `main.c`, jedan poziv u {c:func}`controlStep` |
| perioda odabiranja `SAMPLE_PERIOD_S` | [`discretization.h`](referenca/discretization.md) |
| rezolucija A/D (`AD_BITS`) i D/A (`DA_BITS`) | [`discretization.h`](referenca/discretization.md) |

Ostali fajlovi se ne menjaju. Koeficijenti regulatora se računaju iz parametara i periode
odabiranja, pa je posle svake izmene dovoljno ponovo prevesti projekat.

## Signali

| Signal | HIL | MCU | Skaliranje |
|---|---|---|---|
| izlazni napon `y` | AO1 | `MCU_AI1` | `y = 25 × napon na pinu` |
| referenca `r` | AO2 | `MCU_AI2` | `r = 25 × napon na pinu` |
| faktor ispune `d` | AI3 | `MCU_AO3` | `napon na pinu = 3.3 × d` |
| program radi | DI2 | GPIO1 | pin menja stanje svake 1 ms |
| pretvarač spreman | DO1 | GPIO61 | 1 = PWM radi i meki start je završen |

```{toctree}
:caption: Uputstva
:hidden:

rad-sa-postavkom
```

```{toctree}
:caption: Objašnjenja
:hidden:

korak-upravljanja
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
