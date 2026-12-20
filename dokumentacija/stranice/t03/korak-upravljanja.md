# Jedan korak upravljanja

Diskretni regulator radi u trenucima kT. U svakom trenutku program uradi isti niz koraka:
izmeri referencu i izlazni napon, izračuna faktor ispune i pošalje ga pretvaraču.

Na vežbi je u ovom koraku potrebno napisati telo funkcije {c:func}`Regulator_PID` u
`control/regulator.c` i upisati parametre {c:var}`REGULATOR_PARAMS` u `main.c`.

## Poziv iz prekida tajmera

Korak upravljanja je funkcija `controlStep()` u `main.c`. Ne poziva je `main()`, nego
**prekid tajmera**: CPU tajmer 0 broji taktove procesora i posle tačno T = 100 µs traži prekid.
Procesor tada prekida ono što radi (pozadinsku petlju sa LED diodama), izvršava prekidnu rutinu
`timerInterrupt()` iz `board/control_loop.c` i vraća se u pozadinsku petlju.

Prekidna rutina ne poziva `controlStep()` po imenu, nego preko pokazivača `userStep` tipa
{c:type}`ControlStepFunction`, u koji je `ControlLoop_start(SAMPLE_PERIOD_S, controlStep)`
upisao adresu funkcije `controlStep()`. Zato modul `board/control_loop` ne uključuje `main.c`.
Posle koraka upravljanja prekidna rutina poziva `Heartbeat_tick()`, koji šalje signal „program
radi“, i na kraju potvrđuje prekid pozivom `Interrupt_clearACKGroup()`.

Brojevi na strelicama su redosled izvršavanja, a napomene (1) do (7) u odeljku Korak po korak imaju svoju numeraciju.

```mermaid
sequenceDiagram
    autonumber
    participant TMR as CPU tajmer 0
    participant ISR as timerInterrupt<br/>(control_loop.c)
    participant STEP as controlStep<br/>(main.c)
    participant AD as ADConverter_sample
    participant REG as Regulator_PID
    participant DA as DAConverter_write
    TMR->>ISR: prekid, svakih T = 100 µs
    ISR->>STEP: userStep()
    STEP->>AD: MCU_AI2
    AD-->>STEP: napon na pinu → r = 25 × napon
    STEP->>AD: MCU_AI1
    AD-->>STEP: napon na pinu → y = 25 × napon
    STEP->>STEP: ready = PowerStage_isReady()
    alt loop.closed = 1 i ready = 1
        STEP->>REG: Regulator_PID(&regulator, r, y)
        REG-->>STEP: d
    else otvorena sprega ili pretvarač nije spreman
        STEP->>STEP: d = d0, Regulator_reset(&regulator, y)
    end
    STEP->>DA: MCU_AO3, 3.3 × d
    STEP->>STEP: loop.r, loop.y, loop.e, loop.d, loop.ready
    STEP-->>ISR: povratak
    ISR->>ISR: Heartbeat_tick(): program radi
    ISR->>ISR: Interrupt_clearACKGroup: potvrda, može sledeći prekid
```

Mikrokontroler je sa HIL-om povezan preko Typhoon LaunchPad Interface kartice. Pinovi i
skaliranje signala su u tabeli {ref}`Signali <signali>`.

### Prekid umesto petlje

Koeficijenti diskretnog regulatora (`bi`, `cD`, `dD`) su izračunati za tačno određenu
periodu T. Petlja u `main()` bi se izvršavala onoliko brzo koliko traje njeno telo, a to
zavisi od koda i optimizacije prevodioca. Tajmer meri vreme nezavisno od programa, pa je
razmak između dva koraka uvek T. Perioda T = 100 µs je ista kao perioda PWM-a u HIL modelu
pretvarača i zadaje se konstantom `SAMPLE_PERIOD_S` u `discretization/discretization.h`.

(korak-po-korak)=
## Korak po korak

```{code-block} c
:caption: T03_regulator/dus_regulator/main.c

static void controlStep(void)
{
    float r = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI2); // (1)!
    float y = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI1);
    float d;
    int ready = PowerStage_isReady(); // (2)!

    /* dok pretvarac ne radi, regulator ne sabira gresku: drzi se u pocetnom stanju */
    if (loop.closed && ready) // (3)!
    {
        d = Regulator_PID(&regulator, r, y);        /* izbor regulatora */ // (4)!
    }
    else
    {
        d = REGULATOR_PARAMS.d0;
        Regulator_reset(&regulator, y); // (5)!
    }

    DAConverter_write(MCU_AO3, DUTY_PIN_VOLTS * d); // (6)!

    loop.r = r; // (7)!
    loop.y = y;
    loop.e = r - y;
    loop.d = d;
    loop.ready = ready;
}
```

