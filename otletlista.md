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

## 2. Vett adatok alapján készítsünk egy látványos hőmérsékleti és páratartalom grafikont
Adatok egy megadott területen alkotnak egy pont vagy vonal diagrammot, hőmérséklet és pára tartalom adatait felhasználva,
