# Zaštita i redosled rada

Ova stranica objašnjava šta rade komanda **PWM Enable**, lampice **MCU radi** i **Prenapon**,
taster **RESET** i promenljiva `loop.ready`, i zašto postavka radi samo određenim redosledom.
Za rad na vežbi dovoljno je pratiti postupak sa stranice
[Rad sa C-HIL okruženjem](rad-sa-postavkom.md).

## Veze između uređaja

Postavku čine dva odvojena uređaja:

- **HIL simulator** u realnom vremenu računa kako se ponaša pretvarač: napon, struju kalema,
  rad prekidača,
- **mikrokontroler** (LaunchPad) izvršava program sa regulatorom: meri izlazni napon i
  referencu i računa faktor ispune `d`.

Uređaji razmenjuju samo napone na pinovima. Pinovi i skaliranje signala su u tabeli
{ref}`Signali <signali>`.

```mermaid
flowchart LR
    subgraph MCU["Mikrokontroler"]
        REG["regulator"]
    end
    subgraph HIL["HIL simulator"]
        CONV["model pretvarača"]
    end
    REG -- "faktor ispune d (AI3)" --> CONV
    CONV -- "izlazni napon y (AO1)" --> REG
    CONV -- "referenca r (AO2)" --> REG
    REG -- "program radi (GPIO1 → DI2)" --> CONV
    CONV -- "pretvarač spreman<br/>DO1 → GPIO61" --> REG
```

Veze za faktor ispune, izlazni napon i referencu čine samu upravljačku petlju. Referenca se
zadaje na panelu u HIL SCADA-i (**Reference Voltage**), a program je meri isto kao izlazni napon.
Kroz te veze nijedan uređaj ne saznaje u kakvom je stanju drugi:

- kada se program zaustavi u debageru, HIL to ne zna i nastavlja da koristi faktor ispune sa
  pina, koji više niko ne određuje,
- kada se pretvarač isključi, program to ne zna: meri izlazni napon ispod reference i regulator
  pokušava da ga podigne.

Zato postoje još dve veze, „program radi“ i „pretvarač spreman“.

Pretvarač na HIL-u je računski model. Napon od 24 V na panelu u HIL SCADA-i je broj koji model
izračunava, a ne pravi napon, i u HIL-u nema delova pretvarača koji mogu da se oštete. Zaštite
opisane na ovoj stranici su deo modela. Program na mikrokontroleru samo šalje signal „program
radi“ i čita signal „pretvarač spreman“.

Fizički mogu da stradaju samo pinovi na vezi dva uređaja. Analogni ulaz mikrokontrolera strada
ako na njega dođe više od 3.3 V. Izlazi AO1 i AO2 su ograničeni na opseg od 0 do 3 V, pa na
pin LaunchPad-a ne može da dođe više od 3 V, kakav god napon model izračunao. Pin GPIO61 je
vezan za izlaz DO1 HIL-a, pa se u programu podešava samo kao ulaz: podešen kao izlaz spojio bi
dva izlaza i jedan od njih bi mogao da strada (`board/power_stage.c`).

## PWM Enable i meki start

**PWM Enable** je komanda korisnika za rad pretvarača, isto što i taster START na
industrijskom pretvaraču. Zadaje se padajućom listom na panelu u HIL SCADA-i: `enable` uključuje,
a `disable` isključuje pretvarač. Dok je isključen, prekidač pretvarača ne radi, bez obzira na
to šta šalje mikrokontroler. Izlazni napon je tada nula, osim kod podizača, gde preko diode
ostaje na ulaznom naponu. Isključen PWM Enable je **bezbedno stanje**: kada se uključe HIL i
mikrokontroler, ništa ne kreće dok korisnik ne da komandu.

Kada pretvarač dobije dozvolu za rad, model ne primenjuje odmah faktor ispune koji šalje
mikrokontroler. Granica faktora ispune raste od 0 do 1 za 50 ms, a model koristi manju od dve
vrednosti, `d` iz programa ili granicu. To je **meki start**, i njega izvodi model, a ne
program. LC filtar pretvarača je slabo prigušen: bez mekog starta izlazni napon spuštača pri
uključenju preskoči skoro dvostruko i prenaponska zaštita bi isključila pretvarač već pri
pokretanju.

(program-radi)=
## Signal „program radi“

Regulator određuje faktor ispune samo dok se program izvršava. Program staje u
više situacija: pri učitavanju, na tački prekida (breakpoint), posle komande Suspend u
debageru. Tada faktor ispune na pinu više ne zavisi od regulatora, a HIL ga i dalje
primenjuje. Pre prve linije `main()` pin `MCU_AO3` još nije ni podešen kao izlaz, pa HIL na
ulazu AI3 čita napon koji ne zavisi od programa. Na postavci u laboratoriji to je oko 2.5 V,
odnosno `d` oko 0.76, jer model faktor ispune računa kao napon na AI3 podeljen sa 3.3 V.
Izlazni napon spuštača iz primera tada raste sa 24 V na oko 36 V, a napon podizača višestruko.

