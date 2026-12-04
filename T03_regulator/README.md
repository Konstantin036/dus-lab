# Termin 3 – Regulator u jeziku C

Uputstvo za termin objavljeno je kao PDF na Canvas-u predmeta. Ovde se nalazi
projekat za Code Composer Studio, `dus_regulator`, koji se koristi za sve pretvarače.
Opis projekta, objašnjenja i referenca koda su na sajtu
[konstantin036.github.io/dus-lab/t03](https://konstantin036.github.io/dus-lab/t03/).

## Struktura projekta

| Folder / fajl | Sadržaj |
|---|---|
| `main.c` | parametri regulatora i korak upravljanja (A/D, regulator, D/A) |
| `control/` | regulator: `regulator.h` (jednačine i strukture), `regulator.c` |
| `discretization/` | perioda odabiranja, A/D i D/A konverzija |
| `board/` | pokretanje mikrokontrolera, tajmer upravljačke petlje, LED diode, signali „program radi“ i „pretvarač spreman“ |
| `device/` | fajlovi iz C2000Ware-a, ne menjaju se |

## Šta se menja

| Šta | Gde |
|---|---|
| parametri regulatora `d0`, `K`, `Ti`, `Td`, `N` | `main.c`, `REGULATOR_PARAMS` |
| jednačine regulatora | `control/regulator.c`, funkcija `Regulator_PID` |
| izbor regulatora | `main.c`, jedan poziv u funkciji `controlStep()` |
| perioda odabiranja `SAMPLE_PERIOD_S` | `discretization/discretization.h` |
| rezolucija A/D (`AD_BITS`) i D/A (`DA_BITS`) | `discretization/discretization.h` |

Ostali fajlovi se ne menjaju. Koeficijenti `bi`, `cD` i `dD` računaju se iz parametara
i periode odabiranja, pa je posle svake izmene dovoljno ponovo prevesti projekat.

## HIL modeli

Folder `hil_models` sadrži modele pretvarača za THCC. Svaki model ima šemu (`.tse`) i SCADA
panel (`.cus`), sa istim signalima i skaliranjem, pa se program ne menja kada se promeni
pretvarač.

| Folder | Pretvarač | Radna tačka |
|---|---|---:|
| `buck_converter` | spuštač | 24 V |
| `boost_converter` | podizač | 50 V |
| `inverting_buck_boost_converter` | invertujući spuštač-podizač | 36 V |
| `flyback_converter` | flyback | 24 V |
| `four_switch_buck_boost_converter` | spuštač-podizač sa četiri prekidača | 24 V |

Model se otvara u Schematic Editor-u i prevodi (**Compile**), a zatim se u HIL SCADA otvara
panel iz istog foldera i učitava prevedeni model.

## Uvoz projekta

1. Preuzeti repozitorijum (**Code → Download ZIP**) i raspakovati ga u folder čija
   putanja nema razmake ni slova č, ć, š, ž, đ.
2. U CCS-u: **File → Import Projects...**, izabrati folder `T03_regulator/dus_regulator`.
3. **Project → Build Project**. Projekat se prevodi bez grešaka i pre nego što je
   regulator napisan, tada pretvarač radi u otvorenoj sprezi sa `d = d0`.

Projekat očekuje C2000Ware 26.01 u `C:\ti\c2000\C2000Ware_26_01_00_00`. Za drugu
verziju putanje se menjaju u **Project → Properties → Build → C2000 Compiler → Include
Options** i **C2000 Linker → File Search Path**.

## Signali

| Signal | HIL | MCU | Skaliranje |
|---|---|---|---|
| izlazni napon `y` | AO1 | `MCU_AI1` | `y = 25 × napon na pinu` |
| referenca `r` | AO2 | `MCU_AI2` | `r = 25 × napon na pinu` |
| faktor ispune `d` | AI3 | `MCU_AO3` | `napon na pinu = 3.3 × d` |
| program radi | DI2 | GPIO1 | pin menja stanje svake 1 ms |
| pretvarač spreman | DO1 | GPIO61 | 1 = PWM radi i meki start je završen |

Skaliranje je isto u svim HIL modelima, pa se program ne menja kada se promeni pretvarač.

## Rad sa projektom

1. U HIL SCADA otvoriti panel pretvarača, učitati model i pokrenuti simulaciju. Referencu
   postaviti na napon radne tačke.
2. U `main.c` upisati `d0`, `K`, `Ti`, `Td` i `N` iz projektovanja, prevesti projekat
   i pokrenuti ga (**Run → Debug**, zatim **Resume**). Plava LED dioda trepće.
3. Uključiti **PWM Enable**. Lampica **MCU radi** svetli, a napon mekim startom raste do
   radne tačke.
4. U prozor **Expressions** dodati `loop` i `regulator`. Proveriti da su `regulator.bi`,
   `regulator.cD` i `regulator.dD` jednaki izračunatim vrednostima i da je `loop.ready = 1`.
5. U otvorenoj sprezi (`loop.closed = 0`) uporediti `loop.y` sa naponom radne tačke.
6. Upisati `loop.closed = 1`. Crvena LED dioda svetli dok regulator radi.
   Odziv na promenu reference i opterećenja snima se u HIL SCADA (Capture).

Ako zaštita isključi pretvarač (lampica **Prenapon**): otkloniti uzrok, pritisnuti
**RESET**, pa isključiti i ponovo uključiti **PWM Enable**. Regulator za to vreme miruje u
početnom stanju, pa se sprega nastavlja bez udara.

Ako odziv nije zadovoljavajući, parametri se menjaju u `main.c`, a projekat se ponovo
prevodi i učitava, od koraka 2. Detalji o zaštiti i redosledu rada su u dokumentaciji
projekta.

## Promena regulatora

Svaki regulator je posebna funkcija oblika `d = Regulator_xxx(&regulator, r, y)`.

Nova varijanta dodaje se na tri mesta:

1. deklaracija u `control/regulator.h`,
2. funkcija u `control/regulator.c`,
3. poziv u funkciji `controlStep()` u `main.c`.

Šablon za sva tri mesta nalazi se na kraju fajlova `regulator.h` i `regulator.c`.
Nova funkcija koristi postojeće parametre i stanje regulatora, pa se `Regulator_init`
i `Regulator_reset` ne menjaju.