{.dus-annotations}
1.  `ADConverter_sample` pokreće jednu A/D konverziju i vraća napon na pinu u voltima,
    0 .. 3.0 V. HIL šalje referencu i izlazni napon podeljene sa 25, pa se množenjem sa
    `VOLTS_PER_PIN_VOLT = 25` dobijaju naponi u voltima pretvarača. Detalji:
    {c:func}`ADConverter_sample`.
2.  HIL javlja da li pretvarač zaista radi: PWM je uključen i meki start je završen. Detalji:
    {ref}`Zaštita i redosled rada <pretvarac-spreman>`.
3.  `loop.closed` se menja iz prozora **Expressions** u CCS-u dok program radi. Na početku je 0,
    pa pretvarač radi u otvorenoj sprezi sa `d = d0`. Regulator radi samo kada je sprega
    zatvorena **i** pretvarač spreman.
4.  Ovde se bira regulator, a drugi regulator se uključuje promenom samo ovog poziva. Za PID
    regulator ovaj red se ne menja, jednačine se pišu u telu funkcije `Regulator_PID`. Dodavanje nove varijante je opisano u odeljku
    {ref}`Promena regulatora <promena-regulatora>`.
5.  Dok je sprega otvorena ili pretvarač ne radi, regulator se u svakom koraku vraća u početno
    stanje i pamti poslednje merenje.
6.  HIL čita faktor ispune kao napon na ulazu AI3: `d = AI3 / 3.3`. `DAConverter_write`
    postavlja taj napon preko PWM signala i RC filtra. Detalji:
    {c:func}`DAConverter_write`.
7.  Signali se upisuju u strukturu `loop` samo da bi se videli u **Expressions**. Na
    upravljanje ne utiču.

(otvorena-i-zatvorena-sprega)=
## Zatvaranje sprege

Program uvek kreće u otvorenoj sprezi: `loop.closed = 0`, `d = d0`. Tako se najpre proverava
da li pretvarač u radnoj tački daje očekivani napon, pa se tek onda uključuje regulator.

Regulator ne sme da krene sa stanjem nagomilanim dok nije upravljao pretvaračem. Zato se
{c:func}`Regulator_reset` poziva u svakom koraku dok je sprega otvorena, ali i dok pretvarač
nije spreman, na primer kada je isključen PWM Enable ili je reagovala zaštita. Integralno
dejstvo tada ne sabira grešku `r - 0` dok pretvarač stoji.

| Polje regulatora | Posle reseta | Zašto |
|---|---|---|
| `P` | 0 | u **Expressions** se vidi 0 dok regulator ne radi, u prvom zatvorenom koraku se računa iz greške |
| `I` | 0 | integralno dejstvo kreće od nule |
| `D` | 0 | diferencijalno dejstvo nema „istoriju“ |
| `yOld` | trenutno `y` | razlika `y - yOld` u prvom zatvorenom koraku je mala, pa D dejstvo ne daje impuls |

U prvom koraku zatvorene sprege integralno i diferencijalno dejstvo ne menjaju `d`, pa se
`d` razlikuje od `d0` samo za proporcionalno dejstvo. Ono zavisi od greške `r - y` u tom
trenutku: ako je pretvarač u radnoj tački i `r` je blizu `y`, prelaz je bez skoka, a ako nije,
`d` odmah skoči za iznos proporcionalnog dejstva.

(funkcija-regulator-pid)=
## Funkcija Regulator_PID

Telo funkcije {c:func}`Regulator_PID` u `control/regulator.c` je deo koji se piše na vežbi.
Dok se jednačine ne upišu, funkcija vraća `d0`, pa zatvaranje sprege ne menja odziv: crvena LED
dioda svetli, a pretvarač i dalje radi sa `d = d0`.

Diferencne jednačine P, I i D dejstva i formule za koeficijente su date u opisu modula
[regulator](referenca/regulator.md) (komentar na početku `control/regulator.h`), a izvode se u
uputstvu za termin 3. Redosled računanja je bitan i naveden je u opisu funkcije
{c:func}`Regulator_PID`. Funkcija ne proverava da li je
sprega zatvorena ni da li je pretvarač spreman, to radi `controlStep()`.

Parametri, koeficijenti i stanje regulatora se nalaze u jednoj strukturi tipa
{c:struct}`Regulator`, pa se u **Expressions** jednim unosom, `regulator`, vidi celo stanje.
Funkcija dobija pokazivač `&regulator`, a ne kopiju strukture, da bi izmene `I`, `D` i `yOld`
ostale sačuvane za sledeći korak.