Zato program na kraju svakog koraka upravljanja broji korake i svake milisekunde menja
stanje pina GPIO1. To radi funkcija `Heartbeat_tick` iz `board/heartbeat.c`, koju prekid
tajmera u `board/control_loop.c` poziva posle koraka upravljanja
([Signal „program radi“](referenca/heartbeat.md)). Model posmatra promene tog signala kao
otkucaje srca (engl. *heartbeat*):

- dok promene stižu redovno, program radi i lampica **MCU radi** svetli,
- razmak između dve promene je 1 ms, a model prihvata razmake od 0.5 do 3 ms: kraći razmak
  smatra smetnjom, a ako promene nema duže od 3 ms, program je stao i model isključuje prekidač,
- posle zastoja model dozvoljava rad tek posle četiri ispravna razmaka zaredom, da kratak
  slučajni impuls ne bi uključio pretvarač.

U industriji se ovakav nadzor zove **watchdog**. Signal se šalje iz prekida tajmera, iz istog
koraka u kome radi regulator, a ne iz glavne petlje, pa potvrđuje da se korak upravljanja
zaista izvršava.

Prestanak signala nije greška koja se pamti. Kada program ponovo krene (**Resume**), model sam
ponovo uključuje pretvarač, mekim startom.

(pretvarac-spreman)=
## Signal „pretvarač spreman“

Korak upravljanja se izvršava svakih T, bez obzira na to da li pretvarač radi. Kada je PWM
isključen, regulator računa stalnu pozitivnu grešku `r - y`, kod spuštača iz primera 24 V, i
integralno dejstvo je sabira u svakom koraku. Za nekoliko milisekundi faktor ispune dođe do gornje granice `dMax = 0.8`, a
integral nastavlja da raste.

Kada se PWM ponovo uključi, regulator zbog nagomilanog integrala i dalje šalje `d = 0.8`.
Meki start tada faktor ispune ne vodi do radne tačke, nego rampom sve do 0.8, pa napon prelazi
prag prenaponske zaštite i pretvarač se ponovo isključuje. Bez ovog signala pretvarač ne bi
mogao ponovo da se pokrene dok je sprega zatvorena.

Zato model javlja mikrokontroleru da je pretvarač spreman: PWM radi i meki start je
završen ([Signal „pretvarač spreman“](referenca/power-stage.md)). Program čita signal
funkcijom `PowerStage_isReady` iz `board/power_stage.c`. Dok signala nema, korak upravljanja
(`controlStep` u `main.c`) šalje `d = d0`, faktor ispune radne tačke koji se upisuje u
`main.c`, i drži regulator u početnom stanju, kao u otvorenoj sprezi (uslov
`loop.closed && ready` u {ref}`koraku upravljanja <korak-po-korak>`).

Kada pretvarač ponovo krene, regulator počinje od `d0`, iz stanja blizu radne tačke. Stanje
signala se vidi u prozoru Expressions kao `loop.ready`. Promenljiva `loop.closed` pri tome
ostaje onakva kakvu je korisnik upisao: program je ne menja.

:::{admonition} Nagomilavanje integralnog dejstva dok pretvarač radi
:class: note

Signal „pretvarač spreman“ sprečava sabiranje greške dok pretvarač **ne radi**. Dok pretvarač
radi, faktor ispune može da dođe do ograničenja `dMin` ili `dMax`, na primer pri velikom
skoku reference, i integralno dejstvo tada takođe raste bez efekta. To je nagomilavanje integralnog
dejstva, tema termina 4, i ono se rešava u samom regulatoru.
:::

(prenaponska-zastita)=
## Prenaponska zaštita

Prenapon znači da je izlazni napon prešao vrednost za koju su delovi pretvarača predviđeni. Do
njega dovode greške kakve su moguće i na vežbi: nestabilan ili previše
agresivan regulator, program koji je stao, preveliki skok reference.

Kada izlazni napon pređe prag, model isključuje prekidač i **pamti grešku**: lampica
**Prenapon** svetli. Prag je oko 1.4 puta veći od napona radne tačke, a vrednosti za svaki
pretvarač su u tabeli {ref}`Radne tačke <radne-tacke>`.

Zaštita drži napon i u opsegu koji mikrokontroler meri, do 75 V (3 V na pinu puta 25). Iznad
toga merenje se zasiti i regulator radi sa pogrešnom vrednošću.

## Potvrda greške

Greška se briše samo tasterom **RESET**. Ni tada pretvarač ne kreće sam: potrebno je i da se
PWM Enable isključi. Oba koraka su potrebna, a redosled nije bitan. Pretvarač zatim kreće kada
se PWM Enable ponovo uključi. Postupak je takav iz dva razloga:

- Uzrok greške obično ostaje. Kada pretvarač stane, napon opadne ispod praga, ali loš
  regulator je i dalje loš. Pretvarač koji bi sam ponovo krenuo ponovo bi doveo do prenapona,
  i tako u krug.
- Korisnik treba da zna da se nešto desilo. Uređaj ponovo kreće samo na novu komandu, kada je
  korisnik proverio uzrok.

