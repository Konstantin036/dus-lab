# Digitalni upravljački sistemi – laboratorijske vežbe

**Dokumentacija: [konstantin036.github.io/dus-lab](https://konstantin036.github.io/dus-lab/)**
(otvara se u web pregledaču, nije potrebno ništa instalirati)

Materijali za laboratorijske vežbe iz predmeta **Digitalni upravljački sistemi**,
Fakultet tehničkih nauka, Univerzitet u Novom Sadu, školska 2026/2027.

Na vežbama se regulator izvršava na mikrokontroleru TI LAUNCHXL-F28379D, a objekat
upravljanja (DC/DC pretvarač) se simulira u realnom vremenu na Typhoon HIL404 uređaju.

## Sadržaj

| Termin | Folder | Tema |
|---|---|---|
| 1 | [`T01_instalacija`](T01_instalacija) | C-HIL postavka, instalacija THCC, CCS i C2000Ware |
| 2 | [`T02_model`](T02_model) | Model pretvarača, usrednjavanje, linearizacija, funkcija prenosa |
| 3 | [`T03_regulator`](T03_regulator) | PID regulator, implementacija u C programskom jeziku |
| 4 | [`T04_anti_windup`](T04_anti_windup) | Postupak protiv nagomilavanja integralnog dejstva (anti-windup) |
| 5 | – | Ocenjivanje |

Uputstvo za svaki termin se objavljuje u PDF formatu na Canvas-u predmeta
([canvas.ftn.uns.ac.rs](https://canvas.ftn.uns.ac.rs)). U ovom repozitorijumu nalaze se
opisi termina, a od trećeg termina i projekat za Code Composer Studio i modeli za Typhoon HIL
Control Center. Folder `dokumentacija` sadrži izvorni kod sajta dokumentacije. Sajt je
preporučljivo pogledati zarad boljeg razumevanja.

## Termin 3

Redosled rada na vežbi je opisan na stranici
[Termin 3: projekat `dus_regulator`](https://konstantin036.github.io/dus-lab/t03/).
