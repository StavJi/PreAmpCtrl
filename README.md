# PreAmpCtrl

Firmware řídicí desky audio předzesilovače s mikrokontrolérem STM32F103C8T6. Ovládá reléový
útlumový článek, přepínání tří vstupů, napájení a dálkové ovládání Apple Remote.

Aplikace je v C++20, nastavení pinů a periferií generuje STM32CubeMX a překládá se přes CMake.
Repozitář obsahuje i [návrh desky](#hardware) pro EAGLE.

![Postavený předzesilovač](hardware/img/foto_predzesilovac.jpg)

*Postavený předzesilovač. Vlevo transformátor, vedle něj zdroj [ozreg III](https://github.com/StavJi/PreAmpPSU),
vpravo nahoře přepínač vstupů s útlumem [Input Selector mkV](https://github.com/StavJi/input_selector), pod ním
moduly Actidamp a HYPA 1. Dole u předního panelu je řídicí deska On-Off IV.*

> **Stav:** první verze po přepisu z C. Logika je pokrytá testy na PC. Na skutečné desce jsou vyzkoušené
> ovládání, Apple Remote A1294, ukládání, vstupy a hlasitost, zatím ne `REMOTE_IN` a `REMOTE_OUT`.
> Při prvním zapnutí začni s nízkou hlasitostí.

## Ovládání

| Prvek | Funkce |
|---|---|
| Tlačítko napájení, vstup `REMOTE_IN` | zapnutí a vypnutí |
| Enkodér hlasitosti | 31 úrovní po 2 dB; při rychlém otáčení kroky 4 a 8 dB |
| Enkodér vstupů | výběr vstupu; hned se změní LED, vstup se přepne po 3 s bez pohybu |
| Stisk kteréhokoli enkodéru | mute (LED vstupu bliká), dalším stiskem se zruší |

### Apple Remote

Podporované jsou infračervené ovladače: hliníkový A1294 a bílý A1156. Siri Remote podporovaný není.
Ovladač se nepáruje, firmware reaguje na kterýkoli.

| Tlačítko | Funkce |
|---|---|
| + / − | hlasitost, lze podržet |
| vlevo / vpravo | výběr vstupu |
| prostřední, play/pause | mute (LED vstupu bliká) |
| Menu, podržet 1 s | zapnutí a vypnutí; krátký stisk nedělá nic |

Mute zruší také každá změna hlasitosti. Ve vypnutém stavu reaguje předzesilovač jen na podržené Menu.

### Další chování

- Zvuk se připojí 1 s po zapnutí, až se ustálí zdroj. Při vypnutí se nejdřív ztlumí, pak se odpojí zdroj.
- `REMOTE_OUT` dá při zapnutí a vypnutí pulz 2 s.
- Aby procesor nerušil zvuk, 0,4 s po poslední události usne (režim STOP, všechny hodiny vypnuté).
  Po změně hlasitosti nebo vstupu usne až po uložení, tedy asi za 3 s. Probudí ho enkodéry a jejich tlačítka,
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
| Tlačítka enkodérů vstupů, hlasitosti | PA2, PB11 | aktivní v nule |
| `IR_CONTROL` | PB10 | demodulační IR přijímač 38 kHz, na polaritě výstupu nezáleží |
| Relé `SCL`, `DATA`, `STROBE` | PB3, PB5, PA11 | posuvný registr, SPI1 |
| EEPROM `NSS`, `SCK`, `MISO`, `MOSI` | PB12, PB13, PB14, PB15 | M95M01, SPI2 |
| SWDIO, SWCLK | PA13, PA14 | programování a ladění |

UART (PA9, PA10) a ADC (PA0) jsou nastavené, ale firmware je nepoužívá.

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

Bez překladu lze nahrát hotový soubor [`firmware/PreAmpCtrl_mkV.hex`](firmware/PreAmpCtrl_mkV.hex). Je jen pro
reléovou desku mkV. Stačí k tomu STM32CubeProgrammer:

```bash
STM32_Programmer_CLI -c port=SWD mode=UR freq=480 -w firmware/PreAmpCtrl_mkV.hex -v -rst
```

Pokud kontrola po zápisu hlásí chybu, zkontroluj kabel programátoru a nahraj firmware znovu.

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

## Hardware

Firmware běží na desce **On-Off IV**. Ta je zároveň nosičem ovládacích prvků na předním panelu:
nese dva enkodéry a čtyři LED. K desce s relé (přepínač vstupů a útlumový článek) se připojuje
plochým kabelem přes `CON2`.

> **Před další výrobou si přečti [známé problémy](#známé-problémy).** Na postavené desce jsou obě
> zásadní chyby opravené ručně, v souborech EAGLE ale zůstávají.

### Základní údaje

| Parametr | Hodnota |
|---|---|
| Rozměry | 340 × 25 mm, 4 vrstvy, vnitřní vrstvy jsou zem |
| Napájení | dva samostatné vstupy, `K2` pro logiku a relé, `K5` pro analogovou část |
| Procesor | STM32F103C8T6, 3,3 V |
| Paměť | M95M02 na SPI2, lze osadit i M95M01 |
| Osazení | převážně SMD 0805, konektory ze spodní strany |

### Náhledy

| Schéma | |
|---|---|
| [![Procesor](hardware/img/schema_mcu.png)](hardware/img/schema_mcu.png)<br/>Procesor | [![Vstupy a výstupy](hardware/img/schema_vstupy_vystupy.png)](hardware/img/schema_vstupy_vystupy.png)<br/>Vstupy, výstupy a sběrnice relé |
| [![Napájení](hardware/img/schema_napajeni.png)](hardware/img/schema_napajeni.png)<br/>Napájení | [![Enkodéry](hardware/img/schema_enkodery.png)](hardware/img/schema_enkodery.png)<br/>Enkodéry |
| [![Tlačítka a IR](hardware/img/schema_tlacitka_ir.png)](hardware/img/schema_tlacitka_ir.png)<br/>LED, tlačítko a IR přijímač | [![EEPROM a analog](hardware/img/schema_eeprom_analog.png)](hardware/img/schema_eeprom_analog.png)<br/>EEPROM a analogový vstup |
| [![UART](hardware/img/schema_uart.png)](hardware/img/schema_uart.png)<br/>UART | |

Horní strana celé desky:

![Řídicí deska On-Off IV](hardware/img/deska_horni.png)

Horní strana po třetinách, zleva doprava:

![Horní strana, detail](hardware/img/deska_horni_detail.png)

Spodní strana při pohledu zespodu, po třetinách:

![Spodní strana, detail](hardware/img/deska_spodni_detail.png)

Náhledy jsou vykreslené ze souborů EAGLE a slouží jen pro orientaci.

### Konektory

| Konektor | Účel | Zapojení |
|---|---|---|
| `K2` | napájení 5 V pro logiku a relé | 1 = −, 2 = + |
| `K5` | napájení analogové části, vstup stabilizátoru 5 V | 1 = −, 2 = + |
| `CON2` | deska s relé | viz níže |
| `CON1` | spínání zdroje | 1, 2 = GND, 3 = `PSU_ON`, 4 až 6 jen propojené mezi sebou |
| `K1` | `REMOTE_IN`, spouštěcí napětí, na polaritě nezáleží | 1, 2 |
| `K3` | `REMOTE_OUT`, výstup 5 V přes 100 Ω | 1 = výstup, 2 = GND |
| `K9` | adresovatelný RGB pásek, firmware ho nepoužívá | 1 = +5 V, 2 = GND, 3 = data |
| `JP2` | tlačítko napájení s LED a IR přijímač | 1 = +3,3 V, 2 = GND, 3 = LED (−), 4 = tlačítko, 5 = IR |
| `JP3` | UART 3,3 V | 1, 5 = GND, 2, 6 = +3,3 V, 3 = vstup procesoru (PA10), 4 = výstup procesoru (PA9) |
| `JP4` | programování SWD | 1 = NRST, 2 = SWDIO, 3 = SWCLK, 4 = +3,3 V, 5 = GND |

- LED tlačítka patří mezi piny 1 a 3 na `JP2`, v sérii s ní je 100 Ω. Tlačítko spíná pin 4 na GND.
- `REMOTE_IN` je galvanicky oddělený optočlenem. Vstup má zdroj proudu asi 10 mA.
- Přepínač `SW6` volí `BOOT0`. Pro běžný provoz musí být připojený na GND.
- Sítě `RX` a `TX` ve schématu jsou pojmenované z pohledu protistrany.

#### CON2: deska s relé

Deska [Input Selector](https://github.com/StavJi/input_selector) (mkV i mkVII) má na svém `CON1`
stejné pořadí vývodů, kabel je tedy 1:1. Firmware je pro mkV, pro mkVII je nutné ho upravit. Názvy zemí jsou
ale na obou deskách prohozené.

| Pin | Signál | Název země na přepínači |
|---|---|---|
| 1, 3 | `AGND`, analogová zem | `GND` |
| 2 | `+5V/1`, analogové napájení | |
| 4 | `DATA` | |
| 5 | `STROBE` | |
| 6 | `ANALOG_IN` | |
| 7, 9 | `GND`, digitální zem | `AGND` |
| 8 | `SCL` | |
| 10 | `+5V`, napájení relé | |

Signály `DATA`, `SCL` a `STROBE` procházejí jedním invertorem (IC14), proto jsou ve firmwaru
všechny bity relé aktivní v nule.

### Vazba na firmware

| Signál ve firmwaru | Na desce | Poznámka |
|---|---|---|
| `LED_CH1` až `LED_CH4` | LED8, LED7, LED6, LED3 | pořadí na panelu zleva doprava |
| Enkodér vstupů | `ENC1`, levý | v návrhu prohozené vývody, viz známé problémy |
| Enkodér hlasitosti | `ENC2`, pravý | |
| `PSU_ON`, PB8 | `CON1` pin 3 | nula na procesoru = 5 V na konektoru |
| `REMOTE_OUT`, PA8 | `K3` pin 1 | jednička na procesoru = 5 V na konektoru |
| `REMOTE_IN`, PB9 | `K1` | napětí na vstupu = nula na procesoru |

Ve schématu mají sítě LED jiná čísla než ve firmwaru: `AUDIO_CH1_LED` je PA4, `AUDIO_CH2_LED` PA5,
`AUDIO_CH3_LED` PA1 a `AUDIO_CH4_LED` PA3.

Krystal 16 MHz je na desce osazený, firmware ale běží z vnitřního oscilátoru.

### Napájení a země

- `K2` → ochrana TVS → filtr → dioda D18 → +5 V → stabilizátor IC1 → +3,3 V.
- `K5` → ochrana TVS → filtr → dioda D3 → stabilizátor IC4 → +5V/1.
- `AGND` a `GND` spojuje jen odpor R39 (0 Ω) u procesoru. Jinde už je nespojuj, vznikla by zemní smyčka.

#### Analogový vstup

`ANALOG_IN` jde přes dělič 8k2 / 8k2 a diodový omezovač na PA0. Kondenzátor C4 (10 nF) omezuje
pásmo. S přepínačem, který má na výstupu sériový odpor 10 kΩ, vychází přenos asi 0,31 a mezní
kmitočet asi 2,8 kHz. Klidových 1,6 V tedy dá na převodníku asi 0,5 V. Firmware převodník zatím
nepoužívá.

### Známé problémy

Zjištěno kontrolou schématu, desky a katalogových listů, ne měřením.

**Opravené na postavené desce, v souborech EAGLE zůstávají**

1. **IC1, zkrat +3,3 V na zem.** Chladicí ploška pouzdra SOT-223 je u NCP1117 vnitřně spojená
   s výstupem (pin 2), na desce ale vede na GND. Po zapájení plošky je výstup stabilizátoru zkratovaný.
   Na postavené desce je měď kolem plošky proškrábnutá, ploška je tak od země oddělená.
   V návrhu je potřeba připojit plošku 4 na +3,3 V.
2. **ENC1, prohozená fáze A s tlačítkem.** Fáze A vede na PA2 (`ENC1_BTN`) a tlačítko na PA6
   (`ENC1_A`). Časovač TIM3 tak dostává jen fázi B a otáčení enkodéru vstupů nerozpozná. ENC2 má
   tlačítko zapojené správně. Na postavené desce je to vyřešené. V návrhu je potřeba prohodit signály
   za odpory R13 a R18.

**Je dobré ověřit**

3. **Úrovně 3,3 V na IC14.** 40106 napájený 5 V může podle výrobce potřebovat pro jedničku až
   3,6 až 4,3 V. Týká se sběrnice relé, `PSU_ON` a `REMOTE_OUT`. Řešením je 74HCT14, má stejné vývody.
4. **Úrovně 3,3 V na IC2.** Totéž u 74AHC1G125, který řídí RGB pásek. Vhodný je typ 74AHCT1G125.
5. **Vstupy IC14 bez klidových odporů.** Než firmware nastaví piny, nejsou `PSU_ON`, `REMOTE_OUT`
   ani sběrnice relé v definovaném stavu.
6. **Ochrana TVS2 na `K5`.** Aby IC4 dal 5 V, potřebuje na `K5` zhruba 6 V. Typ SMCJ5CA je ale určený
   pro 5 V a otevírá se od 6,4 V. V atributech součástky je uvedený SMCJ12CA. IC4 snese nejvýš 13,5 V.
7. **Objednací čísla v atributech nesedí s hodnotami.** R39 má být 0 Ω, ale uvedený WCR1206-9K1FI
   je 9,1 kΩ. Kondenzátory C26, C27, C29, C40, C58, C61, C63 a C67 mají čísla pro 1206, na desce je 0805.
   TVS1 a TVS2 mají uvedený SMCJ12CA místo SMCJ5CA. Objednávej podle tabulky níže.
8. **Firmware je pro reléovou desku mkV, ne mkVII.** Postavená deska je Input Selector mkV. Novější mkVII
   má vstup 1 na bitu 6, 8 dB na bitech 5 a 4 a 16 dB na bitech 3 a 2, firmware by se pro ni musel
   [upravit](https://github.com/StavJi/input_selector#související-desky),
   viz [Relé](#relé). Ostatní bity souhlasí. Návrh mkV má navíc obráceně zapojené cívky relé vstupů,
   na postavené desce je to opravené drátky.

### Seznam součástek

<details>
<summary>Zobrazit seznam</summary>

| Ks | Hodnota | Pouzdro | Označení |
|---|---|---|---|
| 1 | STM32F103C8T6 | LQFP-48 | IC12 |
| 1 | M95M02 (nebo M95M01) | SO-8 | IC3 |
| 3 | 40106D | SO14 | IC5, IC13, IC14 |
| 1 | 74AHC1G125DBV | SOT23-5 | IC2 |
| 1 | USBLC6-4SC6 | SOT-23-6L | IC16 |
| 1 | NCP1117, verze 3,3 V | SOT-223 | IC1 |
| 1 | NCP59151DS50 | D2PAK-5 | IC4 |
| 1 | chladič FK244-D2-PAK | – | H1, volitelný |
| 1 | PC357NTJ000F | Mini-Flat-4 | OK5 |
| 5 | BCR108 | SOT-23 | T1, T2, T3, T4, T9 |
| 1 | BCX53-16 | SOT-89 | T5 |
| 1 | BCX55-16 | vlastní footprint SOT-223 | Q1 |
| 1 | B40S | B40S | B1 |
| 2 | 1N4148 | SOD-80 | D2, D7 |
| 2 | LL4148 | SOD-80 | D4, D19 |
| 2 | PMEG3050EP | SOD128 | D3, D18 |
| 3 | SMLVT3V3 | SMB | D5, D6, D8 |
| 1 | BAV199 | SOT-23 | D48 |
| 2 | SMCJ5CA | SMC | TVS1, TVS2 |
| 6 | SM4T6V7AY | SMA | TVS3–TVS7, TVS25 |
| 4 | LED červená | 3 mm | LED3, LED6, LED7, LED8 |
| 1 | krystal 16 MHz, TXC 7M | 4 vývody | XTAL1 |
| 1 | BLM21PG121SN1D | 0805 | L2 |
| 2 | ACP3225-102 | ACP3225 | CMC1, CMC3 |
| 15 | 10k | 0805 | R1, R9, R13, R15–R18, R27, R31–R36, R50 |
| 8 | 100R | 0805 | R5, R7, R8, R10, R23, R24, R26, R28 |
| 4 | 4k7 | 0805 | R6, R19, R25, R30 |
| 4 | 470R | 0805 | R29, R45, R46, R47 |
| 2 | 1k5 | 0805 | R11, R12 |
| 2 | 8k2 1 % | 0805 | R181, R182 |
| 2 | 33R | 0805 | R3, R4 |
| 1 | 2k | 0805 | R20 |
| 1 | 47R | 0805 | R14 |
| 1 | 0R | 1206 | R39 |
| 19 | 100n | 0805 | C1, C2, C3, C7, C8, C11, C12, C18, C19, C26, C29, C30, C32, C40, C53, C58, C61, C63, C73 |
| 6 | 22n | 0805 | C25, C33, C35, C37, C38, C39 |
| 1 | 10n | 0805 | C4 |
| 2 | 10p | 0805 | C22, C23 |
| 2 | 10u/16V | 0805 | C27, C67 |
| 2 | 22u/10V | 1210 | C28, C41 |
| 2 | 10u/16V tantal | B | C9, C21 |
| 1 | 1u/16V tantal | A | C17 |
| 2 | 100u/16V elektrolyt | SMD D | C5, C6 |
| 2 | enkodér s tlačítkem EC12E2424407 | Alps EC12E | ENC1, ENC2 |
| 1 | přepínač TDD01H0SB1R | SMD | SW6 |
| 2 | svorkovnice ARK500/2 | RM5 | K2, K5 |
| 1 | svorkovnice ARK500/3 | RM5 | K9 |
| 2 | PSH02-02P | RM2,54 | K1, K3 |
| 1 | MLW10 | RM2,54 | CON2 |
| 1 | MLW06 | RM2,54 | CON1 |
| 1 | kolíková lišta 1×5 | RM2,54 | JP2 |
| 1 | kolíková lišta 1×6 | RM2,54 | JP3 |
| 1 | kolíková lišta 1×5 | RM2,54 | JP4 |

</details>

## Struktura

| Cesta | Obsah |
|---|---|
| `App/Logic` | chování předzesilovače, bez závislosti na HAL |
| `App/Hal` | EEPROM, IR přijímač a uspávání |
| `App/App.cpp` | propojení logiky s hardwarem |
| `Core`, `PreAmpControler.ioc` | kód a nastavení z CubeMX |
| `firmware` | přeložený firmware k nahrání |
| `hardware` | schéma `.sch`, deska `.brd` (EAGLE 7.6) a náhledy |
| `cmake` | nastavení překladače a stažení knihoven ST |
| `tests` | testy na PC |

## Nastavitelné hodnoty

| Co | Konstanta | Soubor v `App/Logic` |
|---|---|---|
| Rychlost otáčení pro větší kroky | `kFastMs`, `kMediumMs` | `VolumeSteps.hpp` |
| Prodleva přepnutí vstupu | `kInputCommitMs` | `Preamp.hpp` |
| Podržení Menu pro zapnutí a vypnutí | `kPowerHoldMs` | `Preamp.hpp` |
| Prodleva zvuku po zapnutí | `kPsuSettleMs` | `Preamp.hpp` |
| Doba do usnutí | `kAwakeMs` | `../App.cpp` |
| Délka pulzu relé | `kPulseMs`, `kFadeStepMs` | `RelaySequencer.hpp` |
