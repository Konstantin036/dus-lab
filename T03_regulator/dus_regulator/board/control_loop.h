/**
 * @file    control_loop.h
 * @brief   Periodicno pozivanje koraka upravljanja.
 *
 * Koeficijenti diskretnog regulatora vaze samo za periodu T, pa se korak
 * poziva iz prekida CPU tajmera 0, a ne iz petlje u main().
 */
#ifndef CONTROL_LOOP_H
#define CONTROL_LOOP_H

/** Jedan korak upravljanja; mora da se zavrsi za manje od T. */
typedef void (*ControlStepFunction)(void);

/**
 * @brief  Pokrece tajmer. Prvi poziv stize posle Board_enableInterrupts().
 * @param  samplePeriodSeconds  perioda odabiranja T [s]
 * @param  step                 funkcija koja se poziva svakih T
 */
void ControlLoop_start(float samplePeriodSeconds, ControlStepFunction step);

#endif /* CONTROL_LOOP_H */
