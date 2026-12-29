# Gaugeworks

**Limitless speedometers for GTA VI. One mod.**

Gaugeworks doesn't hand you a list of speedometers to pick from. It hands you the workshop. Build something clean and factory, loud and neon, or something nobody has ever seen on a dashboard, live in the game.

![Feel every rev: an RPM bar that moves with your engine](screenshots/1-drive.png)

![Engine off? It knows: two dashes, an empty bar and no RPM until you start up](screenshots/2-engine-off.png)

![Land, sea and air: gears in a car, knots on a boat, altitude, a climb arrow and PULL UP in the air](screenshots/land-sea-air.png)

*This picture is a mock-up made with the mod's own drawing code.*

![Nine animated effects: Neon, Liquid, Rainbow road, Equalizer, Aurora, Inferno, Police lights, Lightning and Nitro](screenshots/effects.png)

*This picture is a mock-up made with the mod's own drawing code.*

![Readable in any light: the speedometer on bright scenes without and with the soft shadow](screenshots/background.png)

*This picture is a mock-up made with the mod's own drawing code.*

![Reshape everything: hundreds of settings, right in the game](screenshots/3-menu.png)

New in 1.3.3: a fix for the background preview. New in 1.3.2: French and Spanish (français, español). New in 1.3.1: Simplified Chinese (简体中文), and the [source code](source). New in 1.3: a gear number and H-pattern, knots on boats, and altitude, a climb arrow, PULL UP and STALL in the air. See the [changelog](CHANGELOG.md).

## Limitless by design

**10 fonts. 12 RPM bars. 9 animated effects. 4 indicators. 236 settings.**

Mix the fonts, bars, color themes and fuel gauges and you already have **2,880,000 different looks**, before you touch a single slider or pick a color of your own. After that, there's no counting them.

### The bars are math, not pictures

You can recolor a picture or stretch it, and that's where it ends.

No RPM bar in Gaugeworks is a picture. Every one is a living curve, calculated from formulas while you drive, using your settings and your car's speed and revs. So you don't just pick a bar, you **reshape** it:

- Make a pattern longer, taller, sharper or lopsided
- Blend a second wave into it
- Stretch the bar, thicken it, or bend its end toward the sky
- Run streaks of light through it, driven by speed, revs or how hard you accelerate
- Set it on fire, flood it, or have lightning jump out of it
- Have it slam down on every gear change and climb back

Move a slider and the math redraws the bar on the spot. The 12 styles aren't the choices. They're the starting points.

## What you can change

Everything below is in the in-game menu, and you see each change right away.

### 10 fonts

Original, Vice Script, Neon Tube, Comic Book, Executive, Autobahn, Supercar, Digital Dash, Muscle and Grand Tourer.

Use one font for everything, or mix them for **10,000 font combinations**: the speed, MPH / KM/H, RPM number and road or car name each have their own. Each text also has its own color and size. The speed and unit add letter spacing, and the speed can be slanted.

### 12 RPM bars

- **6 line shapes:** Soft bend, Swoosh, Wave, Hills, Engine wave and Engine rumble
- **6 moving patterns:** Ripple, Zigzag, Pulses, Heartbeat, Bursts and Rough road

![The Gaugeworks speedometer with all 12 RPM bars](screenshots/rpm-styles.png)

*This picture is a mock-up made with the mod's own drawing code. The ones at the top are from the game.*

The bar has **46 settings** of its own:

| Part | What you can change |
|---|---|
| Shape (6) | Style, bump height, softness, thickness, length and upturn |
| Pattern (7) | Length, sharpness, lean, a second wave mixed in and its length, fade at the ends, and what makes it grow |
| Flow (9) | Streaks of light, their distance and length, direction, pace, and whether they follow speed, revs or acceleration |
| Colors (9) | 6 color themes or your own 3-color gradient, where each color sits, and the empty part's color and opacity |
| Animation (9) | 9 effects, their size, strength and pace, what makes them faster, the length and direction of the colors, and what the Equalizer follows and how strongly |
| Movement (5) | Drop on gear changes, how deep it drops, how fast it climbs back, and smoothing |

One more switch turns the bar on or off. The pattern settings apply to the 6 patterns. Near the redline you can add a shake, a glow and sparks, with 4 settings each.

### 9 animated effects

Big effects that burst out of the bar and move with your driving. They work with all 12 bars and are off until you pick one under RPM > Animation.

