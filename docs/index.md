---
hide:
  - navigation
---

# DUS – računarske vežbe

Dokumentacija za računarske vežbe iz predmeta **Digitalni upravljački sistemi**,
Fakultet tehničkih nauka u Novom Sadu, školska 2026/2027.

Na vežbama se regulator izvršava na mikrokontroleru **TMS320F28379D** (ploča LAUNCHXL-F28379D),
a objekat upravljanja, DC/DC pretvarač, simulira se u realnom vremenu na **Typhoon HIL404**.
Takva postavka zove se *controller-in-the-loop* (C-HIL): regulator je pravi program na pravom
mikrokontroleru, a pretvarač je model koji se ponaša kao pravi uređaj.

```mermaid
flowchart LR
    subgraph PC["Računar"]
        CCS["Code Composer Studio<br/>prevođenje, učitavanje, Expressions"]
        THCC["Typhoon HIL Control Center<br/>model pretvarača, HIL SCADA"]
    end
    subgraph MCU["LAUNCHXL-F28379D"]
        REG["program dus_regulator<br/>A/D → regulator → D/A"]
    end
    subgraph HIL["Typhoon HIL404"]
        PL["model pretvarača<br/>u realnom vremenu"]
    end
    CCS -- USB --> MCU
    THCC -- Ethernet --> HIL
    PL -- "AO1: izlazni napon / 25<br/>AO2: referenca / 25" --> REG
    REG -- "AI3: faktor ispune · 3.3<br/>(PWM + RC filtar)" --> PL
```

## Gde šta tražiti

<div class="grid cards" markdown>

-   :material-play-circle:{ .lg .middle } **Termin 3: regulator u jeziku C**

    ---

    Projekat `dus_regulator`: struktura, šta se menja, signali.

    [:octicons-arrow-right-24: Pregled projekta](t03/index.md)

-   :material-lightbulb-on:{ .lg .middle } **Objašnjenja**

    ---

    Kako program radi i zašto je napravljen baš tako.

    [:octicons-arrow-right-24: Jedan korak upravljanja](t03/korak-upravljanja.md)

-   :material-book-open-variant:{ .lg .middle } **Referenca**

    ---

    Svaka funkcija, struktura i makro: parametri, povratna vrednost,
    odakle se poziva i šta poziva.

    [:octicons-arrow-right-24: Referenca koda](t03/referenca/main.md)

-   :material-github:{ .lg .middle } **Repozitorijum**

    ---

    Izvorni kod projekta za Code Composer Studio i modeli za THCC.

    [:octicons-arrow-right-24: dus-lab na GitHub-u](https://github.com/Konstantin036/dus-lab)

</div>

Teorija (modeli pretvarača, projektovanje regulatora, diskretizacija) nalazi se u uputstvima za
termine. Ova dokumentacija opisuje kod.
