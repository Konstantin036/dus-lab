# Zaštita i redosled rada

Ova stranica objašnjava šta rade taster **PWM Enable**, lampice **MCU radi** i **Prenapon**,
taster **RESET** i promenljiva `loop.ready`, i zašto postavka radi samo određenim redosledom.
Za rad na vežbi dovoljno je pratiti postupak sa stranice
[Rad sa C-HIL okruženjem](rad-sa-postavkom.md). Ova stranica objašnjava zašto je postupak baš
takav i nije potrebna za izradu vežbe.

:::{admonition} Ukratko
:class: dus-summary

1. Pretvarač radi samo dok je uključen **PWM Enable** i dok program na mikrokontroleru
   radi (svetli **MCU radi**).
2. Regulator radi samo kada je sprega zatvorena (`loop.closed = 1`) i pretvarač spreman
   (`loop.ready = 1`). Inače šalje `d = d0`.
3. Posle prenapona (svetli **Prenapon**): pritisnuti **RESET**, zatim isključiti i ponovo
   uključiti **PWM Enable**.
:::
## Dva uređaja koja ne vide jedan drugog

Postavku čine dva odvojena uređaja:

- **HIL simulator** računa, u realnom vremenu, kako se ponaša pretvarač: napon, struju kalema,
  rad prekidača,
- **mikrokontroler** (LaunchPad) izvršava program sa regulatorom: meri izlazni napon i računa
  faktor ispune `d`.

Uređaji su povezani žicama i razmenjuju samo napone na pinovima:

```mermaid
flowchart LR
    subgraph MCU["Mikrokontroler"]
        REG["regulator"]
    end
    subgraph HIL["HIL simulator"]
        CONV["model pretvarača"]
    end
    REG -- "faktor ispune d<br/>(AI3)" --> CONV
    CONV -- "izlazni napon / 25<br/>(AO1)" --> REG
    CONV -- "referenca / 25<br/>(AO2)" --> REG
    REG -- "program radi<br/>(GPIO1 → DI2)" --> CONV
    CONV -- "pretvarač spreman<br/>(DO1 → GPIO61)" --> REG
```

Gornje tri veze čine samu upravljačku petlju. Kroz njih nijedan uređaj ne saznaje u kakvom je
stanju drugi:

- kada se program zaustavi u debageru, HIL to ne zna i nastavlja da koristi faktor ispune sa
  pina, koji više niko ne određuje,
- kada se pretvarač isključi, program to ne zna: vidi izlazni napon nula i regulator pokušava
  da ga podigne.

Zato postoje donje dve veze. Svaki uređaj njima javlja drugom da je ispravan. Isti princip se
koristi u industrijskim pretvaračima i pogonima: energetski deo radi samo dok upravljanje
javlja da radi, a upravljanje reguliše samo dok energetski deo javlja da je spreman.

## Pretvarač na HIL-u je računski model

Napon od 24 V na panelu HIL SCADA je broj koji model izračunava, a ne pravi napon. Kroz HIL ne
teče struja pretvarača i u njemu nema delova koji mogu da se oštete. Prema mikrokontroleru HIL
šalje samo umanjenu sliku napona: izlazni napon podeljen sa 25, ograničen na opseg od 0 do 3 V.

Model se ipak ponaša kao pravi uređaj, sa istim zaštitama i istim redosledom uključivanja.
Na vežbi se tako stiče navika rada sa pravim pretvaračem, na kome greška u regulatoru ima
posledice.

## PWM Enable: komanda za start

**PWM Enable** je komanda operatera za rad pretvarača, isto što i taster START na
industrijskom pretvaraču. Dok je isključen, prekidač pretvarača ne radi, bez obzira na to šta
šalje mikrokontroler, i izlazni napon je nula.

Isključen PWM Enable je **bezbedno stanje**: kada se uključe HIL i mikrokontroler, ništa ne
kreće dok čovek ne da komandu. Pretvarač se isključuje istim tasterom.

## Lanac dozvola

