/**
 * @file    control_loop.c
 * @brief   Periodicno pozivanje koraka upravljanja preko CPU tajmera 0.
 *
 * Tajmer broji od PERIOD do 0 taktom procesora, na nuli trazi prekid i ponovo se puni, pa
 * jedan ciklus traje PERIOD + 1 takt. Za T = 100 us to je 20000 taktova od 5 ns.
 *
 * Posle svakog koraka javlja HIL-u da program radi (heartbeat.h). Kada se procesor zaustavi u
 * debageru, tajmer staje, pa staje i taj signal.
 */
#include <stddef.h>
#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "heartbeat.h"
#include "control_loop.h"

static ControlStepFunction userStep;    /* funkcija koju poziva prekid tajmera */

/** Prekidna rutina tajmera 0: korak upravljanja, signal "program radi" i potvrda prekida. */
static __interrupt void timerInterrupt(void)
{
    userStep();
    Heartbeat_tick();                                   /* korak je zavrsen */
    /* potvrda kontroleru prekida (PIE): dok grupa 1 nije potvrdjena, sledeci prekid iz nje
       ne stize do procesora. Tajmer 0 je u grupi 1. */
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
}

void ControlLoop_start(float samplePeriodSeconds, ControlStepFunction step)
{
    /* +0.5f zaokruzuje, npr. 19999.9995 -> 20000 */
    uint32_t cycles = (uint32_t)(samplePeriodSeconds * (float)BOARD_CPU_FREQ_HZ + 0.5f);

    if ((step == NULL) || (cycles == 0U))
    {
        return;
    }
    userStep = step;
    Heartbeat_init(samplePeriodSeconds);

    /* upisuje adresu prekidne rutine u tabelu prekida, na mesto prekida tajmera 0 */
    Interrupt_register(INT_TIMER0, &timerInterrupt);

    /* CPUTIMER0_BASE je adresa registara tajmera 0. Tajmer se zaustavlja dok se podesava. */
    CPUTimer_stopTimer(CPUTIMER0_BASE);
    /* delilac takta 0 + 1 = 1: brojac se smanjuje u svakom taktu procesora */
    CPUTimer_setPreScaler(CPUTIMER0_BASE, 0U);
    /* registar perioda: brojac krece od cycles - 1, pa ciklus traje tacno cycles taktova */
    CPUTimer_setPeriod(CPUTIMER0_BASE, cycles - 1U);
    /* upisuje periodu u brojac, da prvi ciklus ne bi poceo od stare vrednosti */
    CPUTimer_reloadTimerCounter(CPUTIMER0_BASE);
    /* kada debager zaustavi procesor, tajmer staje posle sledeceg odbrojavanja */
    CPUTimer_setEmulationMode(CPUTIMER0_BASE, CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    /* tajmer trazi prekid kada brojac stigne do nule */
    CPUTimer_enableInterrupt(CPUTIMER0_BASE);

    /* dozvola prekida tajmera 0 u kontroleru prekida; stize tek posle Board_enableInterrupts */
    Interrupt_enable(INT_TIMER0);
    /* pokrece brojanje od upisane periode */
    CPUTimer_startTimer(CPUTIMER0_BASE);
}
