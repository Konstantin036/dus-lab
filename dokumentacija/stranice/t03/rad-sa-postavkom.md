# Rad sa C-HIL okruženjem

Ova stranica opisuje redosled rada sa HIL simulatorom i mikrokontrolerom, od pokretanja modela
do snimanja odziva.

Pre prvog rada potrebno je preuzeti repozitorijum, otvoriti projekat `dus_regulator` u CCS-u i
prevesti model zadatog pretvarača u programu Typhoon HIL Control Center (THCC), kako je opisano u
[README fajlu foldera `T03_regulator`](https://github.com/Konstantin036/dus-lab/tree/main/T03_regulator).

```{raw} html
<figure class="dus3d" data-scena="postavka">
<div class="dus3d-prozor">
<img class="dus3d-slika" src="../_static/3d/postavka.webp" width="1280" height="720" alt="C-HIL postavka: računar, LaunchPad ploča, HIL TI LaunchPad Interface kartica i Typhoon HIL404 uređaj">
<span class="dus3d-oznaka" data-id="racunar" style="--x:70.05%;--y:72.32%"><span class="dus3d-tekst">računar</span></span>
<span class="dus3d-oznaka" data-id="launchpad" style="--x:44.48%;--y:78.35%"><span class="dus3d-tekst">LaunchPad F28379D</span></span>
<span class="dus3d-oznaka" data-id="kartica" style="--x:19.64%;--y:73.01%"><span class="dus3d-tekst">HIL TI LaunchPad Interface</span></span>
<span class="dus3d-oznaka" data-id="hil" style="--x:25.26%;--y:14.25%"><span class="dus3d-tekst">Typhoon HIL404</span></span>
<a class="dus3d-oznaka" data-id="ad" data-vrsta="signal" data-smer="mcu" data-v="d" data-h="l" style="--x:32.29%;--y:46.61%;--duz:20px" href="referenca/ad-converter.html"><span class="dus3d-tekst">A/D: y, r</span></a>
<a class="dus3d-oznaka" data-id="da" data-vrsta="signal" data-smer="hil" data-v="g" data-h="r" style="--x:32.96%;--y:38.75%;--duz:34px" href="referenca/da-converter.html"><span class="dus3d-tekst">D/A: d</span></a>
<a class="dus3d-oznaka" data-id="radi" data-vrsta="signal" data-smer="hil" data-v="d" data-h="r" style="--x:46.68%;--y:57.72%;--duz:24px" href="referenca/heartbeat.html"><span class="dus3d-tekst">„program radi“</span></a>
<a class="dus3d-oznaka" data-id="spreman" data-vrsta="signal" data-smer="mcu" data-v="g" data-h="r" style="--x:46.13%;--y:32.54%;--duz:34px" href="referenca/power-stage.html"><span class="dus3d-tekst">„pretvarač spreman“</span></a>
</div>
<figcaption>Slika prikazuje C-HIL postavku i signale između LaunchPad ploče i Typhoon HIL404 uređaja (plavo ka mikrokontroleru, narandžasto ka HIL-u). Model se može okretati prevlačenjem i uvećavati dugmadima ili točkićem miša.<span class="dus3d-izvor">Model ploče: na osnovu projektnih fajlova Texas Instruments LAUNCHXL-F28379D</span></figcaption>
</figure>
```

## Panel u HIL SCADA-i

| Element | Namena |
|---|---|
| **PWM Enable** | komanda za rad pretvarača, padajuća lista (`enable` i `disable`) |
| **RESET** | potvrda i brisanje zapamćene greške |
| lampica **MCU radi** | program na mikrokontroleru šalje signal „program radi“ |
| lampica **Prenapon** | prenaponska zaštita je isključila pretvarač |
| **Reference Voltage** | referenca, zadati izlazni napon u voltima, najveća vrednost je ispod praga prenaponske zaštite (tabela {ref}`Radne tačke <radne-tacke>`) |
| **Input voltage [p.u.]** | ulazni napon pretvarača, u odnosu na nominalni (1 = nominalni napon) |
| prekidač **Load** | otpornost opterećenja, R ili R/2 |
| `Vout`, `r`, `d`, `IL` | izlazni napon [V], referenca [V], faktor ispune koji model koristi, struja kalema [A] |

(radne-tacke)=
Napon radne tačke i prag prenaponske zaštite zavise od pretvarača. Važi red za model koji je
učitan u HIL SCADA-i:

| Pretvarač | Radna tačka (V) | Prag (V) |
|---|---:|---:|
| spuštač | 24 | 34 |
| podizač | 50 | 70 |
| invertujući spuštač-podizač | 36 | 50 |
| flyback | 24 | 34 |
| spuštač-podizač sa četiri prekidača | 24 | 34 |

## Redosled

1. U HIL SCADA-i otvoriti panel pretvarača, učitati model i pokrenuti simulaciju. Na početku
   referenca treba da bude jednaka naponu radne tačke, a **PWM Enable** isključen. Referenca se
   zadaje poljem **Reference Voltage**, a napon radne tačke svakog pretvarača je u tabeli
   {ref}`Radne tačke <radne-tacke>` (spuštač 24 V).
2. U `control/regulator.c`, u funkciju {c:func}`Regulator_PID`, dopisati jednačine regulatora
   prema stranici [regulator](referenca/regulator.md). U `main.c`, u strukturu
   {c:var}`REGULATOR_PARAMS`, upisati `d0`, `K`, `Ti`, `Td` i `N`
   izračunate pri projektovanju regulatora (uputstvo za termin na Canvas-u), prevesti projekat
   (**Project → Build Project**) i pokrenuti ga (**Run → Debug**, zatim u Debug modu kliknuti na
   **Continue/Resume**). Plava LED dioda (D10 na LaunchPad ploči) bi trebalo da trepće
   jednom u sekundi, a lampica **MCU radi** na SCADA panelu bi trebalo da
   svetli zeleno.
3. Uključiti **PWM Enable**. Nakon toga, napon mekim startom za 50 ms raste do radne tačke.
   Izlazni napon se prati na panelu, signal `Vout`.
4. U prozor **Expressions** dodati `loop` i `regulator`, proveriti `regulator.bi`,
   `regulator.cD` i `regulator.dD` i da li je `loop.ready = 1`. Koeficijenti treba da budu
   jednaki vrednostima izračunatim iz parametara po formulama sa stranice
   [regulator](referenca/regulator.md).
5. U otvorenoj sprezi (`loop.closed = 0`) uporediti `loop.y` sa naponom radne tačke. Signali
   `loop.r`, `loop.y` i `loop.e` su u voltima. Vrednost malo manja od napona radne tačke je
   očekivana, razlog je u odeljku {ref}`Rešavanje problema <resavanje-problema>`.
6. Dok program radi, bez zaustavljanja procesora, upisati `loop.closed = 1`. Crvena LED dioda
   (D9) bi trebalo da svetli ukoliko regulator radi.
   Odziv na promenu reference i opterećenja snima se u HIL SCADA-i koristeći Capture blok,
   kako je opisano u odeljku {ref}`Snimanje odziva <snimanje-odziva>`.

Posle izmene koda postupak se nastavlja od koraka 2. PWM Enable može da ostane uključen: dok
je procesor zaustavljen u debageru, signal „program radi“ ne stiže, pa model sam isključuje
pretvarač, a uključuje ga ponovo kada program krene.

Program počinje u otvorenoj sprezi. Regulator radi kada je `loop.closed = 1` i `loop.ready = 1`, a inače je `d = d0`.

```mermaid
stateDiagram-v2
    direction LR
    state "Otvorena sprega" as OtvorenaSprega
    state "Zatvorena sprega" as ZatvorenaSprega
    [*] --> OtvorenaSprega: Run → Debug, Resume
    OtvorenaSprega --> ZatvorenaSprega: loop.closed = 1
    ZatvorenaSprega --> OtvorenaSprega: loop.closed = 0
    note right of ZatvorenaSprega
        regulator radi samo
        dok je pretvarač spreman
        (loop.ready = 1)
    end note
```

(snimanje-odziva)=
## Snimanje odziva

U HIL SCADA-i se u Capture bloku snimaju `y` (izlazni napon, na panelu `Vout`) i
`Modulation Signal` (faktor ispune `d`, na panelu `d`). Za skok
reference dovoljno je snimati oko 50 ms sa učestanošću odabiranja od bar 20 kHz (dozvoljeno
je proizvoljno podešavati parametre Capture bloka). Referenca se menja u SCADA panelu, a opterećenje prekidačem **Load**.

Na snimljenom grafiku se vidi talasnost izlaznog napona na učestanosti prekidanja od 10 kHz. Sada je
moguće komentarisati karakteristike odziva sistema.

(posle-greske)=
## Posle greške

Kada zaštita isključi pretvarač, lampica **Prenapon** na SCADA panelu svetli, a vrednost
promenljive `loop.ready` pada sa 1 na 0.
Regulator tada miruje u početnom stanju, pa nije potrebno ništa menjati u programu.

1. Otkloniti uzrok: ako je greška nastala posle skoka reference, vratiti referencu na
   manju vrednost, na primer na napon radne tačke.
2. Pritisnuti **RESET** i isključiti **PWM Enable**, redosled nije bitan. Posle RESET lampica
   **Prenapon** bi trebalo da se ugasi.
3. Ponovo uključiti **PWM Enable**. Pretvarač kreće mekim startom, a regulator
   nastavlja od `d0`. Promenljiva `loop.closed` ostaje 1, pa se sprega ponovo zatvara sama
   kada pretvarač bude spreman.

Ako je greška posledica loših parametara regulatora, parametri se menjaju u `main.c`, a projekat
se prevodi i pokreće kao u koraku 2 odeljka Redosled. Koeficijenti `bi`, `cD` i `dD` se računaju
samo pri pokretanju programa, u {c:func}`Regulator_init`, pa izmena parametara u prozoru
Expressions nije dovoljna. Program posle pokretanja počinje u otvorenoj sprezi
(`loop.closed = 0`). Zapamćena greška se zatim briše koracima 2 i 3 iz ovog odeljka, a sprega se
zatvara kao u koraku 6 odeljka Redosled.

(resavanje-problema)=
## Rešavanje problema

| Pojava | Uzrok | Rešenje |
|---|---|---|
| U otvorenoj sprezi `loop.y` je malo manji od napona radne tačke (npr. kod spuštača 23.2 V umesto 24 V). | `d0` je izračunat iz usrednjenog modela, u kome je jedini gubitak otpornost kalema. HIL model ima i pad napona na prekidaču i diodi. | Nije potrebno ništa menjati: integralno dejstvo uklanja razliku posle zatvaranja sprege. |
| U zatvorenoj sprezi ostaje greška do oko 0.1 V (na postavci u laboratoriji od 70 do 130 mV, zavisno od pretvarača). | Regulator izjednačava referencu i izlaz onako kako ih izmeri A/D konvertor, a ta merenja nisu stalna. Na postavci se vidi da konstantna referenca zadata na HIL-u na MCU-u ima drugačiju vrednost u svakoj periodi odabiranja. Isto važi za izlazni napon koji stiže sa HIL-a i za upravljanje koje MCU šalje na HIL. Uzrok nije izmeren, verovatno je to nesavršenost analognog prenosa između uređaja (analogni izlazi HIL-a, A/D konvertor, PWM sa RC filtrom). | Nije potrebno ništa menjati: greška ne potiče od regulatora i ne može se ukloniti parametrima. |
| CCS posle **Run → Debug** prikazuje „HALTED“, lampica **MCU radi** ne svetli, a promena reference nema efekta. | Debager je učitao program i zaustavio procesor na početku `main()`. Dok procesor stoji, signal „program radi“ ne stiže, pa model ne dozvoljava rad pretvarača. | Pritisnuti **Resume**. |
| Izlazni napon ne prati referencu, a menja se sa ulaznim naponom. | Faktor ispune je stalno `d0`, pa je izlazni napon srazmeran ulaznom. Sprega je otvorena (`loop.closed = 0`, tako program počinje) ili funkcija {c:func}`Regulator_PID` vraća samo `d0`, jer jednačine regulatora nisu dopisane. | Upisati `loop.closed = 1`, odnosno dopisati jednačine u `Regulator_PID` (korak 2). U zatvorenoj sprezi regulator menja `d` tako da izlaz ostane na referenci i pri promeni ulaznog napona. |
| PWM Enable je uključen, a napon je nula. | Lampica **MCU radi** ne svetli, jer program nije pokrenut ili je zaustavljen u debageru, ili svetli lampica **Prenapon**. | Pokrenuti program (**Resume**), odnosno postupak iz odeljka {ref}`Posle greške <posle-greske>`. |
| `loop.closed = 1`, a crvena LED dioda ne svetli. | Pretvarač nije spreman (`loop.ready = 0`): PWM ne radi ili meki start nije završen. | Uključiti **PWM Enable**. Regulator kreće sam čim pretvarač bude spreman. |

Zašto je redosled baš takav kakav je, šta su i šta rade zaštite koje se spominju, detaljnije je
objašnjeno na stranici [Zaštita i redosled rada](zastita.md).
