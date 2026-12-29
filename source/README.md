# Gaugeworks 1.3.3

A customizable speedometer for GTA VI, made for VISE.

## What you need

- GTA VI with VISE installed. Made and tested with VISE 0.9.8 and game version 1.0.2.1.
- On other game versions some parts may not work, such as street names and moving aside for on-screen messages.

## Install

1. Close the game.
2. Open the folder that contains `vise_core.dll`.
3. Copy the `plugins` and `scripts` folders from this download into it. If Windows asks, choose to merge the folders.
4. Start the game and get in a car.

The files should end up here:

```
(folder with vise_core.dll)
├─ plugins
│  └─ Gaugeworks.asi
└─ scripts
   └─ Gaugeworks.luau
```

Both files are needed. Your settings are saved in `plugins\Gaugeworks.ini`, which the mod makes the first time it runs.

## Settings

Press **F6** in the game to open the menu, or click both sticks on a controller. You can change both shortcuts under General > Keys and controller.

The menu and the speedometer are in English. For Simplified Chinese, French or Spanish, choose it in the last row of the General tab, Language / 语言. 菜单和速度表支持简体中文：在第一个标签页的最后一行 Language / 语言 中选择。 Français : dernière ligne du premier onglet, Language. Español: última fila de la primera pestaña, Language.

- **Arrow keys**: choose and change
- **Q / E**: switch tabs
- **Del**: put one setting back to its default
- **P**: hide or show the speedometer while the menu is open
- **Esc**: close

With OneBind installed, OneBind's own controller shortcut is used instead.

### Aircraft and boats

Boats show knots. Planes and helicopters show altitude instead of the RPM, and an arrow that blinks faster the faster you climb or sink. Sink too fast and it says PULL UP. Climb too fast in a plane and it says STALL. You can change the units in the tab Other.

Both use the same settings as cars. To give them their own, turn on Own settings for aircraft or Own settings for boats in the tab Other. Then choose Cars, Aircraft or Boats at the top of the menu, or keep pressing Q or E past the last tab.

## Update

Close the game and replace both files with the new ones. Your settings are kept.

When the game starts, the mod asks GitHub once whether there is a newer version. If there is, a message at the right of the screen says so for about 10 seconds. Nothing is downloaded or installed by itself. To turn this off, use General > Check for updates in the menu.

## Uninstall

Close the game and delete:

- `plugins\Gaugeworks.asi`
- `plugins\Gaugeworks.ini`
- `scripts\Gaugeworks.luau`
- `scripts\.data\Gaugeworks.json`, if it is there

## If it does not show up

- Check that both files are in the folders shown above.
- Press F6. If the menu opens, make sure Speedometer is on in the General tab.
- If it shows in the menu but goes away when you close it, sit in your car, open the menu and read the small text under LIVE or SAMPLE at the top right. It says why, for example "Was hidden by a pop-up". You can turn that one off under General > Auto-hide > Hide for pop-ups.
- If the menu does not open, look for `Gaugeworks` in `vise.log`, next to `vise_core.dll`.
