# Digitalni upravljački sistemi

Regulacija DC/DC pretvarača na C-HIL postavci: PID regulator napisan u C programskom jeziku se izvršava na mikrokontroleru, a na HIL simulatoru se u realnom vremenu simulira samo model pretvarača kojim regulator upravlja.

Laboratorijske vežbe, školska 2026/2027.

Teorija (modeli pretvarača, projektovanje regulatora, diskretizacija) i zadatak za svaki termin se nalaze u uputstvima na Canvas-u. Ova dokumentacija opisuje kod i rad sa C-HIL postavkom.

```{raw} html
<figure class="dus3d" data-scena="launchpad">
<div class="dus3d-prozor">
<img class="dus3d-slika" src="_static/3d/launchpad.webp" width="1280" height="720" alt="LaunchPad F28379D sa označenim pinovima koje projekat koristi">
<a class="dus3d-oznaka" data-id="adcin14" data-v="d" data-h="l" style="--x:33.76%;--y:63.78%;--duz:60px;--pomak:0px" href="t03/referenca/ad-converter.html"><span class="dus3d-tekst"><b>J3.23, ADCIN14</b>MCU_AI1, izlazni napon y</span></a>
<a class="dus3d-oznaka" data-id="adcinc3" data-v="d" data-h="r" style="--x:35.23%;--y:63.78%;--duz:36px;--pomak:0px" href="t03/referenca/ad-converter.html"><span class="dus3d-tekst"><b>J3.24, ADCINC3</b>MCU_AI2, referenca r</span></a>
<a class="dus3d-oznaka" data-id="gpio159" data-v="g" data-h="r" style="--x:43.58%;--y:35.93%;--duz:30px" href="t03/referenca/da-converter.html"><span class="dus3d-tekst"><b>J4.32, GPIO159</b>MCU_AO3, faktor ispune d</span></a>
<a class="dus3d-oznaka" data-id="gpio1" data-v="d" data-h="r" style="--x:34.86%;--y:38.13%;--duz:34px;--pomak:0px" href="t03/referenca/heartbeat.html"><span class="dus3d-tekst"><b>J4.39, GPIO1</b>„program radi“</span></a>
<a class="dus3d-oznaka" data-id="gpio61" data-v="g" data-h="l" style="--x:34.82%;--y:34.44%;--duz:52px" href="t03/referenca/power-stage.html"><span class="dus3d-tekst"><b>J2.19, GPIO61</b>„pretvarač spreman“</span></a>
<a class="dus3d-oznaka" data-id="led" data-v="g" data-h="l" data-oblik="prsten" style="--x:30.72%;--y:43.87%;--duz:34px" href="t03/referenca/led.html"><span class="dus3d-tekst"><b>D9, D10</b>crvena i plava LED dioda</span></a>
</div>
<figcaption>Slika prikazuje LaunchPad ploču sa pinovima koje projekat koristi. Model se može okretati prevlačenjem i uvećavati dugmadima ili točkićem miša, a klik na oznaku otvara opis modula u referenci.<span class="dus3d-izvor">Model ploče: na osnovu projektnih fajlova Texas Instruments LAUNCHXL-F28379D</span></figcaption>
</figure>
```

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
| 3 | [PID regulator, implementacija u C programskom jeziku](t03/index.md) | Završen |
| 4 | Postupak protiv nagomilavanja integralnog dejstva | Tekući |
| 5 | Ocenjivanje | Uskoro |

Uputstvo za svaki termin se objavljuje u PDF formatu na [Canvas-u](https://canvas.ftn.uns.ac.rs), u okviru predmeta Digitalni upravljački sistemi, pod stavkom Laboratorijske vežbe.

## Termin 3

Zadatak je u uputstvu za Termin 3 na Canvas-u. Redosled rada na vežbi, od preuzimanja projekta do snimanja odziva, opisan je na stranici [Termin 3: projekat `dus_regulator`](t03/index.md).

[Referenca](t03/referenca/index.md) opisuje funkcije, strukture i makroe svih modula projekta, a skraćenice i stručni izrazi su objašnjeni na stranici [Pojmovi](pojmovi.md).

## Termin 4

Zadatak je u uputstvu za Termin 4 na Canvas-u. Radi se u istom projektu `dus_regulator` kao u terminu 3: funkcija `Regulator_PID` u `control/regulator.c` dopunjuje se postupkom protiv nagomilavanja integralnog dejstva. Jednačine regulatora opisane su na stranici [Korak upravljanja](t03/korak-upravljanja.md), a odzivi se snimaju kao u terminu 3, po odeljku {ref}`Snimanje odziva <snimanje-odziva>`.

```{toctree}
:hidden:

Termin 3 <t03/index>
Pojmovi <pojmovi>
```
