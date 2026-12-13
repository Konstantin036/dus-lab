# Digitalni upravljački sistemi – laboratorijske vežbe

**Dokumentacija: [konstantin036.github.io/dus-lab](https://konstantin036.github.io/dus-lab/)**
(otvara se u browser-u, ništa ne treba instalirati)

Materijali za laboratorijske vežbe iz predmeta **Digitalni upravljački sistemi**,
Fakultet tehničkih nauka, Univerzitet u Novom Sadu, školska 2026/2027.

Na vežbama se regulator izvršava na mikrokontroleru TI LAUNCHXL-F28379D, a objekat
upravljanja (DC/DC) pretvarač, se simulira u realnom vremenu na Typhoon HIL404 uređaju.

## Sadržaj

| Termin | Folder | Tema |
|---|---|---|
| 1 | [`T01_instalacija`](T01_instalacija) | C-HIL postavka, instalacija THCC, CCS i C2000Ware |
| 2 | [`T02_model`](T02_model) | Model pretvarača, usrednjavanje, linearizacija, funkcija prenosa |
| 3 | [`T03_regulator`](T03_regulator) | PID regulator, implementacija u jeziku C |
| 4 | – | Integralni wind-up i zaštita od njega |
| 5 | – | Ocenjivanje |

Uputstvo za svaki termin se objavljuje u PDF formatu na Canvas-u predmeta
([canvas.ftn.uns.ac.rs](https://canvas.ftn.uns.ac.rs)). U ovom repozitorijumu nalaze se
opisi termina, a od trećeg termina i projekat za Code Composer Studio i modeli za Typhoon HIL
Control Center. Folder `dokumentacija` sadrži izvorni kod sajta dokumentacije koji je
preporučljivo pogledati zarad boljeg razumevanja.
