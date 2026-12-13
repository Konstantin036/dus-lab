---
html_theme.sidebar_secondary.remove: true
---

# Digitalni upravljački sistemi

{.dus-eyebrow}
Laboratorijske vežbe\
školska 2026/2027

{.dus-hero-lead}
Regulacija DC/DC pretvarača implementiranih na C-HIL-u: PID regulator napisan u C programskom
jeziku se izvršava na mikrokontroleru i upravlja modelom pretvarača koji se u realnom vremenu
izvršava na HIL simulatoru.

::::{div} dus-hero-actions
:::{button-ref} termin-3
:color: primary
:class: dus-btn dus-btn-primary

Projekat dus_regulator
:::
:::{button-ref} t03/rad-sa-postavkom
:ref-type: doc
:color: secondary
:outline:
:class: dus-btn

Rad sa C-HIL okruženjem
:::
::::

:::{div} dus-hero-figure
```{raw} html
:file: _static/img/odziv.svg
```
:::

::::{grid} 1 2 2 4
:gutter: 3
:class-container: dus-paths

:::{grid-item-card} Pregled
:class-card: dus-path

Šta program radi, od kojih modula se sastoji i šta se u njemu menja.

- {ref}`Projekat dus_regulator <termin-3>`
- [Postavka i podržane verzije](#postavka)
:::

:::{grid-item-card} Uputstva
:class-card: dus-path

Postupci korak po korak, za konkretan zadatak na vežbama.

- {doc}`Rad sa C-HIL okruženjem <t03/rad-sa-postavkom>`
- {ref}`Snimanje odziva <snimanje-odziva>`
- {ref}`Posle greške <posle-greske>`
:::

:::{grid-item-card} Objašnjenja
:class-card: dus-path

Kako program radi i zašto je napravljen baš tako.

- {doc}`Jedan korak upravljanja <t03/korak-upravljanja>`
- {ref}`Otvorena i zatvorena sprega <otvorena-i-zatvorena-sprega>`
- {doc}`Zaštita i redosled rada <t03/zastita>`
:::

:::{grid-item-card} Referenca
:class-card: dus-path

Svaka funkcija, struktura i makro koji se koriste: parametri, povratne vrednosti i pozivi.

- {doc}`Glavni program <t03/referenca/main>`
- {doc}`Regulator <t03/referenca/regulator>`
- {doc}`A/D konverzija <t03/referenca/ad-converter>`
:::
::::

## Postavka

Regulator se izvršava na mikrokontroleru **TMS320F28379D** (ploča LAUNCHXL-F28379D), a objekat
upravljanja, DC/DC pretvarač, se simulira u realnom vremenu na **Typhoon HIL404** uređaju.
Takva postavka se zove *controller-in-the-loop* (C-HIL): regulator je pravi program na pravom
mikrokontroleru, a pretvarač je model koji se ponaša kao pravi uređaj.

```mermaid
flowchart LR
    subgraph PC["Računar"]
        CCS["Code Composer Studio<br/>prevođenje, učitavanje, Expressions"]
        THCC["Typhoon HIL Control Center<br/>model pretvarača, HIL SCADA"]
    end
    subgraph MCU["LAUNCHXL-F28379D"]
        REG["program dus_regulator<br/>A/D, regulator, D/A"]
    end
    subgraph HIL["Typhoon HIL404"]
        PL["model pretvarača<br/>u realnom vremenu"]
    end
    CCS -- USB --> MCU
    THCC -- USB --> HIL
    PL -- "AO1: izlazni napon / 25<br/>AO2: referenca / 25" --> REG
    REG -- "AI3: faktor ispune × 3.3<br/>(PWM + RC filtar)" --> PL
```

### Podržane verzije

| Komponenta | Verzija |
|---|---|
| Mikrokontroler | TMS320F28379D, ploča LAUNCHXL-F28379D |
| HIL simulator | Typhoon HIL404 |
| Typhoon HIL Control Center | 2026.4 |
| Code Composer Studio | 21.0.1 |
| C2000Ware | 26.01.00.00 |
| Prevodilac | TI C2000 25.11.1.LTS |

## Termini

{.dus-timeline}
1. **C-HIL postavka**\
   Instalacija THCC, CCS i C2000Ware. Uputstvo na Canvas-u.
2. **Model pretvarača**\
   Usrednjavanje, linearizacija, funkcija prenosa. Uputstvo na Canvas-u.
3. **PID regulator, implementacija u jeziku C**\
   Uputstvo na Canvas-u i {ref}`projekat dus_regulator <termin-3>`.
4. **Integralni wind-up i zaštita od njega**\
   Uskoro.
5. **Ocenjivanje**\
   Uskoro.

Teorija (modeli pretvarača, projektovanje regulatora, diskretizacija) se nalazi u uputstvima za
termine na [Canvas-u](https://canvas.ftn.uns.ac.rs). Ova dokumentacija opisuje kod.

```{toctree}
:hidden:

Termin 3 <t03/index>
Pojmovi <pojmovi>
```
