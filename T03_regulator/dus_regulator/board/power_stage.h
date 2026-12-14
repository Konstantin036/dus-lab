/**
 * @file    power_stage.h
 * @brief   Signal "pretvarac spreman" iz HIL-a: HIL DO1 -> GPIO61.
 *
 * HIL model postavlja signal kada prekidac pretvaraca radi i kada je zavrsen meki start.
 * Signal nestaje kada PWM ne radi: PWM Enable je iskljucen, reagovala je zastita, program ne
 * salje signal "program radi" ili simulacija nije pokrenuta.
 *
 * Dok pretvarac nije spreman, regulator se drzi u pocetnom stanju (d = d0, integral 0), pa
 * ne sabira gresku, a kada pretvarac ponovo krene, sprega se nastavlja od pocetnog stanja.
 *
 * Upotreba u main.c: signal se cita u svakom koraku upravljanja i upisuje u loop.ready, a
 * regulator radi samo kada je sprega zatvorena i pretvarac spreman:
 *
 *   int ready = PowerStage_isReady();
 *   if (loop.closed && ready)
 */
#ifndef POWER_STAGE_H
#define POWER_STAGE_H

#include <stdbool.h>

/**
 * @brief  Podesava GPIO61 kao ulaz sa filtrom smetnji.
 *
 * Promena na ulazu se prihvata tek kada traje 6 uzastopnih odabiraka, pa kratke smetnje na
 * vezi sa HIL-om ne menjaju stanje signala.
 */
void PowerStage_init(void);

/**
 * @brief  Cita signal "pretvarac spreman".
 * @return true dok PWM pretvaraca radi i meki start je zavrsen
 */
bool PowerStage_isReady(void);

#endif /* POWER_STAGE_H */
