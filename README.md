# PreAmpCtrl

Firmware řídicí desky audio předzesilovače s mikrokontrolérem STM32F103C8T6. Ovládá reléový
útlumový článek, přepínání tří vstupů, napájení a dálkové ovládání Apple Remote.

Aplikace je v C++20, nastavení pinů a periferií generuje STM32CubeMX a překládá se přes CMake.

> **Stav:** první verze po přepisu z C. Logika je pokrytá testy na PC, na skutečné desce zatím
> ověřená není. Při prvním zapnutí začni s nízkou hlasitostí.

## Ovládání

| Prvek | Funkce |
|---|---|
| Tlačítko napájení, vstup `REMOTE_IN` | zapnutí a vypnutí |
| Enkodér hlasitosti | 31 úrovní po 2 dB; při rychlém otáčení kroky 4 a 8 dB |
| Enkodér vstupů | výběr vstupu; hned se změní LED, vstup se přepne po 1,5 s bez pohybu |

### Apple Remote

Podporované jsou infračervené ovladače: hliníkový A1294 a bílý A1156. Siri Remote podporovaný není.
Ovladač se nepáruje, firmware reaguje na kterýkoli.

| Tlačítko | Funkce |
|---|---|
| + / − | hlasitost, lze podržet |
| vlevo / vpravo | výběr vstupu |
| prostřední, play/pause | mute (LED vstupu bliká) |
| Menu | bez funkce |

Mute zruší také každá změna hlasitosti.

### Další chování

- Zvuk se připojí 1 s po zapnutí, až se ustálí zdroj. Při vypnutí se nejdřív ztlumí, pak se odpojí zdroj.
- `REMOTE_OUT` dá při zapnutí a vypnutí pulz 2 s.
- Aby procesor nerušil zvuk, 0,4 s po poslední události usne (režim STOP, všechny hodiny vypnuté).
  Po změně hlasitosti nebo vstupu usne až po uložení, tedy asi za 3 s. Probudí ho enkodéry,
  tlačítko napájení, `REMOTE_IN` nebo dálkový ovladač. Při mute nespí, protože bliká LED.
- Do posuvného registru relé se posílají data jen při změně, jinak je sběrnice v klidu.
- Hlasitost a vstup se ukládají do EEPROM 3 s po poslední změně a při vypnutí.

## Zapojení

| Signál | Pin | Poznámka |
|---|---|---|
| `PWR_BUTTON` | PB0 | aktivní v nule |
| `REMOTE_IN` | PB9 | aktivní v nule |
| `REMOTE_OUT` | PA8 | aktivní v jedničce |
| `PSU_ON` | PB8 | zapnutí zdroje, aktivní v nule |
| `PWR_LED` | PB1 | |
| `LED_CH1` až `LED_CH4` | PA5, PA4, PA3, PA1 | čtvrtá LED se nepoužívá |
| Enkodér vstupů A, B | PA6, PA7 | TIM3 |
| Enkodér hlasitosti B, A | PB6, PB7 | TIM4 |
| `IR_CONTROL` | PB10 | demodulační IR přijímač 38 kHz, na polaritě výstupu nezáleží |
| Relé `SCL`, `DATA`, `STROBE` | PB3, PB5, PA11 | posuvný registr, SPI1 |
| EEPROM `NSS`, `SCK`, `MISO`, `MOSI` | PB12, PB13, PB14, PB15 | M95M01, SPI2 |
| SWDIO, SWCLK | PA13, PA14 | programování a ladění |

Tlačítka enkodérů (PA2, PB11), UART (PA9, PA10) a ADC (PA0) jsou nastavené, ale firmware je nepoužívá.

### Relé

Do posuvného registru se posílá 16bitové slovo, všechny výstupy jsou aktivní v nule.

| Funkce | Bit pro útlum | Bit pro přemostění |
|---|---|---|
| 2 dB | 12 | 11 |
| 4 dB | 9 | 7 |
| 8 dB | 6 | 5 |
| 16 dB | 4 | 2 |
| 32 dB | 1 | 0 |

Relé útlumu jsou bistabilní a dostávají jen krátký pulz. Relé vstupů 1, 2 a 3 jsou na bitech 3, 10
a 13 a drží se trvale sepnutá.

Aby přepínání nelupalo:

- útlum se vždy nejdřív přidá a teprve potom ubere, takže hlasitost nepřeskočí nahoru,
- pulz dostanou jen relé, která se opravdu mění,
- vstupy se přepínají jen při plném útlumu,
- ztlumení a obnovení zvuku probíhá postupně po jednotlivých relé.

## Překlad a nahrání

Je potřeba [STM32CubeCLT](https://www.st.com/en/development-tools/stm32cubeclt.html) v `PATH`
(obsahuje CMake, Ninja, překladač i programátor).

```bash
cmake --preset Release
cmake --build --preset Release                 # build/Release/PreAmpControler.elf a .hex
cmake --build --preset Release --target flash  # nahrání přes ST-Link
```

Procesor většinu času spí a přes SWD pak neodpovídá, proto se nahrává s připojením pod resetem.
Programátor musí mít zapojený i signál NRST. Bez něj lze nahrávat jen krátce po probuzení.

Pro ladění použij preset `Debug`, ve kterém zůstává ladicí rozhraní aktivní i ve spánku. Při prvním spuštění každého presetu si CMake stáhne knihovny HAL
a CMSIS z GitHubu ST, takže je potřeba internet.

## Testy

Logika v `App/Logic` nezávisí na hardwaru a testuje se na PC. Je potřeba překladač C++ pro PC,
například Visual Studio.

```bash
cmake -S tests -B build/tests
cmake --build build/tests --config Debug
ctest --test-dir build/tests -C Debug --output-on-failure
```

## Změna pinů a periferií v CubeMX

1. Otevři `PreAmpControler.ioc` v STM32CubeMX, uprav nastavení a dej *Generate Code*.
2. Přelož projekt přes CMake jako obvykle.

CubeMX přepisuje jen `Core/`, vlastní kód v `App/` nechává být. V `Core/` piš pouze mezi značky
`USER CODE BEGIN` a `USER CODE END`. *Toolchain / IDE* nech na STM32CubeIDE. Vygenerovaná složka
`Drivers/` a soubory CubeIDE jsou v `.gitignore` a překlad je nepoužívá.

Při změně verze balíčku STM32Cube FW_F1 uprav také verze v `cmake/st-libraries.cmake`.

## Struktura

| Cesta | Obsah |
|---|---|
| `App/Logic` | chování předzesilovače, bez závislosti na HAL |
| `App/Hal` | EEPROM, IR přijímač a uspávání |
| `App/App.cpp` | propojení logiky s hardwarem |
| `Core`, `PreAmpControler.ioc` | kód a nastavení z CubeMX |
| `cmake` | nastavení překladače a stažení knihoven ST |
| `tests` | testy na PC |

## Nastavitelné hodnoty

| Co | Konstanta | Soubor v `App/Logic` |
|---|---|---|
| Rychlost otáčení pro větší kroky | `kFastMs`, `kMediumMs` | `VolumeSteps.hpp` |
| Prodleva přepnutí vstupu | `kInputCommitMs` | `Preamp.hpp` |
| Prodleva zvuku po zapnutí | `kPsuSettleMs` | `Preamp.hpp` |
| Doba do usnutí | `kAwakeMs` | `../App.cpp` |
| Délka pulzu relé | `kPulseMs`, `kFadeStepMs` | `RelaySequencer.hpp` |
