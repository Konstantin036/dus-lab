/**
 * @file    main.c
 * @brief   Regulacija izlaznog napona DC/DC pretvaraca simuliranog na HIL404.
 *
 * Svakih T prekid tajmera poziva controlStep():
 *
 *   HIL AO2 --A/D--> r    referenca, zadaje se u HIL SCADA
 *   HIL AO1 --A/D--> y    izlazni napon pretvaraca
 *   d = regulator(r, y)
 *   d --D/A--> HIL AI3    faktor ispune
 *
 * Program je isti za sve pretvarace, jer svi HIL modeli imaju isto
 * skaliranje signala. Menjaju se:
 *   - parametri regulatora, ispod;
 *   - perioda odabiranja i rezolucija A/D i D/A, u discretization.h;
 *   - regulator, jednim pozivom u controlStep().
 *
 * Expressions: loop (r, y, e, d, closed) i regulator (P, I, D, bi, cD, dD).
 * Sprega se zatvara upisom loop.closed = 1.
 */
#include "board/board.h"
#include "board/led.h"
#include "board/control_loop.h"
#include "discretization/discretization.h"
#include "discretization/ad_converter.h"
#include "discretization/da_converter.h"
#include "control/regulator.h"

/* ---------------- Parametri ---------------- */

/* Primer iz uputstva (podizac napona); upisati svoje vrednosti. */
static const RegulatorParams REGULATOR_PARAMS =
{
    .K    = 0.00933f,           /* [1/V]           */
    .Ti   = 0.001276f,          /* [s]             */
    .Td   = 0.003051f,          /* [s]             */
    .N    = 17.67f,
    .T    = SAMPLE_PERIOD_S,
    .d0   = 0.30143f,           /* radna tacka     */
    .dMin = 0.0f,
    .dMax = 0.8f,               /* isto kao u HIL modelu */
};

/* Skaliranje, u paru sa HIL modelom:
     HIL AO1 = Vout / 25,  HIL AO2 = r / 25,  HIL AI3 -> d = AI3 / 3.3 */
#define VOLTS_PER_PIN_VOLT  25.0f       /* volti pretvaraca po voltu na pinu */
#define DUTY_PIN_VOLTS      3.3f        /* napon na pinu za d = 1 */

typedef struct
{
    float r;            /* referenca [V]                         */
    float y;            /* izlazni napon [V]                     */
    float e;            /* greska r - y [V]                      */
    float d;            /* faktor ispune                         */
    int   closed;       /* 0 = otvorena sprega (d = d0), 1 = PID */
} LoopSignals;

volatile LoopSignals loop;      /* volatile: debager vidi stvarne vrednosti */
Regulator regulator;            /* parametri, koeficijenti i stanje regulatora */

static void controlStep(void)
{
    float r = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI2);
    float y = VOLTS_PER_PIN_VOLT * ADConverter_sample(MCU_AI1);
    float d;

    if (loop.closed)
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
}

int main(void)
{
    Board_init();
    Led_init();

    ADConverter_init(MCU_AI1);
    ADConverter_init(MCU_AI2);
    DAConverter_init(MCU_AO3);
    Regulator_init(&regulator, &REGULATOR_PARAMS);

    loop.closed = 0;
    ControlLoop_start(SAMPLE_PERIOD_S, controlStep);
    Board_enableInterrupts();

    for (;;)
    {
        /* plava trepce dok program radi, crvena svetli dok je sprega zatvorena */
        Led_toggle(LED_BLUE);
        if (loop.closed)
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
