# Pojmovi

{.dus-lead}
Skraćenice i stručni izrazi koji se koriste u dokumentaciji. Objašnjenje skraćenice se na
svakoj stranici prikazuje kada se pokazivač miša zadrži iznad nje.

```{glossary}
A/D
  Analogno-digitalna konverzija: napon na pinu mikrokontrolera (kontinualan signal) se pretvara u broj (digitalan signal).

C-HIL
  Controller-in-the-loop: okruženje u kom isti regulator, na istom mikrokontroleru kao u stvarnom sistemu, upravlja modelom procesa koji se u realnom vremenu izvršava na HIL simulatoru.

C2000Ware
  Softverski paket za Texas Instruments C2000 mikrokontrolere. Projekat iz njega koristi biblioteku driverlib za rad sa periferijama i fajlove za pokretanje mikrokontrolera (folder `device`).

CCS
  Code Composer Studio: razvojno okruženje za Texas Instruments mikrokontrolere.

D/A
  Digitalno-analogna konverzija: broj iz programa (digitalan signal) se pretvara u napon na pinu (analogni signal). Mehanizam PWM signala i RC filtra.

faktor ispune
  Deo periode PWM signala u kom je prekidač pretvarača uključen, vrednost od 0 do 1. U kodu se označava sa `d`.

GPIO
  Digitalni pin opšte namene (General-Purpose Input/Output).

HIL
  Hardware-in-the-loop: namenski uređaj (računar) na kom se u realnom vremenu simulira objekat upravljanja.

MCU
  Mikrokontroler (Microcontroller Unit).

meki start
  Rampa od 0 do 1 za 50 ms kojom model posle uključenja pretvarača ograničava faktor ispune, da izlazni napon pri pokretanju ne preskoči i ne aktivira prenaponsku zaštitu. Detaljnije je objašnjeno na stranici Zaštita i redosled rada.

PWM
  Impulsno-širinska modulacija (Pulse-Width Modulation).

PWM Enable
  Padajuća lista na SCADA panelu, sa vrednostima enable i disable, kojom se zadaje komanda za rad pretvarača. Detaljnije je objašnjeno na stranici Zaštita i redosled rada.

SCADA
  Supervisory Control and Data Acquisition: panel za zadavanje i praćenje signala modela.

THCC
  Typhoon HIL Control Center: softver za prevođenje i pokretanje modela, kao i za pokretanje HIL SCADA moda za nadgledanje.
```
