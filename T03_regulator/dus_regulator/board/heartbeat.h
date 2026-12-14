/**
 * @file    heartbeat.h
 * @brief   Signal "program radi" ka HIL-u: GPIO1 -> HIL DI2.
 *
 * Pin menja stanje na svakih HEARTBEAT_HALF_PERIOD_S (1 ms). Vreme se meri brojem zavrsenih
 * koraka upravljanja, pa se za T = 100 us pin menja posle svakog 10. koraka. HIL model
 * dozvoljava PWM pretvaraca samo dok te promene stizu.
 * Kada program ne radi (reset, ucitavanje, zaustavljanje u debageru, prekid koji se ne
 * izvrsava), pin miruje i model iskljucuje prekidac pretvaraca, bez obzira na napon na ulazu
 * AI3. Bez ovog signala HIL bi nastavio da koristi poslednji faktor ispune i kada program stane.
 *
 * Upotreba: modul nije potrebno pozivati ni menjati. Heartbeat_init se poziva iz
 * ControlLoop_start, a Heartbeat_tick iz prekida tajmera, na kraju svakog koraka upravljanja
 * (control_loop.c). Pri drugoj periodi odabiranja broj koraka se ponovo racuna, pa pin i dalje
 * menja stanje priblizno svake 1 ms. Za T vece od 1 ms pin se menja u svakom koraku.
 */
#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#define HEARTBEAT_HALF_PERIOD_S     0.001f      /* vreme izmedju dve promene pina [s] */

/**
 * @brief  Podesava GPIO1 kao izlaz na 0 i racuna koliko koraka traje jedna poluperioda.
 *
 * Za T = 100 us i poluperiodu 1 ms pin se menja posle svakih 10 koraka. HIL model prihvata
 * razmak izmedju dve promene od 0.5 do 3 ms.
 *
 * @param  samplePeriodSeconds  perioda odabiranja T [s]
 */
void Heartbeat_init(float samplePeriodSeconds);

/**
 * @brief  Broji korake i menja stanje pina posle svake poluperiode.
 *
 * Poziva se na kraju svakog koraka upravljanja, iz prekida tajmera, pa promena pina potvrdjuje
 * da je korak zaista izvrsen.
 */
void Heartbeat_tick(void);

#endif /* HEARTBEAT_H */
