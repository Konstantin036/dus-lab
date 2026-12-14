# Termin 3: regulator u C programskom jeziku

Uputstvo za termin je objavljeno u PDF formatu na Canvas-u predmeta. U ovom folderu se nalaze
projekat za Code Composer Studio, `dus_regulator`, koji se koristi za sve pretvarače, i modeli
pretvarača za Typhoon HIL Control Center.

Ovaj fajl opisuje preuzimanje i otvaranje projekta. Redosled rada na vežbi je opisan na stranici
[Termin 3: projekat `dus_regulator`](https://konstantin036.github.io/dus-lab/t03/).

## Preuzimanje i otvaranje

1. Proveriti da li je Git instaliran (u PowerShell-u ili Command Prompt-u):

   ```
   git --version
   ```

   Ako komanda nije prepoznata, instalirati Git, pa zatvoriti i ponovo otvoriti prozor:

   ```
   winget install --id Git.Git -e --source winget
   ```

   Instalacija je dostupna i na [git-scm.com/install/windows](https://git-scm.com/install/windows).
2. Klonirati repozitorijum u folder čija putanja nema razmake ni slova č, ć, š, ž, đ:

   ```
   git clone https://github.com/Konstantin036/dus-lab.git C:\dus\dus-lab
   ```

   Bez Git-a: na stranici repozitorijuma **Code → Download ZIP**, pa raspakovati arhivu. Arhiva
   može da sadrži još jedan folder, pa je posle raspakivanja potrebno proveriti da je putanja do
   projekta `C:\dus\dus-lab\T03_regulator\dus_regulator`.
3. Otvoriti projekat i model zadatog pretvarača:

   | Program | Postupak | Putanja u `C:\dus\dus-lab` |
   |---|---|---|
   | CCS | **File → Import Projects...**, izabrati folder projekta, zatim **Project → Build Project** | `T03_regulator\dus_regulator` |
   | THCC Schematic Editor | otvoriti model (`.tse`) i prevesti ga (**Compile**) | `T03_regulator\hil_models\<pretvarač>\<pretvarač>.tse` |
   | HIL SCADA | otvoriti panel (`.cus`) i učitati prevedeni model | `T03_regulator\hil_models\<pretvarač>\<pretvarač>.cus` |

   Imena foldera pretvarača su u tabeli [HIL modeli](#hil-modeli).

Projekat se prevodi bez grešaka i pre nego što se regulator napiše: tada pretvarač radi u
otvorenoj sprezi sa `d = d0`. Projekat očekuje C2000Ware 26.01 u
`C:\ti\c2000\C2000Ware_26_01_00_00`. Za drugu verziju putanje se menjaju u
**Project → Properties → Build → C2000 Compiler → Include Options** i
**C2000 Linker → File Search Path**.

## HIL modeli

Folder `hil_models` sadrži modele pretvarača za THCC. Svaki model ima šemu (`.tse`) i SCADA
panel (`.cus`), sa istim signalima i skaliranjem, pa se program ne menja kada se promeni
pretvarač.

| Folder | Pretvarač | Radna tačka |
|---|---|---:|
| `buck_converter` | spuštač | 24 V |
| `boost_converter` | podizač | 50 V |
| `inverting_buck_boost_converter` | invertujući spuštač-podizač | 36 V |
| `flyback_converter` | flyback | 24 V |
| `four_switch_buck_boost_converter` | spuštač-podizač sa četiri prekidača | 24 V |

## Promena regulatora

Postupak je opisan na stranici
[Jedan korak upravljanja](https://konstantin036.github.io/dus-lab/t03/korak-upravljanja.html#promena-regulatora).
