/**
 * @file    main.c
 * @brief   Regulacija izlaznog napona DC/DC pretvaraca simuliranog na HIL404.
 *
 * Prekid tajmera poziva controlStep() svake periode T, odnosno u trenucima kT. Tok signala
 * u jednom koraku:
 *
 *   HIL AO2 -> MCU_AI2 --A/D--> r    referenca [V], zadaje se u HIL SCADA-i
 *   HIL AO1 -> MCU_AI1 --A/D--> y    izlazni napon pretvaraca [V]
 *   d = regulator(r, y)
 *   d --D/A--> MCU_AO3 -> HIL AI3    faktor ispune
 *
 * Pinovi su opisani u ad_converter.h i da_converter.h, a skaliranje uz VOLTS_PER_PIN_VOLT,
 * ispod.
 *
 * Program je isti za sve pretvarace, jer svi HIL modeli imaju iste signale i isto
 * skaliranje. Na vezbi je potrebno izmeniti samo:
 *   - parametre regulatora u strukturi REGULATOR_PARAMS, ispod,
 *   - telo funkcije Regulator_PID u control/regulator.c.
 *
 * Perioda odabiranja i rezolucija A/D i D/A mogu da se promene u discretization.h, ali to
 * nije deo zadatka u terminu 3. Poziv regulatora u controlStep(), uz komentar "izbor
 * regulatora", menja se samo kada se doda nova varijanta regulatora.
 *
 * Za pracenje u prozoru Expressions u CCS-u sluze promenljive loop (r, y, e, d, closed,
 * ready) i regulator (P, I, D, bi, cD, dD). Sprega se zatvara upisom loop.closed = 1.
 * Regulator radi samo dok je pretvarac spreman (loop.ready, power_stage.h), inace je d = d0.
 */

#include "board/board.h"
#include "board/led.h"
#include "board/power_stage.h"
#include "board/control_loop.h"
#include "discretization/discretization.h"
#include "discretization/ad_converter.h"
#include "discretization/da_converter.h"
#include "control/regulator.h"

/* ---------------- Parametri ---------------- */

/* Upisati vrednosti K, Ti, Td, N i d0 izracunate za svoj pretvarac pri projektovanju
   regulatora, po uputstvu za termin 3. Jedinice polja su u opisu RegulatorParams
   (regulator.h). Ti = 0 iskljucuje integralno, a Td = 0 diferencijalno dejstvo.
   T, dMin i dMax se ne menjaju. */
static const RegulatorParams REGULATOR_PARAMS =
{
    .K    = 0.0f,               /* [1/V]           */
    .Ti   = 0.0f,               /* [s]             */
    .Td   = 0.0f,               /* [s]             */
    .N    = 0.0f,
    .T    = SAMPLE_PERIOD_S,
    .d0   = 0.0f,               /* radna tacka     */
    .dMin = 0.0f,
    .dMax = 0.8f,               /* isto kao u HIL modelu */
};

/* Skaliranje, u paru sa HIL modelom:
     HIL AO1 = Vout / 25,  HIL AO2 = r / 25,  HIL AI3 -> d = AI3 / 3.3 */
#define VOLTS_PER_PIN_VOLT  25.0f       /* volti pretvaraca po voltu na pinu */
#define DUTY_PIN_VOLTS      3.3f        /* napon na pinu za d = 1 [V] */

/** Signali petlje, za pracenje u prozoru Expressions u CCS-u. */
typedef struct
{
    float r;            /* referenca [V]                         */
    float y;            /* izlazni napon [V]                     */
    float e;            /* greska r - y [V]                      */
    float d;            /* faktor ispune                         */
    int   closed;       /* 0 = otvorena sprega (d = d0), 1 = PID */
    int   ready;        /* 1 = pretvarac radi i meki start je zavrsen */
} LoopSignals;

volatile LoopSignals loop;      /* volatile: debager vidi stvarne vrednosti */
Regulator regulator;            /* parametri, koeficijenti i stanje regulatora */

/**
 * @brief  Jedan korak upravljanja: meri r i y, racuna d i salje ga HIL-u.
 *
 * Poziva je prekid tajmera svake periode T (control_loop.h). Regulator radi samo kada je
 * sprega zatvorena i pretvarac spreman. Inace se salje d0, a regulator se vraca u pocetno
 * stanje, pa u prvom koraku zatvorene sprege P daje K*(r - y), a I i D pocinju bez skoka.
 * Signali se upisuju u loop samo radi pracenja i ne uticu na upravljanje.
 */
static void controlStep(void)
{
    float r = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI2);
    float y = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI1);
    float d;
    int ready = PowerStage_isReady();

    /* dok pretvarac ne radi, regulator ne sabira gresku: drzi se u pocetnom stanju */
    if (loop.closed && ready)
    {
        d = Regulator_PID(&regulator, r, y);        /* izbor regulatora */
    }
    else
    {
        d = REGULATOR_PARAMS.d0;
        Regulator_reset(&regulator, y);
    }

    DAConverter_write(MCU_AO3, DUTY_PIN_VOLTS * d);

    loop.r = r;
    loop.y = y;
    loop.e = r - y;
    loop.d = d;
    loop.ready = ready;
}

/**
 * @brief  Podesava mikrokontroler i periferije, pokrece petlju upravljanja i trepce LED.
 *
 * Redosled je bitan: periferije se podesavaju dok su prekidi zabranjeni, a prekidi se
 * dozvoljavaju poslednji, kada je sve spremno za prvi korak. Program pocinje u otvorenoj
 * sprezi (loop.closed = 0). Pozadinska petlja svakih 500 ms osvezava LED diode, a korak
 * upravljanja se izvrsava u prekidu kad god istekne T.
 */
int main(void)
{
    Board_init();
    Led_init();
    PowerStage_init();

    ADConverter_init(MCU_AI1);
    ADConverter_init(MCU_AI2);
    DAConverter_init(MCU_AO3);
    Regulator_init(&regulator, &REGULATOR_PARAMS);

    loop.closed = 0;
    ControlLoop_start(SAMPLE_PERIOD_S, controlStep);
    Board_enableInterrupts();

    for (;;)
    {
        /* plava dioda treperi dok program radi, a crvena svetli dok radi regulator,
           crvena ne moze da svetli ako plava ne treperi, odnosno ako program ne radi */

        Led_toggle(LED_BLUE);
        if (loop.closed && loop.ready)
        {
            Led_on(LED_RED);
        }
        else
        {
            Led_off(LED_RED);
        }
        Board_delayMs(500U);
    }
}
