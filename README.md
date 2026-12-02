# 7.5" Touch, E-ink smart display
* DPTP System - 7.5" Touch, E-ink smart display
* title:		main program, Smart display
* autor:		DPTP System - Tóth Péter
* project:		STM32F + 7.5" E-Paper (GDEY075T7‑T01, UC8179) + GT911 touch
* pcb created:	...
* date:			2026-03-29.
* email:		don_peter[kukac]freemail[pont]hu
* device:		Special adapter and develop device
* platform:		STM32CubeMX 6.4, STM32CubeIDE 1.14.1, C Code
* mcu:		STM32F072CBT6, ARM Cortex-M0, 48 MHz, 16 KB SRAM, 128 KB Flash (a linker-script jelenleg 64 KB-ra korlátoz)
* AI-assisted development: GitHub Copilot (Copilot SDK in VS Code)
* AI model:		GPT-6 Luna via Copilot Fusion (may vary by session; SDK release version not exposed)

# Figyelmeztetés
Az itt közölt adatok, kódok és fejlesztési utmutatók csak tájékoztató jellegűek, főként saját magamnak
szántam, felelősséget és garanciát értük nem vállalok.

# Előzmények
Korábban egy gázkazános rendszerhez készítettem egy E-Paper-es kijelzéssel megoldott információs kijelzést, amelyet itt, ezen a szálon tudtok 
visszanézni: https://github.com/DPTPSystem/Q3RF_SignalMonitoring
Pár képet azért itt is megosztok az előzményről, melyet végül egyébb okok miatt nem üzemeltem be, bár elkészült 99%-ban.

![CC1101](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/p2.jpg "Padlófátés és hőfok/páratartalom figyelő")

És a kész projekt kijelzése:

![DPTP System](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/dptpsystem_epaper_0.jpg "DPTP System")