Prekidač pretvarača radi samo kada su ispunjena **sva tri** uslova, kao tri prekidača vezana
na red. Dovoljno je da jedan nestane, pa da se pretvarač isključi.

```mermaid
flowchart LR
    EN["PWM Enable<br/>(SCADA)"] --> AND{{"sve dozvole"}}
    HB["program radi<br/>MCU GPIO1 → HIL DI2"] --> AND
    OVP["nema greške<br/>(prenapon)"] --> AND
    AND --> PWM["PWM radi<br/>meki start 50 ms"]
    PWM --> RDY["pretvarač spreman<br/>HIL DO1 → MCU GPIO61"]
    RDY --> REG{{"regulator radi"}}
    CL["loop.closed = 1<br/>(Expressions)"] --> REG
```

Regulator na isti način radi samo uz dva uslova: pretvarač je spreman i sprega je zatvorena.

| Uslov | Ko ga postavlja | Gde se vidi | Šta se dešava kada nestane |
|---|---|---|---|
| PWM Enable | korisnik, u HIL SCADA | taster na panelu | prekidač pretvarača se isključuje |
| Program radi | program na mikrokontroleru, svake 1 ms | lampica **MCU radi** | prekidač se isključuje posle najviše 3 ms |
| Nema greške | model pretvarača | lampica **Prenapon** ne svetli | prekidač se isključuje i ostaje isključen do potvrde (RESET) |
| Pretvarač spreman | model pretvarača | `loop.ready` u Expressions | regulator se drži u početnom stanju, `d = d0` |
| `loop.closed = 1` | korisnik, u prozoru Expressions | crvena LED dioda | regulator se drži u početnom stanju, `d = d0` |

(program-radi)=
## Signal „program radi“

**Problem.** Regulator određuje faktor ispune samo dok se program izvršava. Program staje u
više situacija: pri učitavanju, na tački prekida (breakpoint), posle komande Suspend u
debageru. Tada faktor ispune na pinu više ne zavisi od regulatora, a HIL ga i dalje
primenjuje. Pre prve linije `main()` pin `MCU_AO3` još nije ni podešen kao izlaz, pa HIL na
ulazu AI3 čita napon koji ne zavisi od programa. Na postavci u laboratoriji to je oko 2.5 V,
odnosno `d = 0.77`: izlazni napon spuštača iz primera tada raste sa 24 V na 36 V, a napon
podizača višestruko.

**Rešenje.** Posle svakog koraka upravljanja, svake milisekunde, program menja stanje pina
GPIO1 ([Signal „program radi“](referenca/heartbeat.md)). Model posmatra promene tog signala
kao otkucaje srca:

- dok promene stižu redovno, program radi i lampica **MCU radi** svetli,
- ako promene nema duže od 3 ms, program je stao i model isključuje prekidač,
- posle zastoja model dozvoljava rad tek posle četiri ispravna razmaka između promena (od 0.5
  do 3 ms), da kratak slučajni impuls ne bi uključio pretvarač.

U industriji se ovakav nadzor zove **watchdog**. Signal se šalje iz prekida tajmera, iz istog
koraka u kome radi regulator, a ne iz glavne petlje. Zato potvrđuje baš ono što je bitno: da
se korak upravljanja zaista izvršava.

Prestanak signala nije greška koja se pamti. Kada program ponovo krene (**Resume**), model sam
ponovo uključuje pretvarač, uz meki start. Zato PWM Enable može da ostane uključen dok se
program menja i ponovo učitava.

(pretvarac-spreman)=
## Signal „pretvarač spreman“

**Problem.** Korak upravljanja se izvršava svakih T, bez obzira na to da li pretvarač radi.
Kada je PWM isključen, izlazni napon je nula. Regulator tada vidi grešku `r - y = r`, na
primer 24 V, i integralno dejstvo je sabira u svakom koraku. Za nekoliko milisekundi faktor
ispune dođe do gornje granice `dMax = 0.8`, a integral nastavlja da raste. Regulator se ponaša
kao vozač koji drži papučicu gasa do kraja dok je automobil u leru.

