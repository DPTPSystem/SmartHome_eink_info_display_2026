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
* mcu:			STM32F072C8Tx, ARM Cortex-M0, 48 MHz, 16 KB SRAM, 64 KB Flash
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
- Fázis: induló STM32 firmware-projekt
- A projekt STM32CubeMX/STM32CubeIDE metaadatokat, STM32F0 HAL- és CMSIS-forrásokat tartalmaz.
- MCU: STM32F072C8Tx, ARM Cortex-M0 maggal, 48 MHz rendszeróra-jellel, 16 KB SRAM-mal és 64 KB Flash memóriával.
- A firmware inicializálja a HAL-t, az órajelet, a GPIO-t és az SPI1-et; a fő ciklus a LED-et kapcsolgatja, majd 500 ms késleltetést tart.
- A kijelző, az érintővezérlő és az okosotthon-adatok feldolgozása még nincs implementálva.

## Változásnapló

A jelentősebb fejlesztési lépések után új sort adunk hozzá a dátummal, a commit címével vagy a módosítás állapotával, valamint az aktuális állapot rövid összefoglalójával.

| Dátum | Commit / állapot | Összefoglaló |
|---|---|---|
| 2026-12-02 | Initial state | Az STM32F072 projekt és a kapcsolódó forrásfájlok verziókövetésbe vétele. Alap HAL-, órajel-, GPIO- és SPI1-inicializálás; a fő ciklus LED-et kapcsolgat. |
| 2026-12-02 | Helyi, még nem commitolt módosítás | AI-modell feltüntetése, MCU-adatok pontosítása és a firmware-állapot frissítése; a `HAL_Delay(500)` bekapcsolását a projekt gazdája végezte. |

## AI- és emberi közreműködés

Az AI-közreműködést és az emberi hozzájárulást feladatonként, becslésként vezetjük. A százalékok a tervezés, implementálás, dokumentálás és ellenőrzés összesített arányát jelölik, nem a forrássorok számát. Az arányok összege 100%.

- Emberi közreműködés: később meghatározandó.
- AI-közreműködés: később meghatározandó.

### Kizárólag AI által végzett feladatok

| Dátum | Feladat | Megjegyzés |
|---|---|---|
| - | Jelenleg nincs külön rögzített feladat. | A feladatokat később, a tényleges közreműködés alapján soroljuk be. |
