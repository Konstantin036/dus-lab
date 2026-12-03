"""Opisi funkcija i makroa iz C2000Ware koje projekat poziva.

Izvor: dokumentacija u zaglavljima biblioteke driverlib (C2000Ware 26.01, f2837xd) i device.c,
device.h. Referenca uz svaku funkciju projekta prikazuje opise funkcija iz C2000Ware koje ona
poziva. Kada se u kodu pojavi nova funkcija iz C2000Ware, opis se dodaje ovde; generator
prijavljuje funkcije bez opisa.
"""

DESCRIPTIONS = {
    # ---- pokretanje (device.c, device.h) i prekidi procesora ----
    "Device_init": "Isključuje watchdog, kopira u RAM funkcije koje ne smeju da rade iz flash "
                   "memorije, podešava flash, takt procesora (PLL, 200 MHz) i takt periferija "
                   "i uključuje takt svim periferijama. Iz `device.c`.",
    "Device_initGPIO": "Otključava registre GPIO pinova, zaključane posle reseta. Iz `device.c`.",
    "DEVICE_DELAY_US": "Makro iz `device.h`: preračunava mikrosekunde u broj ciklusa procesora i "
                       "poziva `SysCtl_delay`, petlju koja traje zadati broj ciklusa.",
    "EINT": "Makro: briše bit INTM procesora, pa procesor prihvata prekide.",
    "ERTM": "Makro: briše bit DBGM, pa debager čita i menja memoriju dok program radi.",
    "DINT": "Makro: postavlja bit INTM procesora, pa procesor ne prihvata prekide.",

    # ---- kontroler prekida (PIE) ----
    "Interrupt_initModule": "Postavlja kontroler prekida (PIE) u poznato stanje: zabranjuje "
                            "prekide, uključuje PIE i briše sve dozvole i zahteve.",
    "Interrupt_initVectorTable": "Upisuje podrazumevanu rutinu za svaki prekid u tabelu prekida.",
    "Interrupt_register": "Upisuje adresu prekidne rutine za zadati prekid u tabelu prekida.",
    "Interrupt_enable": "Dozvoljava prekid u kontroleru prekida. Dozvola u samoj periferiji "
                        "podešava se posebno.",
    "Interrupt_clearACKGroup": "Potvrđuje grupu prekida u kontroleru PIE. Dok grupa nije "
                               "potvrđena, sledeći prekid iz nje ne stiže do procesora.",

    # ---- sistemska kontrola ----
    "SysCtl_disablePeripheral": "Isključuje takt periferije. Za `SYSCTL_PERIPH_CLK_TBCLKSYNC` "
                                "zaustavlja brojače svih EPWM modula.",
    "SysCtl_enablePeripheral": "Uključuje takt periferije. Za `SYSCTL_PERIPH_CLK_TBCLKSYNC` "
                               "istovremeno pokreće brojače svih EPWM modula.",

    # ---- CPU tajmer ----
    "CPUTimer_stopTimer": "Zaustavlja brojanje tajmera.",
    "CPUTimer_setPreScaler": "Upisuje delilac takta tajmera: brojač se smanjuje za 1 na svakih "
                             "prescaler + 1 taktova.",
    "CPUTimer_setPeriod": "Upisuje registar perioda: vrednost od koje brojač kreće posle svakog "
                          "dolaska do nule.",
    "CPUTimer_reloadTimerCounter": "Upisuje vrednost registra perioda u brojač.",
    "CPUTimer_setEmulationMode": "Određuje ponašanje tajmera kada debager zaustavi procesor: staje "
                                 "posle sledećeg odbrojavanja, staje na nuli ili radi dalje.",
    "CPUTimer_enableInterrupt": "Dozvoljava tajmeru da traži prekid kada brojač dođe do nule.",
    "CPUTimer_startTimer": "Pokreće tajmer i ponovo puni brojač iz registra perioda.",

    # ---- GPIO ----
    "GPIO_setPinConfig": "Bira funkciju pina u multiplekseru: običan GPIO ili signal neke "
                         "periferije. Vrednosti su u `pin_map.h`, npr. `GPIO_159_EPWM8A`.",
    "GPIO_setPadConfig": "Podešava električna svojstva pina: push-pull izlaz ili ulaz bez "
                         "otpornika (`GPIO_PIN_TYPE_STD`), pull-up, open-drain, invertovan ulaz.",
    "GPIO_setDirectionMode": "Podešava pin kao ulaz ili izlaz.",
    "GPIO_writePin": "Postavlja izlaz pina na 0 ili 1.",
    "GPIO_togglePin": "Menja stanje izlaza pina.",
    "GPIO_readPin": "Čita trenutni nivo pina, za ulaze i za izlaze.",
    "GPIO_setQualificationMode": "Bira filtar ulaza: sinhronizacija sa taktom, 3 ili 6 uzastopnih "
                                 "istih odabiraka, ili bez filtra.",
    "GPIO_setQualificationPeriod": "Određuje periodu odabiranja filtra ulaza kao delilac takta "
                                   "procesora. Perioda je zajednička za blok od 8 pinova.",

    # ---- ADC ----
    "ADC_setPrescaler": "Podešava delilac takta ADC modula: takt ADC-a je takt procesora "
                        "podeljen deliocem.",
    "ADC_setMode": "Podešava rezoluciju (12 ili 16 bita) i način merenja (u odnosu na masu ili "
                   "diferencijalno) i učitava fabričke korekcije modula.",
    "ADC_setInterruptPulseMode": "Bira trenutak kada ADC javlja kraj konverzije: na kraju "
                                 "odabiranja ili kada je rezultat upisan.",
    "ADC_enableInterrupt": "Uključuje jedan od četiri flega (izvora prekida) ADC modula.",
    "ADC_enableConverter": "Uključuje napajanje analognog dela ADC modula. Pre prvog merenja "
                           "čeka se da se analogni deo stabilizuje.",
    "ADC_setupSOC": "Podešava SOC: šta pokreće konverziju (softver, tajmer, PWM), koji pin se "
                    "meri i koliko taktova procesora traje odabiranje.",
    "ADC_setInterruptSource": "Određuje koji SOC svojim krajem konverzije postavlja izabrani fleg.",
    "ADC_clearInterruptStatus": "Briše fleg, da bi ga sledeći kraj konverzije ponovo postavio.",
    "ADC_forceSOC": "Softverski pokreće konverziju zadatog SOC-a.",
    "ADC_getInterruptStatus": "Vraća `true` ako je fleg postavljen, odnosno ako je konverzija "
                              "završena.",
    "ADC_readResult": "Čita rezultat konverzije zadatog SOC-a. Prima adresu registara rezultata "
                      "(`ADCxRESULT_BASE`), a ne adresu registara za podešavanje.",

    # ---- EPWM ----
    "EPWM_setClockPrescaler": "Podešava delioce takta vremenske baze: takt brojača je takt "
                              "modula podeljen proizvodom dva delioca.",
    "EPWM_setTimeBasePeriod": "Upisuje periodu brojača vremenske baze.",
    "EPWM_setTimeBaseCounter": "Upisuje trenutnu vrednost brojača vremenske baze.",
    "EPWM_setTimeBaseCounterMode": "Bira način brojanja: naviše, naniže, naviše-naniže ili "
                                   "zaustavljen brojač.",
    "EPWM_disablePhaseShiftLoad": "Isključuje učitavanje faznog pomaka: brojač ne preuzima "
                                  "vrednost pri sinhronizaciji sa drugim modulima.",
    "EPWM_setCounterCompareShadowLoadMode": "Uključuje senku COMPARE registra i bira kada modul "
                                            "preuzima novu vrednost, npr. kada brojač dođe do nule.",
    "EPWM_setCounterCompareValue": "Upisuje vrednost COMPARE registra (A, B, C ili D).",
    "EPWM_setActionQualifierAction": "Određuje šta izlaz A ili B radi pri događaju brojača "
                                     "(nula, perioda, jednakost sa COMPARE): ide na 1, na 0, "
                                     "menja stanje ili ostaje.",
    "EPWM_setEmulationMode": "Određuje ponašanje brojača kada debager zaustavi procesor: staje "
                             "posle sledećeg koraka, posle cele periode ili radi dalje.",
}
