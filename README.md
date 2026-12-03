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

# Fejlesztési állapot

*Utolsó frissítés: 2026-12-03 · Fejlesztési ág: `feature/epd-background-images`*

- **Hardver:** STM32F072CBT6, 16 KB SRAM, 128 KB Flash; a linker-script 64 KB-ra korlátozza az alkalmazást.
- **Kijelző:** a UC8179 driver szöveget és 1 bites bitmapet rajzol. A képkocka 100 bájtos sorbufferrel készül, teljes framebuffer nélkül.
- **Háttér és frissítés:** az oldalháttér egyszer töltődik be; a változó mezők fix szélességgel, részleges frissítéssel frissülnek. A polaritást és a részleges frissítést a projektgazda hardveren ellenőrizte.
- **Mért idők:** első indulás kb. **3,93 s**, részleges frissítés kb. **520 ms**. A tesztképernyő 5 másodpercenként változó értékeket mutat.
- **Memória:** egy 800×480-as, tömörítetlen 1 bites háttér 48 KB. A tesztfirmware 27,3 KB; egy háttérrel együtt túllépi a jelenlegi 64 KB-os linkerkeretet. Két háttér a fizikai 128 KB-ból is csak kb. 7,7 KB szabad helyet hagyna.
- **Hátravan:** Flash-ben tárolt háttérbitmap vizuális tesztje, többoldalas felület, érintéskezelés és okosotthon-adatok feldolgozása.

## Fejlesztési napló

A döntések és megvalósítások időrendi kivonata a [Fejlesztési naplóban](./FEJLESZTESI_NAPLO.md) olvasható.

## AI- és emberi közreműködés

Az emberi döntések és hardveres ellenőrzések, valamint az AI-közreműködés arányát a projekt későbbi szakaszában rögzítjük.