| Effect | What it does |
|---|---|
| **Neon** | Two strands of plasma twist around the bar while pulses of light race along it |
| **Liquid** | Waves slosh as you accelerate and brake, with splashes and drips |
| **Rainbow road** | A wide seven-color road waves behind the tip and throws off stars |
| **Equalizer** | Columns of light that dance to your car radio, or jump higher with the revs |
| **Aurora** | Tall curtains of light rise off the bar |
| **Inferno** | The bar is on fire, and the flames bend back as you go faster |
| **Police lights** | Red and blue flares with sweeping beams |
| **Lightning** | Bolts arc along the bar and shoot into the air |
| **Nitro** | A blue-white jet at the tip with a flame trailing behind it |

Turn the size up to 200%, or down to 0% to keep the colors inside the bar. The Equalizer follows the radio on game version 1.0.2.1, including stations added by other mods, and you set how strongly it reacts.

**Flashing lights:** Police lights and Lightning flash. The climb arrow, PULL UP and STALL in aircraft blink too, up to 3 times a second.

### 4 indicators

| Indicator | What you can change |
|---|---|
| **Fuel / battery** | 4 styles: icon, bar, triangle or dial. When it shows, place, position, length, height, colors, opacity, low-fuel warning and its label |
| **Engine damage** | When it shows, place, position and size |
| **Handbrake** | On or off, place, position and size |
| **Shift arrow** | On or off, shift point, color, size, pulse and position |

The engine, fuel and handbrake icons share their normal, warning and alert colors, and the engine and fuel icons share their place and size.

### Gears

Off until you turn them on in the **Gears** tab:

- **Gear number:** R, N, 1, 2, 3 and so on, plain or in a circle or box
- **H-pattern:** a gear stick that moves through the gears, with as many as your car has
- One color, a color for each gear, or the colors of the RPM line
- A flash on every gear change, and a warning color when it is time to shift up

Cars with one gear, like most electric ones, show only R while reversing. The gears need game version 1.0.2.1.

### Boats, planes and helicopters

The speedometer knows what you are in and changes by itself:

- **Boats and jet skis:** speed in knots, or MPH or KM/H if you prefer
- **Planes and helicopters:** altitude in feet or meters instead of the RPM, above the sea or above the ground
- **Climb arrow:** points up or down and blinks faster the faster you climb or sink
- **PULL UP** flashes in red when you sink too fast, and in planes **STALL** flashes in yellow when you climb too fast. You set both limits. STALL goes by how fast you climb, because the game does not report a real stall

They look like your car speedometer until you turn on own settings for aircraft or boats in the **Other** tab. Then each gets a complete set of its own.

### Move every part

The **Position** tab moves everything on its own: the speed number, MPH / KM/H, the RPM line and its animation, the RPM number, the road and car name, the icons, the fuel gauge and its label, the shift arrow, the gear number, the H-pattern and the climb arrow. MPH / KM/H can also stick to any corner of the speed number and move along with it.

### Readable in any light

Turn on a **background** for bright streets, beaches and clouds: a soft shadow that hugs every part, or a solid one that grows from a thin border into one rounded box. Choose its size, color and opacity, and which parts get it.

### English, 简体中文, Français, Español

The menu and the speedometer's own words come in English, Simplified Chinese, French and Spanish. Choose in the last row of the **General** tab, **Language / 语言**. 在菜单第一个标签页的最后一行选择语言。 Choisissez la langue sur la dernière ligne du premier onglet. Elige el idioma en la última fila de la primera pestaña.

![The menu in English, Simplified Chinese, French and Spanish](screenshots/languages.png)

*This picture is a mock-up made with the mod's own drawing code.*

### And the rest

- Speed in MPH, KM/H or knots. In cars, matching real cars, the game's own top speeds, or the raw value
- Street, county or car name under the bar
- Start-up animation when the engine starts
- Size, opacity and position of the whole speedometer
- Moves or hides when the phone or on-screen messages overlap it

## What you need

- GTA VI with VISE installed. Made for VISE 0.9.8 and game version 1.0.2.1.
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
- **Q / E**: switch tabs. Past the last tab they go on to Aircraft and Boats, if those have their own settings
- **Del**: put one setting back to its default
- **P**: hide or show the speedometer while the menu is open
- **Esc**: close

With OneBind installed, OneBind's own controller shortcut is used instead.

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

## Source code

Everything is in [source](source): [how to build it](source/BUILDING.md) and [how to add a language](source/LANGUAGES.md).

## License

[MIT](LICENSE)
