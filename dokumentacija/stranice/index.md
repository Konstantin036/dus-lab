# Digitalni upravljački sistemi

Regulacija DC/DC pretvarača na C-HIL postavci: PID regulator napisan u C programskom jeziku se izvršava na mikrokontroleru, a na HIL simulatoru se u realnom vremenu simulira samo model pretvarača kojim regulator upravlja.

Laboratorijske vežbe, školska 2026/2027.

Teorija (modeli pretvarača, projektovanje regulatora, diskretizacija) i zadatak za svaki termin se nalaze u uputstvima na Canvas-u. Ova dokumentacija opisuje kod i rad sa C-HIL postavkom.

## Postavka

Regulator se izvršava na mikrokontroleru **TMS320F28379D** (ploča LAUNCHXL-F28379D), a objekat upravljanja, DC/DC pretvarač, se simulira u realnom vremenu na **Typhoon HIL404** uređaju. Takva postavka se zove *controller-in-the-loop* (C-HIL).

Programi se instaliraju na prvom terminu, po uputstvu sa Canvas-a. Podržane su sledeće verzije:

| Program | Verzija |
|---|---|
| Typhoon HIL Control Center | 2026.4 |
| Code Composer Studio | 21.0.1 |
| C2000Ware | 26.01.00.00 |
| Prevodilac | TI C2000 25.11.1.LTS |

## Termini

| Termin | Tema | Stanje |
|---|---|---|
| 1 | C-HIL postavka. Instalacija THCC, CCS i C2000Ware. | Završen |
| 2 | Model pretvarača. Usrednjavanje, linearizacija, funkcija prenosa. | Završen |
| 3 | [PID regulator, implementacija u C programskom jeziku](t03/index.md) | Tekući |
| 4 | Integralni wind-up i zaštita od njega | Uskoro |
| 5 | Ocenjivanje | Uskoro |

Uputstvo za svaki termin se objavljuje u PDF formatu na [Canvas-u](https://canvas.ftn.uns.ac.rs), u okviru predmeta Digitalni upravljački sistemi, pod stavkom Laboratorijske vežbe.

## Termin 3

Zadatak je u uputstvu za Termin 3 na Canvas-u. Redosled rada na vežbi, od preuzimanja projekta do snimanja odziva, opisan je na stranici [Termin 3: projekat `dus_regulator`](t03/index.md).

[Referenca](t03/referenca/index.md) opisuje funkcije, strukture i makroe svih modula projekta, a skraćenice i stručni izrazi su objašnjeni na stranici [Pojmovi](pojmovi.md).

```{toctree}
:hidden:

Termin 3 <t03/index>
Pojmovi <pojmovi>
```