Kada se PWM ponovo uključi, pretvarač odmah dobija `d = 0.8`. Napon naglo raste do praga
prenaponske zaštite i pretvarač se ponovo isključuje. Bez ovog signala pretvarač ne bi mogao
ponovo da se pokrene dok je sprega zatvorena.

**Rešenje.** Model javlja mikrokontroleru da je pretvarač spreman: PWM radi i meki start je
završen ([Signal „pretvarač spreman“](referenca/power-stage.md)). Dok signala nema, korak
upravljanja drži regulator u početnom stanju, kao u otvorenoj sprezi:

```c
if (loop.closed && ready)
{
    d = Regulator_PID(&regulator, r, y);
}
else
{
    d = REGULATOR_PARAMS.d0;
    Regulator_reset(&regulator, y);
}
```

Kada pretvarač ponovo krene, regulator počinje od `d0` i mirno dolazi do reference. Stanje
signala se vidi u prozoru Expressions kao `loop.ready`. Promenljiva `loop.closed` pri tome
ostaje onakva kakvu je korisnik upisao: program je ne menja.

:::{admonition} Wind-up dok pretvarač radi je druga tema
:class: note

Signal „pretvarač spreman“ sprečava sabiranje greške dok pretvarač **ne radi**. Dok pretvarač
radi, faktor ispune može da dođe do ograničenja `dMin` ili `dMax`, na primer pri velikom
skoku reference, i integralno dejstvo tada takođe raste bez efekta. To je integralni wind-up,
tema termina 4, i on se rešava u samom regulatoru.
:::

(prenaponska-zastita)=
## Prenaponska zaštita

### Šta je prenapon

Svaki deo pretvarača ima najveći napon koji podnosi. Prenapon znači da je izlazni napon prešao
vrednost za koju su delovi predviđeni. Na pravom pretvaraču od 24 V posledice su:

- **izlazni kondenzator**, predviđen na primer za 35 V, probija se ili se trajno oštećuje,
- **potrošač**, uređaj koji se napaja sa 24 V, dobija previsok napon i strada,
- kod podizača napon raste i na **prekidaču i diodi**, koji se probijaju kada se pređe njihov
  dozvoljeni napon.

Do prenapona dovode baš greške kakve su moguće i na vežbi: nestabilan ili previše agresivan
regulator, program koji je stao, preveliki skok reference.

### Šta zaštita radi

Kada izlazni napon pređe prag, model isključuje prekidač i **pamti grešku**: lampica
**Prenapon** svetli. Prag je oko 1.4 puta veći od napona radne tačke:

| Pretvarač | Radna tačka | Prag |
|---|---:|---:|
| spuštač | 24 V | 34 V |
| podizač | 50 V | 70 V |
| invertujući spuštač-podizač | 36 V | 50 V |
| flyback | 24 V | 34 V |
| spuštač-podizač sa četiri prekidača | 24 V | 34 V |

Greška se briše samo tasterom **RESET**. Ni tada pretvarač ne kreće sam: PWM Enable mora da se
isključi i ponovo uključi. To je uobičajeno pravilo u industriji, iz dva razloga:

- **uzrok greške obično ostaje.** Kada pretvarač stane, napon opadne ispod praga, ali loš
  regulator je i dalje loš. Pretvarač koji bi sam ponovo krenuo ponovo bi doveo do prenapona,
  i tako u krug,
- **čovek treba da zna da se nešto desilo.** Zapamćena greška ostaje vidljiva dok je neko ne
  potvrdi. Uređaj ponovo kreće samo na novu komandu, kada je korisnik proverio uzrok.

### Zašto zaštita postoji kada se HIL ne može oštetiti

1. **Postavka se ponaša kao pravi uređaj.** Isti postupak posle greške važi i za pravi
   pretvarač.
2. **Eksperiment ostaje smislen.** Bez zaštite bi napon pri nestabilnom regulatoru otišao do
   vrednosti koje nijedan pravi pretvarač ne bi preživeo. Mikrokontroler meri napon samo do
   75 V (3 V na pinu puta 25): iznad toga merenje se zasiti i regulator radi sa pogrešnom
   vrednošću. Snimak takvog odziva ne govori ništa o pravom pretvaraču.
