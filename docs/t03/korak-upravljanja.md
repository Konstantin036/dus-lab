# Jedan korak upravljanja

Diskretni regulator radi u trenucima kT. U svakom trenutku program uradi isti niz koraka:
izmeri referencu i izlazni napon, izračuna faktor ispune i pošalje ga pretvaraču. Ova strana
prati taj niz od prekida tajmera do upisa na izlaz.

## Ko poziva korak upravljanja

Korak upravljanja je funkcija `controlStep()` u `main.c`. Ne poziva je `main()`, nego
**prekid tajmera**: CPU tajmer 0 broji taktove procesora i posle tačno T sekundi traži prekid.
Procesor tada prekida ono što radi (pozadinsku petlju sa LED diodama), izvrši `controlStep()`
i vrati se.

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
    alt loop.closed = 1
        STEP->>REG: Regulator_PID(&regulator, r, y)
        REG-->>STEP: d
    else otvorena sprega
        STEP->>STEP: d = d0, Regulator_reset(&regulator, y)
    end
    STEP->>DA: MCU_AO3, 3.3 × d
    STEP->>STEP: loop.r, loop.y, loop.e, loop.d
    STEP-->>ISR: povratak
    ISR->>ISR: Interrupt_clearACKGroup: potvrda, može sledeći prekid
```

### Zašto prekid, a ne petlja u `main()`

Koeficijenti diskretnog regulatora (`bi`, `cD`, `dD`) izračunati su za tačno određenu
periodu T. Petlja u `main()` bi se izvršavala onoliko brzo koliko traje njeno telo, a to
zavisi od koda i optimizacije prevodioca. Tajmer meri vreme nezavisno od programa, pa je
razmak između dva koraka uvek T.

### Zašto `control_loop` prima pokazivač na funkciju

`ControlLoop_start(SAMPLE_PERIOD_S, controlStep)` predaje tajmeru *adresu* funkcije koju
treba da poziva. Tako modul `board/control_loop` ne zna ništa o regulatoru i ne uključuje
`main.c`: isti modul bi radio i sa potpuno drugim programom. Tip te funkcije je
[`ControlStepFunction`](referenca/control-loop.md), funkcija bez parametara i bez povratne
vrednosti.

## Korak po korak

```c title="T03_regulator/dus_regulator/main.c"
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

