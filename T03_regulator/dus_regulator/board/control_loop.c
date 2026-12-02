/**
 * @file    control_loop.c
 * @brief   Periodicno pozivanje koraka upravljanja preko CPU tajmera 0.
 *
 * Tajmer broji od PERIOD do 0 taktom procesora, na nuli trazi prekid i
 * ponovo se puni, pa jedan ciklus traje PERIOD + 1 takt.
 */
#include <stddef.h>
#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "control_loop.h"

static ControlStepFunction userStep;    /* funkcija koju poziva prekid tajmera */

static __interrupt void timerInterrupt(void)
{
    userStep();
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);      /* tajmer 0 je u grupi 1 */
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

    Interrupt_register(INT_TIMER0, &timerInterrupt);

    CPUTimer_stopTimer(CPUTIMER0_BASE);
    CPUTimer_setPreScaler(CPUTIMER0_BASE, 0U);
    CPUTimer_setPeriod(CPUTIMER0_BASE, cycles - 1U);
    CPUTimer_reloadTimerCounter(CPUTIMER0_BASE);
    CPUTimer_setEmulationMode(CPUTIMER0_BASE, CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    CPUTimer_enableInterrupt(CPUTIMER0_BASE);

    Interrupt_enable(INT_TIMER0);
    CPUTimer_startTimer(CPUTIMER0_BASE);
}