Funkcija dobija `r` i `y` u voltima pretvarača i vraća faktor ispune `d`, bez jedinice. Ostale
veličine iz jednačina čita preko pokazivača `reg`:

| Oznaka u jednačinama | U kodu | Jedinica |
|---|---|---|
| K | `reg->par.K` | [1/V] |
| d0, dMin, dMax | `reg->par.d0`, `reg->par.dMin`, `reg->par.dMax` | bez jedinice |
| bi, cD, dD | `reg->bi`, `reg->cD`, `reg->dD` | `bi` i `dD` u [1/V], `cD` bez jedinice |
| P(k), I(k), D(k), y(k-1) | `reg->P`, `reg->I`, `reg->D`, `reg->yOld` | `P`, `I`, `D` bez jedinice, `yOld` u [V] |

Pojačanje K je u [1/V] jer je greška u voltima pretvarača, a `d` bez jedinice: greška od 1 V
menja faktor ispune za K. Parametri `Ti`, `Td`, `N` i perioda `T = SAMPLE_PERIOD_S` se ne
pojavljuju u telu funkcije. Iz njih i iz K funkcija {c:func}`Regulator_init` jednom, pre
pokretanja tajmera, računa koeficijente `bi`, `cD` i `dD`, pa `Regulator_PID` množi gotovim
koeficijentima. Izlaz se ograničava na opseg [`dMin`, `dMax`] funkcijom `sat` iz
`control/regulator.c`. Integral se ne
ograničava, a postupak protiv nagomilavanja integralnog dejstva je tema termina 4.

(promena-regulatora)=
## Promena regulatora

Svaki regulator se definiše kao posebna funkcija oblika `d = Regulator_xxx(&regulator, r, y)`.

Novu varijantu regulatora potrebno je implementirati na tri mesta:

1. deklaracija u `control/regulator.h`,
2. funkcija u `control/regulator.c`,
3. poziv u funkciji `controlStep()` u `main.c`.

Šablon funkcije regulatora se nalazi na kraju fajlova `regulator.h` i `regulator.c`.
Nova funkcija koristi postojeće parametre i stanje regulatora, pa se `Regulator_init`
i `Regulator_reset` ne menjaju.

## Kvalifikator `volatile`

Strukturu `loop` koriste i program i debager, ali na različite načine. Program upisuje
`loop.r`, `loop.y`, `loop.e` i `loop.d`, a čita ih samo debager. Promenljivu `loop.ready`
upisuje korak upravljanja, a čita je i pozadinska petlja za crvenu LED diodu. Obrnuto,
`loop.closed` program samo čita, a menja ga debager. Prevodilac vidi samo program, pa bi pri
optimizaciji smeo da zadrži vrednosti u registrima procesora ili da upise koje niko ne čita
odloži ili izostavi. Reč `volatile` mu to zabranjuje: svako čitanje i svaki upis zaista idu u
memoriju, pa debager prikazuje stvarne vrednosti, a promena `loop.closed` deluje već u
sledećem koraku.

## Vremensko ograničenje

Korak mora da se završi pre sledećeg prekida, dakle za manje od T. Ako traje duže, svaki
sledeći korak kreće sa zakašnjenjem, razmak između merenja više nije T, a koeficijenti
regulatora više ne odgovaraju stvarnoj periodi. Zato se u koraku ništa ne ispisuje, a jedino
čekanje je kraj A/D konverzije.

Oba merenja se obave na početku koraka, odmah posle prekida. U odnosu na T = 100 µs njihovo
trajanje se zanemaruje, pa se
smatra da su `r` i `y` izmereni u trenutku kT. Novi faktor ispune ne deluje odmah: EPWM modul
preuzima novu vrednost na početku svoje sledeće periode, najkasnije posle jedne periode PWM-a
(za `DA_BITS = 10` to je 1024 takta od 10 ns, oko 10 µs). Do sledećeg upisa EPWM drži isti
faktor ispune, kao kolo zadrške nultog reda. RC filtar taj signal usrednjava u napon na AI3,
pa napon ne skoči odmah na novu vrednost, nego joj se približava sa vremenskom konstantom
RC = 0.1 ms, koja je jednaka periodi T.

## Povezane stranice

- [Referenca: glavni program](referenca/main.md): sve funkcije i promenljive iz `main.c`
- [Referenca: regulator](referenca/regulator.md): jednačine, strukture, `Regulator_PID`
- [Referenca: upravljačka petlja](referenca/control-loop.md): podešavanje tajmera i prekid
- [Referenca: perioda odabiranja i rezolucija](referenca/discretization.md): korak A/D i D/A
  konverzije

Funkcija se piše, a program pokreće na postavci po postupku sa stranice
[Rad sa C-HIL okruženjem](rad-sa-postavkom.md).