![DPTP System](https://github.com/DPTPSystem/Q3RF_SignalMonitoring/blob/master/images/dptpsystem_epaper_1.jpg "DPTP System")

# Az eszköz működése
Működése egyszerű lesz, külső és belső szenzorokból beérkező jeleket feldolgozza és azt számunkra is érthető módon közli velünk. Mivel érintő képernyőnk lesz, 
így könnyedén a képernyőt adott területen megéríntve egyes információkat, adatokat részleteiben is megjeleníthet. Főbb infórmációk, amelyeket látni szeretnénk
valós időben:
1. Külső hőmérséklet és páratartalom
2. Belső, akár helyiségenkénti hőmérséklet és napali páratartalom
3. Padlófűtés köreinek folyamatos hőmérséklet figyelése
4. Pontos dátum és idő kijlezése
5. Adatok elemzése és grafikus megjelenítése (7 napos külömbségek, de napi külömbségek grafikus megjelenítése is)
6. ...stb

# Célkitűzés
Fűtés és egyébb szenzorok adatainak megfigyelése és jel-feldolgozása, majd egy külön kijelzőn jelezni, hogy a fűtés rendszer aktív avagy sem.
További célkitúzés lehet, egy optimálisabb vezérlés kialakítása, amely a lakás több helyiségének átlaghömérsékletének alapján 
vezérlné a fűtésrendszert, figyelembe véve a külső hőmérsékleteket és a helyiségekben mért páratartalmat.

# Tanulás
Nem titkolt célom a saját szorakoztatásom mellett a megváltozott világ (2026.12.02) AI technológiák egyre erősebb előre törésével való versenyben maradás és tanulás, hogy ember és AI közössen hogy egészítheti ki egymást anélkül, hogy egyiket vagy másikat ellehetetlenítse. Fontos a tanulás a fejlődés nem csak az AI kapcsolatában, de számunkra is, hogy versenyképesek és napi aktualitásban is segíthessük a következő generációt a megfelelő és gyors fejlődésben. Ezen projekt aktív AI közreműködéssel készül.

# Fejlesztési állapot és verziókövetés

## Aktuális állapot
- Utolsó frissítés: 2026-12-02
- Fázis: UC8179 szöveg- és 1 bites bitmap-megjelenítési prototípus; a bitmap API fordítási ellenőrzése sikeres, hardveres vizuális ellenőrzése még nem történt meg.
- A projekt STM32CubeMX/STM32CubeIDE metaadatokat, STM32F0 HAL- és CMSIS-forrásokat tartalmaz.
- MCU: STM32F072CBT6, ARM Cortex-M0 maggal, 48 MHz rendszeróra-jellel, 16 KB SRAM-mal és 128 KB Flash-sel; a projekt linker-scriptje jelenleg csak 64 KB Flash használatát engedi.
- A firmware inicializálja a HAL-t, az órajelet, a GPIO-t és az SPI1-et; a UC8179-re soronként küldi a képadatokat, 100 bájtos sorbufferrel.
- A `BeginFrame` elindít egy képkockát, a rajzolóhívások a képernyő frissítése nélkül sorba állítják az elemeket, a `Refresh` pedig egyszer küldi ki a kész képet. Legfeljebb 16 szövegelem (elemenként 63 UTF-8 bájt) és 16 bitmap sorolható be.
- A `DrawText` API nyomtatható ASCII és magyar ékezetes karaktereket kezel, 8/16/24/32/48/64 pixeles cellaméretekkel; a pozíció a szöveg cellájának bal felső sarka, a szín fekete vagy fehér.
- A `DrawUInt32`, `DrawInt32`, `DrawFloat` és `DrawDouble` függvények változókból formáznak szöveget. A lebegőpontos függvények 0–6 tizedesjegyet és kerekítést támogatnak, ponttal mint tizedeselválasztóval.
- A `NUMERIC_FIT` méret a 0–9, `:`, `-`, `.` karaktereket engedi, legfeljebb 10 karakterrel. 13×-os 5×7 betűmérettel a `2026-12-02` 780 pixeles szélességen elfér; a cellamagasság 104 px.
- A képkocka 100 bájtos sorbufferrel, teljes képkocka-SRAM foglalása nélkül áll össze; a háttérszín külön megadható a `BeginFrame` hívásakor.
- A `DrawBitmap` top-to-bottom, soronként csomagolt, MSB-first 1 bites képet fogad (`1` = fekete, `0` = fehér), és a szövegek alá rajzolja; képkockánként külön háttérbitmap választható. Az adatnak a `Refresh` sikeres visszatéréséig érvényesnek kell maradnia.
- Tervezett lapkezelés: lap inicializálásakor a háttérkép egyszer kerül a kijelzőre; utána a változó mezők csak a saját pozíciójukon íródnak felül, és részleges frissítéssel jelennek meg. Másik lapra váltáskor az új lap háttérképe teljes frissítéssel töltődik be.
- A jelenlegi prototípus ezt még nem valósítja meg: minden `Refresh` teljes régi és új képkockát küld, majd teljes kijelzőfrissítést indít. A `DrawBitmap` sorba állítása képkockánként történik. A lap inicializálásakor egyszeri háttérbetöltéshez és a változó mezők részleges frissítéséhez vezérlőablak-kezelés és részleges frissítési API szükséges.
- A 800×480-as, tömörítetlen 1 bites bitmap 48 000 bájt. A jelenlegi, bitmap API-t tartalmazó firmware 22 296 bájt flash-t használ: egy teljes háttérkép a mostani 64 KB-os linkerkeretbe nem fér bele, két kép a 128 KB-os fizikai Flash-ben a programmal együtt 118 296 bájt lenne, így csak 12 776 bájt maradna. A fejlesztés további memóriaigénye miatt tömörítést, kevesebb háttérképet, illetve nagyobb Flash-memóriájú MCU-t is mérlegelni kell.
- A tesztelt perifériabeállítások: SPI1 3 MHz, `EinkBUSY` PB1 bemenet belső felhúzással; ebben az átszervezési lépésben nem történt új CubeMX-módosítás.
- A HAL-független UC8179-mag a `Drivers/BSP/EPD/UC8179`, az STM32F0 platformadapter a `Drivers/BSP/EPD/Platform/STM32F0` mappában van.
- A képkocka 100 bájtos sorbufferrel készül, így nem igényel 48 KB-os SRAM-képkockát.
- A 2026-12-02-i többmezős és numerikus API utáni STM32CubeIDE Debug build sikeres: 21 884 B text, 20 B data és 2 844 B BSS.
- A teljes többoldalas UI, a részleges frissítés, a GT911 érintéskezelés és az okosotthon-adatok feldolgozása még nincs implementálva.

## Változásnapló

A jelentősebb fejlesztési lépések után új sort adunk hozzá a dátummal, a commit címével vagy a módosítás állapotával, valamint az aktuális állapot rövid összefoglalójával.

| Dátum | Commit / állapot | Összefoglaló |
|---|---|---|
| 2026-12-02 | Initial state | Az STM32F072 projekt és a kapcsolódó forrásfájlok verziókövetésbe vétele. Alap HAL-, órajel-, GPIO- és SPI1-inicializálás; a fő ciklus LED-et kapcsolgat. |
| 2026-12-02 | Helyi, még nem commitolt módosítás | AI-modell feltüntetése, MCU-adatok pontosítása és a firmware-állapot frissítése; a `HAL_Delay(200)` beállítását a projekt gazdája végezte. |
| 2026-12-02 | Debug fordítás ellenőrizve | Az STM32CubeIDE headless Debug build sikeres; az ELF elkészült. A generált Debug/Release kimenetek Gitből kizárva. |
| 2026-12-02 | Firmware feltöltve és visszaellenőrizve | STM32CubeProgrammerrel, ST-Link SWD-n keresztül sikeresen felprogramozva, ellenőrizve, majd szoftveresen resetelve; debug munkamenet nem indult. |
| 2026-12-02 | UC8179 Hello World prototípus | HAL-tól független vezérlőréteg, BUSY bemenet és RAM-kímélő teljes képernyős minta elkészült; a build sikeres (linker RWX LOAD segment figyelmeztetéssel), az új firmware még nincs a hardverre feltöltve. |
| 2026-12-02 | UC8179 driver szétválasztása és próbafeltöltés | A hordozható mag és az STM32F0 adapter külön `Drivers/BSP/EPD` mappába került. Az átszervezés utáni build sikeres (9 880 B text, 20 B data, 1 692 B BSS); a firmware ST-Linkkel felkerült, visszaellenőrzése és resetje sikeres. A projektgazda visszajelzése szerint a panelen megjelenik a „HELLO WORLD”. |
| 2026-12-02 | Szövegrajzolás és polaritásjavítás | Elkészült az ASCII- és magyar ékezetes 5×7 font, a hat normál méret és a dátum/idő kijelzésére méretezett numerikus változat. Az invertált képpolaritás javítva; a projektgazda fehér hátterű, fekete „HELLO WORLD” megjelenést igazolt. |
| 2026-12-02 | Képkocka-összeállítás és numerikus értékek | A rajzolás és `Refresh` szétválasztva; egy képkockában több feliratozott mező és `uint32_t`, `int32_t`, `float`, `double` érték sorba állítható. A soronkénti renderelés továbbra sem igényel 48 KB-os framebuffer-t; a projektgazda a teljes tesztképet és a számértékeket helyesnek igazolta. |
| 2026-12-02 | Háttérbitmap API (`feature/epd-background-images`) | Beágyazható, soronként renderelt, 1 bites bitmap sorba állítható a szövegek alá; egyes képkockák külön háttérképet kaphatnak. STM32 fordítási ellenőrzés sikeres; bitmap asset és hardveres megjelenítés még nincs ellenőrizve. |
| 2026-12-02 | Flash-memóriakorlát felmérése | A tömörítetlen, teljes képernyős háttérkép és a firmware miatt a rendelkezésre álló Flash szűkös; tömörítés, kevesebb kép vagy nagyobb memóriájú MCU vizsgálata szükséges. |
| 2026-12-02 | Lap-háttér és részleges frissítés követelménye | A háttér teljes betöltése lapváltáskor, a változó mezők pozíció szerinti felülírása és részleges frissítése a cél; a jelenlegi driver még minden alkalommal teljes frissítést végez. |

## AI- és emberi közreműködés

Az AI-közreműködést és az emberi hozzájárulást feladatonként, becslésként vezetjük. A százalékok a tervezés, implementálás, dokumentálás és ellenőrzés összesített arányát jelölik, nem a forrássorok számát. Az arányok összege 100%.

- Emberi közreműködés: később meghatározandó.
- AI-közreműködés: később meghatározandó.

### Kizárólag AI által végzett feladatok

| Dátum | Feladat | Megjegyzés |
|---|---|---|
| - | Jelenleg nincs külön rögzített feladat. | A feladatokat később, a tényleges közreműködés alapján soroljuk be. |
