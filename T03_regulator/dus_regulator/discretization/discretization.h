/**
 * @file    discretization.h
 * @brief   Perioda odabiranja i rezolucija A/D i D/A konverzije.
 *
 * Regulator na mikrokontroleru meri pretvarac i upravlja njime samo preko A/D i D/A konverzije:
 *
 *   y_t --A/D--> y_d --regulator--> u_d --D/A--> u_t
 *
 *   y_t  napon na analognom izlazu HIL-a (ulaz MCU-a) [V]
 *   y_d  odbirak y_t u trenutku kT, kvantovan na AD_BITS
 *   u_d  napon na pinu koji se upisuje u D/A, 3.3 V * d
 *   u_t  napon na analognom ulazu HIL-a: u_d kvantovan na DA_BITS
 *        i zadrzan do sledeceg odbirka (kolo zadrske nultog reda)
 *
 * Mogu da se menjaju samo SAMPLE_PERIOD_S, AD_BITS i DA_BITS, ostale vrednosti odredjuje
 * hardver. Promena nije deo zadatka u terminu 3. Koeficijenti regulatora racunaju se iz
 * SAMPLE_PERIOD_S, pa je posle promene periode dovoljno ponovo prevesti projekat. Uticaj
 * kvantizacije se posmatra tako sto se AD_BITS ili DA_BITS smanji i odziv uporedi sa
 * odzivom pri punoj rezoluciji.
 *
 * Perioda PWM-a D/A konverzije ima 2^DA_BITS taktova od 100 MHz, za DA_BITS = 10 to je oko
 * 10 us, a za 16 bita oko 655 us, duze od T. Nova vrednost vazi od sledece periode PWM-a,
 * pa sa vise bita izlaz D/A kasnije prati regulator (da_converter.h).
 */
#ifndef DISCRETIZATION_H
#define DISCRETIZATION_H

#define SAMPLE_PERIOD_S     0.0001f     /* T [s], 100 us = perioda PWM-a u HIL modelu */

/* A/D, HIL -> MCU */
#define AD_BITS             12          /* 1..12 bitova, manje od 12 simulira grublji A/D */
#define AD_FULL_SCALE_V     3.0f        /* referenca ADC-a [V] */
#define AD_HARDWARE_BITS    12          /* rezolucija ADC-a u F28379D */

/* D/A, MCU -> HIL (PWM + RC filtar) */
#define DA_BITS             10          /* 4..16 bitova, vise bita: niza ucestanost PWM-a */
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
