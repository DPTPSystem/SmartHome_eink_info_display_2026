# Ötletek listája

## 1. Fűtés teljesítmény optimalizáció

Optimálizáló, előrejelző előremenő vízhőfok algoritmus, amely 3-6 adatból határozná meg az optimális fűtési teljesítményt, 
amely egyben az előre menő víz hőfoka. 

1. előremenő víz hőfoka
2. visszatérő víz hőfoka
3. padló átlag hőmérésglete
4. ház átlag hőmérséklete
5. külső hőmérségklet
6. esetleg figyelembe lehetne venni a hőcserélő optimális működését is, amely adat a bemeneti és kimeneti hőfok külömbsége

Az adatok számolásához minimum 1 napi adatállomány szükséges, amely minimum 1 órás felbontásban tárolódik. 
Továbbá szükséges lehet 1 heti és 1 havi adattárolás, amely a finomhangolás érdekében elengedhetettlen.
Ha megoldható későbbiekben érdemes lenne 1 fűtési szezont folyamatosan tárolni, 
így a következő szezonnál már az előzőekben elmentett adatok lennének a kiindulú adatok. 

## 2. Vett adatok alapján készítsünk egy látványos hőmérsékleti és páratartalom pont vagy oszlopdiagrammot
7 napos mentett adatok egy megadott területen alkotnak egy pont vagy vonal, oszlopdiagrammot, hőmérséklet és pára tartalom adatait felhasználval.
Az adatokat flash memória utolsó lapjára mentenénk és azt módosítgatnánk úgy, hogy minden megkezdett következő hét sorban felülírná az alőző heti mentett adatot.
Később ezt meg lehetne nagyobb memória területen is csinálni, úgy akkor lehetne 1 hónapot vagy akárt egy teljes évet menteni.
Az adatok, amelyeket gyűjtenénk:

**uint8_t LastWeekData[7][9] = {0};**

0. {27, 8, 5, 62, 56, 23, 21, 56, 53}
1. Dátum, nap (pl.: 1-31)
2. legmagasabb külső napi hőmérséklet
3. legalacsonyabb külső napi hőmérséklet
4. legmagasabb külső napi páratartalom
5. legalacsonyabb külső napi páratartalom
6. legmagasabb belső napi hőmérséklet
7. legalacsonyabb belső napi hőmérséklet
8. legmagasabb belső napi páratartalom
9. legalacsonyabb belső napi páratartalom

Az adatokat már kedvünk szerint lehet majd manipulálni, átlagolni pl.: átlag heti adatok megjelenítése...stb