1.  `ADConverter_sample` pokreće jednu A/D konverziju i vraća napon na pinu u voltima,
    0 .. 3.0 V. HIL na izlaz AO2 šalje referencu podeljenu sa 25, pa se množenjem sa
    `VOLTS_PER_PIN_VOLT = 25` dobija referenca u voltima pretvarača. Isto važi za izlazni napon
    na AO1. Detalji: [A/D konverzija](referenca/ad-converter.md#ADConverter_sample).
2.  HIL javlja da li pretvarač zaista radi: PWM je uključen i meki start je završen. Detalji:
    [Zaštita i redosled rada](zastita.md#pretvarac-spreman).
3.  `loop.closed` se menja iz prozora **Expressions** u CCS-u dok program radi. Na početku je 0,
    pa pretvarač radi u otvorenoj sprezi sa `d = d0`. Regulator radi samo kada je sprega
    zatvorena **i** pretvarač spreman.
4.  Ovde se bira regulator. Svaki regulator je funkcija oblika
    `d = Regulator_xxx(&regulator, r, y)`, pa se drugi regulator uključuje promenom samo ovog
    poziva.
5.  Dok je sprega otvorena ili pretvarač ne radi, regulator se u svakom koraku vraća u početno
    stanje i pamti poslednje merenje. Kada regulator krene, prvi korak počinje od `d0`, bez skoka.
6.  HIL čita faktor ispune kao napon na ulazu AI3: `d = AI3 / 3.3`. `DAConverter_write`
    postavlja taj napon preko PWM signala i RC filtra. Detalji:
    [D/A konverzija](referenca/da-converter.md#DAConverter_write).
7.  Signali se upisuju u strukturu `loop` samo da bi se videli u **Expressions**. Na
    upravljanje ne utiču.

## Otvorena i zatvorena sprega

Program uvek kreće u otvorenoj sprezi: `loop.closed = 0`, `d = d0`. Tako se najpre proverava
da li pretvarač u radnoj tački daje očekivani napon, pa tek onda uključuje regulator.

Prelaz u zatvorenu spregu mora biti bez udara. Zato se, dok je sprega otvorena, u svakom
koraku poziva [`Regulator_reset`](referenca/regulator.md#Regulator_reset):

| Stanje | Vrednost posle `Regulator_reset(&regulator, y)` | Zašto |
|---|---|---|
| `I` | 0 | integralno dejstvo kreće od nule, pa je prvi `d` blizu `d0` |
| `D` | 0 | diferencijalno dejstvo nema „istoriju" |
| `yOld` | trenutno `y` | razlika `y - yOld` u prvom zatvorenom koraku je mala, pa D dejstvo ne daje impuls |

Isti mehanizam radi i kada pretvarač stane, na primer kada se isključi PWM Enable ili reaguje
zaštita. Regulator tada ne vidi da `d` više ne deluje na napon, pa bi integralno dejstvo
sabiralo grešku `r - 0` i za nekoliko milisekundi otišlo u zasićenje. Zato se regulator, dok
pretvarač nije spreman, drži u početnom stanju, a kada pretvarač ponovo krene, nastavlja bez
udara.

## Zašto `&regulator` i zašto struktura

Regulator ima **stanje**: integralno i diferencijalno dejstvo i prethodno merenje moraju da se
pamte od jednog koraka do drugog. Sve to, zajedno sa parametrima i izračunatim koeficijentima,
nalazi se u jednoj strukturi tipa [`Regulator`](referenca/regulator.md#Regulator).

- **Struktura** drži na okupu sve što pripada jednom regulatoru. U **Expressions** se jednim
  unosom, `regulator`, vidi celo njegovo stanje, a u programu bi mogla da postoje i dva
  nezavisna regulatora.
- **Pokazivač** `&regulator` omogućava funkciji da *menja* to stanje. Kada bi se struktura
  predala po vrednosti, funkcija bi dobila kopiju, izmene `I`, `D` i `yOld` bi se izgubile
  posle povratka, a regulator ne bi imao memoriju.

## Zašto je `loop` `volatile`

Strukturu `loop` koriste i program i debager, ali na različite načine. Program upisuje
`loop.r`, `loop.y`, `loop.e`, `loop.d` i `loop.ready`, a nikad ih ne čita, čita ih samo debager. Obrnuto,
`loop.closed` program samo čita, a menja ga debager. Prevodilac vidi samo program, pa bi pri
optimizaciji smeo da zadrži vrednosti u registrima procesora ili da upise koje niko ne čita
odloži ili izostavi. Reč `volatile` mu to zabranjuje: svako čitanje i svaki upis zaista idu u
memoriju, pa debager prikazuje stvarne vrednosti, a promena `loop.closed` deluje već u
sledećem koraku.

## Vremensko ograničenje

Korak mora da se završi pre sledećeg prekida, dakle za manje od T. Ako traje duže, sledeći
prekid čeka da se tekući završi, razmak između koraka više nije T, a koeficijenti regulatora
više ne odgovaraju stvarnoj periodi. Zato u koraku upravljanja nema čekanja ni ispisa: samo dva
merenja, nekoliko računskih operacija i jedan upis na izlaz.

## Gde dalje

- [Referenca: glavni program](referenca/main.md): sve funkcije i promenljive iz `main.c`
- [Referenca: regulator](referenca/regulator.md): jednačine, strukture, `Regulator_PID`
- [Referenca: upravljačka petlja](referenca/control-loop.md): podešavanje tajmera i prekid
