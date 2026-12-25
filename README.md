# Gaugeworks

A highly configurable, lightweight speedometer for GTA VI, made for VISE.

![The Gaugeworks speedometer with all 12 RPM line styles](screenshots/rpm-styles.png)

*The pictures on this page are mock-ups made with the mod's own drawing code, not captured in the game.*

## Features

- **Speed** in MPH or KM/H
- **RPM line** with 12 shapes and patterns, moving streaks of light, a drop on gear changes and optional sparks near the redline
- **10 fonts**, set for all text or separately for the speed, unit, RPM and info text
- **Color themes**, or pick your own colors
- **Fuel gauge** as an icon, bar, triangle or dial. Electric cars show their battery
- **Engine and handbrake icons**
- **Street, county or car name** under the line
- **Start-up animation** when the engine starts
- **Moves or hides** when the phone or on-screen messages overlap it
- **Everything is adjustable** in the in-game menu: size, position, spacing, opacity and more

## Settings menu

<img src="screenshots/menu.png" alt="Gaugeworks settings menu" width="420">

## What you need

- GTA VI with VISE installed. Made and tested with VISE 0.9.8 and game version 1.0.2.1.
- On other game versions some parts may not work, such as street names and moving aside for on-screen messages.

## Install

1. Download `Gaugeworks.zip` from the [latest release](https://github.com/nfmous/Gaugeworks/releases/latest) and close the game.
2. Open the folder that contains `vise_core.dll`.
3. Copy the `plugins` and `scripts` folders from the zip into it. If Windows asks, choose to merge the folders.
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

- **Arrow keys**: choose and change
- **Q / E**: switch tabs
- **Del**: put one setting back to its default
- **Esc**: close

With OneBind installed, OneBind's own controller shortcut is used instead.

## Update

Close the game and replace both files with the new ones. Your settings are kept.

## Uninstall

Close the game and delete:

- `plugins\Gaugeworks.asi`
- `plugins\Gaugeworks.ini`
- `scripts\Gaugeworks.luau`
- `scripts\.data\Gaugeworks.json`, if it is there

## If it does not show up

- Check that both files are in the folders shown above.
- Press F6. If the menu opens, make sure Speedometer is on in the General tab.
- If the menu does not open, look for `Gaugeworks` in `vise.log`, next to `vise_core.dll`.

## License

[MIT](LICENSE)
