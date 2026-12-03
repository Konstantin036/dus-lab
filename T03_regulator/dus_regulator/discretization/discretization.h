/**
 * @file    discretization.h
 * @brief   Perioda odabiranja i rezolucija A/D i D/A konverzije.
 *
 * Regulator na mikrokontroleru vidi pretvarac samo kroz A/D i D/A konverziju:
 *
 *   y_t --A/D--> y_d --regulator--> u_d --D/A--> u_t
 *
 *   y_t  napon na analognom izlazu HIL-a (ulaz MCU-a)
 *   y_d  odbirak y_t u trenutku kT, kvantovan na AD_BITS
 *   u_d  vrednost koju izracuna regulator
 *   u_t  napon na analognom ulazu HIL-a: u_d kvantovan na DA_BITS
 *        i zadrzan do sledeceg odbirka (kolo zadrske nultog reda)
 *
 * Menjaju se SAMPLE_PERIOD_S, AD_BITS i DA_BITS. Ostale vrednosti odredjuje hardver.
 * Koeficijenti regulatora racunaju se iz SAMPLE_PERIOD_S, pa se posle promene periode samo
 * ponovo prevede projekat. Manji broj bita simulira grublji konvertor: na odzivu se vidi
 * uticaj kvantizacije.
 */
#ifndef DISCRETIZATION_H
#define DISCRETIZATION_H

#define SAMPLE_PERIOD_S     0.0001f     /* T [s], 100 us = perioda PWM-a u HIL modelu */

/* A/D, HIL -> MCU */
#define AD_BITS             12          /* 1..12, manje od 12 simulira grublji A/D */
#define AD_FULL_SCALE_V     3.0f        /* referenca ADC-a [V] */
#define AD_HARDWARE_BITS    12          /* rezolucija ADC-a u F28379D */

/* D/A, MCU -> HIL (PWM + RC filtar) */
#define DA_BITS             10          /* 4..16, vise bita: niza ucestanost PWM-a */
#define DA_FULL_SCALE_V     3.3f        /* napajanje pinova [V] */

#define AD_LEVELS           (1UL << AD_BITS)                        /* broj nivoa A/D      */
#define AD_LSB_V            (AD_FULL_SCALE_V / (float)AD_LEVELS)    /* korak A/D [V]       */
#define DA_LEVELS           (1UL << DA_BITS)                        /* broj nivoa D/A      */
#define DA_LSB_V            (DA_FULL_SCALE_V / (float)DA_LEVELS)    /* korak D/A [V]       */

#if (AD_BITS < 1) || (AD_BITS > AD_HARDWARE_BITS)
#error "AD_BITS mora biti od 1 do 12"
#endif
#if (DA_BITS < 4) || (DA_BITS > 16)
#error "DA_BITS mora biti od 4 do 16"
#endif

#endif /* DISCRETIZATION_H */
