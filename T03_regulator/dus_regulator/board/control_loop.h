/**
 * @file    control_loop.h
 * @brief   Periodicno pozivanje koraka upravljanja.
 *
 * Koeficijenti diskretnog regulatora vaze samo za periodu T, pa razmak izmedju dva koraka mora
 * biti tacno T. Zato korak poziva prekid CPU tajmera 0, koji meri vreme nezavisno od programa,
 * a ne petlja u main(), cije trajanje zavisi od koda i prevodioca.
 *
 * Modul ne zna sta korak radi: prima pokazivac na funkciju, pa isti modul sluzi bilo kom
 * programu.
 */
#ifndef CONTROL_LOOP_H
#define CONTROL_LOOP_H

/** Funkcija koraka upravljanja, bez parametara. Mora da se zavrsi za manje od T. */
typedef void (*ControlStepFunction)(void);

/**
 * @brief  Pokrece CPU tajmer 0 koji poziva step svakih T.
 *
 * Racuna broj taktova procesora u periodi T, upisuje ga u tajmer i povezuje prekid tajmera
 * sa funkcijom step. Prvi poziv stize posle Board_enableInterrupts(). Za neispravne
 * argumente (step = NULL ili T manje od jednog takta) funkcija ne radi nista.
 *
 * @param  samplePeriodSeconds  perioda odabiranja T [s]
 * @param  step                 funkcija koja se poziva svakih T
 */
void ControlLoop_start(float samplePeriodSeconds, ControlStepFunction step);

#endif /* CONTROL_LOOP_H */