## Redosled uključivanja

Prekidač pretvarača radi samo kada su ispunjena tri uslova, kao tri prekidača vezana na red:
kada nestane bilo koji od njih, pretvarač se isključuje.

| Uslov za rad pretvarača | Ko ga postavlja i gde se vidi | Kada nestane |
|---|---|---|
| PWM Enable | korisnik, padajuća lista na panelu u HIL SCADA-i | prekidač pretvarača se isključuje |
| Program radi | program na mikrokontroleru svake 1&nbsp;ms, lampica **MCU radi** | prekidač se isključuje posle najviše 3&nbsp;ms |
| Nema greške | model pretvarača, lampica **Prenapon** ne svetli | prekidač se isključuje i ostaje isključen dok se ne pritisne **RESET** i ne isključi PWM Enable, bilo kojim redom, i zatim ponovo uključi PWM Enable |

Regulator radi tek kada je pretvarač spreman (`loop.ready = 1`) i sprega zatvorena
(`loop.closed = 1`), a crvena LED dioda tada svetli.

Odatle sledi redosled sa stranice [Rad sa C-HIL okruženjem](rad-sa-postavkom.md): prvo se
pokreće program, zatim se uključuje PWM Enable, a sprega se zatvara kada je `loop.ready = 1`.
Drugačiji redosled ne pravi štetu: PWM Enable uključen pre programa ne pokreće pretvarač, a
`loop.closed = 1` upisan pre nego što je pretvarač spreman samo čeka, pa regulator kreće sam
kada `loop.ready` postane 1.

Dijagram prikazuje stanja modela pretvarača i komande koje ga prevode iz jednog stanja u
drugo. Meki start i Spreman su grupisani u stanje „Pretvarač radi“, jer iz oba važe isti
prelazi. Iz stanja Greška u stanje Isključen vode RESET i PWM Enable 0, bilo kojim redom:

```mermaid
stateDiagram-v2
    direction LR
    state "Isključen" as Off
    state "Pretvarač radi" as On {
        state "Meki start" as Soft
        state "Spreman" as Ready
        [*] --> Soft
        Soft --> Ready: posle 50 ms
    }
    state "Greška" as Fault
    state "Greška, PWM Enable 0" as FaultOff
    state "Čeka PWM Enable 0" as Wait
    [*] --> Off
    Off --> On: PWM Enable 1<br/>i program radi
    On --> Off: PWM Enable 0<br/>ili program ne radi
    On --> Fault: prenapon
    Fault --> Wait: RESET
    Wait --> Off: PWM Enable 0
    Fault --> FaultOff: PWM Enable 0
    FaultOff --> Off: RESET
    FaultOff --> Fault: PWM Enable 1
```

Tabela prikazuje šta se u svakom stanju vidi na panelu u HIL SCADA-i i u prozoru Expressions.

| Stanje modela | Prekidač pretvarača | Lampica **MCU radi** | Lampica **Prenapon** | `loop.ready` (0 ili 1) |
|---|---|---|---|---|
| Isključen | ne radi | svetli ako program radi | ne svetli | 0 |
| Meki start | radi, `d` raste rampom | svetli | ne svetli | 0 |
| Spreman | radi | svetli | ne svetli | 1 |
| Greška | ne radi | svetli ako program radi | svetli | 0 |
| Greška, PWM Enable 0 | ne radi | svetli ako program radi | svetli | 0 |
| Čeka PWM Enable 0 | ne radi | svetli ako program radi | ne svetli | 0 |

Promenljivu `loop.ready` osvežava korak upravljanja, pa ona prati stanje modela samo dok
program radi. Posle **Suspend** u prozoru Expressions ostaje poslednja vrednost.

## Provera zaštita

Zaštite se mogu isprobati na ispravnoj postavci, u zatvorenoj sprezi, na radnoj tački. Izlazni
napon je korisno snimati u Capture bloku (signal `y`). Podrazumevani okidač čeka skok
reference `r`, kog u ovim proverama nema, pa se snimanje pokreće ručno ili okidanjem (*force*).

| Provera | Postupak | Očekivano ponašanje |
|---|---|---|
| Program radi | u CCS-u **Suspend**, zatim **Resume** | posle Suspend lampica **MCU radi** se gasi i napon pada (kod podizača na ulazni napon), posle Resume pretvarač sam kreće mekim startom i vraća se na referencu |
| Prenapon | u Expressions upisati `regulator.par.dMin = 0.8` | regulator mora da šalje bar `d = 0.8`, napon raste preko praga, lampica **Prenapon** svetli i pretvarač se isključuje |

`regulator.par` su parametri koje regulator koristi u svakom koraku, pa provera prenapona radi
i pre nego što je napisan PID. Posle provere potrebno je vratiti `regulator.par.dMin = 0` i
uraditi postupak iz odeljka {ref}`Posle greške <posle-greske>`.

Funkcije, strukture i makroi svih modula projekta su opisani u [Referenci](referenca/index.md).