3. **Lampica ukazuje na grešku u regulatoru.** Ako se **Prenapon** upali pri zatvaranju sprege
   ili pri skoku reference, projekat regulatora je nestabilan ili previše agresivan, pa ga
   treba proveriti pre sledećeg pokušaja.

### Šta zaista štiti opremu

Na postavci fizički može da strada samo jedno: **analogni ulaz mikrokontrolera**, ako na pin
dođe više od 3.3 V. Od toga ne štiti prenaponska zaštita nego podešavanje analognih izlaza
modela. Izlazi AO1 i AO2 su ograničeni na opseg od 0 do 3 V, pa na pin LaunchPad-a ne može da
dođe više od 3 V, kakav god napon model izračunao.

## Meki start

Posle dozvole model ne primenjuje odmah faktor ispune koji šalje mikrokontroler, nego ga
ograničava rampom od 0 do 1 za 50 ms. LC filtar pretvarača je slabo prigušen: bez mekog starta
izlazni napon spuštača pri uključenju preskoči skoro dvostruko i prenaponska zaštita bi
isključila pretvarač već pri pokretanju. Signal „pretvarač spreman“ se postavlja tek kada se
rampa završi, pa regulator kreće iz stanja blizu radne tačke.

## Stanja pretvarača

Sve navedeno se može prikazati kao pet stanja modela i prelazi između njih. Meki start i Spreman
su grupisani u stanje „Pretvarač radi“, jer iz oba važe isti prelazi:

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
    state "Čeka komandu" as Wait
    [*] --> Off
    Off --> On: PWM Enable i program radi
    On --> Off: PWM Enable 0 ili program ne radi
    On --> Fault: prenapon
    Fault --> Wait: RESET
    Wait --> Off: PWM Enable 0
```

| Stanje | PWM | MCU radi | Prenapon | `loop.ready` |
|---|---|---|---|---|
| Isključen | ne radi | svetli ako program radi | ne svetli | 0 |
| Meki start | radi, `d` raste rampom | svetli | ne svetli | 0 |
| Spreman | radi | svetli | ne svetli | 1 |
| Greška | ne radi | svetli ako program radi | svetli | 0 |
| Čeka komandu | ne radi | svetli ako program radi | ne svetli | 0 |

Regulator radi samo u stanju **Spreman**, i to samo kada je `loop.closed = 1`.

## Provera zaštita

Zaštite se mogu isprobati na ispravnoj postavci, u zatvorenoj sprezi, na radnoj tački. Za svaku
proveru korisno je snimati `Vout` u prozoru Capture.

| Provera | Postupak | Očekivano ponašanje |
|---|---|---|
| Program radi | u CCS-u **Suspend**, zatim **Resume** | posle Suspend lampica **MCU radi** se gasi i napon pada (kod podizača na ulazni napon, jer struja i dalje teče kroz diodu), posle Resume pretvarač sam kreće mekim startom i vraća se na referencu |
| Pretvarač spreman | isključiti **PWM Enable**, sačekati nekoliko sekundi, ponovo ga uključiti | dok PWM ne radi, `loop.ready = 0`, posle uključenja napon mirno dolazi do reference, bez preskoka i bez prenapona |
| Prenapon | u Expressions upisati `regulator.par.dMin = 0.8` | regulator mora da šalje bar `d = 0.8`, napon raste preko praga, lampica **Prenapon** svetli i pretvarač se isključuje |
| Postupak posle greške | vratiti `regulator.par.dMin = 0`, pritisnuti **RESET**, isključiti i ponovo uključiti **PWM Enable** | posle RESET pretvarač ne kreće sam, posle nove komande napon se vraća na referencu |

Postupak posle greške u opštem slučaju:

1. otkloniti uzrok: ako je greška nastala posle skoka reference, vratiti referencu na manju
   vrednost, a ako je regulator nestabilan, upisati `loop.closed = 0`,
2. pritisnuti **RESET**,
3. isključiti i ponovo uključiti **PWM Enable**.
