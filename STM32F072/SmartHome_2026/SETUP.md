# STM32 CubeMX Project + VS Code - Rövid Referencia

## 1. Fordítás (STM32CubeIDE-ben)
1. Nyisd meg az STM32CubeIDE-t
2. File → Open Projects from File System
3. Válassz a projekt mappáját
4. Finish
5. Project → Build Project (vagy Ctrl+B)
   → Létrehozza a Debug mappát és PROJECT_NAME.elf fájlt

**KRITIKUS:** Ezt kötelezően az STM32CubeIDE-ben kell fordítani először!

## 2. VS Code Beállítás
Három fájl szükséges (.vscode/ mappában):

### tasks.json
```
{
  "label": "Build",
  "type": "process",
  "command": "C:\\ST\\STM32CubeIDE_2.1.1\\STM32CubeIDE\\plugins\\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.100.202601091506\\tools\\bin\\make.exe",
  "args": ["-C", "Debug", "all"],
  "options": {
    "cwd": "${workspaceFolder}",
    "env": {
      "PATH": "C:\\ST\\STM32CubeIDE_2.1.1\\STM32CubeIDE\\plugins\\com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740\\tools\\bin;C:\\ST\\STM32CubeIDE_2.1.1\\STM32CubeIDE\\plugins\\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.100.202601091506\\tools\\bin;${env:PATH}"
    }
  },
  "group": {"kind": "build", "isDefault": true}
}
```

### launch.json
```
{
  "type": "stlinkgdbtarget",
  "request": "launch",
  "name": "PROJECT: Build + Flash with ST-LINK",
  "cwd": "${workspaceFolder}",
  "preLaunchTask": "Build",
  "runEntry": "main",
  "deviceName": "STM32F072CBT6",
  "deviceCore": "Cortex-M0",
  "imagesAndSymbols": [
    {
      "imageFileName": "${workspaceFolder}\\Debug\\PROJECT_NAME.elf",
      "symbolFileName": "${workspaceFolder}\\Debug\\PROJECT_NAME.elf"
    }
  ]
}
```
*(Módosítsd: PROJECT_NAME és deviceName az adott projekthez)*

### settings.json
```
{
  "stm32cube-ide-clangd.enable": true,
  "stm32cube-ide-clangd.fallbackFlags": [
    "--target=arm-none-eabi",
    "-mcpu=cortex-m0",
    "-mthumb",
    "-mfloat-abi=soft",
    "-std=gnu11",
    "-DDEBUG",
    "-DUSE_HAL_DRIVER",
    "-DSTM32F072xx",
    "-IInc",
    "-IDrivers/CMSIS/Device/ST/STM32F0xx/Include",
    "-IDrivers/CMSIS/Include",
    "-IDrivers/STM32F0xx_HAL_Driver/Inc"
  ]
}
```
*(Módosítsd: -DSTM32F072xx és -I útvonalakat az adott MCU-hoz)*

## 3. Debugolás VS Code-ban
1. STLink adapter csatlakoztatva az USB-hez
2. VS Code nyitva (workspace: projekt mappa)
3. Ctrl+Shift+D (Debug panel)
4. Kiválasztás: "PROJECT: Build + Flash with ST-LINK"
5. F5 (Start Debugging)

Automatikusan:
- Fordít (CubeIDE Make)
- Feltölti az .elf-et
- Debugolást indít

## Gyors Parancsok
- **Ctrl+B** (CubeIDE) = Fordítás
- **Ctrl+Shift+B** (VS Code) = Build task
- **Ctrl+Shift+D** = Debug panel
- **F5** = Start Debugging
- **F10** = Step Over
- **F11** = Step Into

## Hibaelhárítás
- **Build hiba**: Fordítsd újra az STM32CubeIDE-ben
- **Debug nem indul**: ST-LINK csatlakoztatva? Device Manager OK?
- **ELF nem talál**: Győződj meg, hogy Debug/PROJECT_NAME.elf létezik
- **Undefined symbols**: Ellenőrizd include útvonalakat settings.json-ben

## PATH eszközök
- Make: C:\ST\STM32CubeIDE_2.1.1\...\make.exe
- ARM GCC: C:\ST\STM32CubeIDE_2.1.1\...\arm-none-eabi-*
- Ezek már be vannak kódolva tasks.json-be

## Lépések új projekthez
1. CubeMX → Generálj kódot
2. STM32CubeIDE-ben nyisd meg és fordíts (Ctrl+B)
3. Másold be a .vscode/ mappát (vagy módosítsd az alábbit)
4. tasks.json: ellenőrizd a PATH-okat
5. launch.json: módosítsd PROJECT_NAME, deviceName, deviceCore
6. settings.json: módosítsd MCU típust és include útvonalakat
7. VS Code: Ctrl+Shift+D → F5

