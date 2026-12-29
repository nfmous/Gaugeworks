# Changelog

## 1.3.3

A small fix for the background.

### Fixed

- With **Draw under pop-ups** on, the menu preview showed a background that disappeared when the menu closed. The game cannot draw the background in that mode, so the preview no longer shows it either.

**No shadow or box around your speedometer?** Turn off **Draw under pop-ups** (General > Auto-hide). If aircraft or boats have their own settings, turn the background on there too.

Your own settings and positions are kept.

## 1.3.2

Gaugeworks now speaks French and Spanish too. Maintenant en français. Ahora en español.

### New: French and Spanish

- Choose yours in the last row of the **General** tab, **Language / 语言**. Dernière ligne du premier onglet. Última fila de la primera pestaña.
- Everything changes: the menu with all its descriptions, the speedometer's own words (such as NŒUDS, TR/MIN and Carburant, or NUDOS, PIES and Combustible) and the message about new versions.
- They work with all 10 fonts. Digital Dash leaves out the accents and borrows another font for NŒUDS.
- English stays the default, and Simplified Chinese is still there.
- The translations have not been checked by native speakers yet. If something reads wrong, please [open an issue](https://github.com/nfmous/Gaugeworks/issues). Une erreur ? Dites-le-nous. ¿Algún error? Avísanos.

### For translators

- A language with Latin letters now needs little more than a list of words. [LANGUAGES.md](https://github.com/nfmous/Gaugeworks/blob/main/source/LANGUAGES.md) explains it, and the tests check every language.

Your own settings and positions are kept.

## 1.3.1

Gaugeworks now speaks Simplified Chinese, and the source code is public. 现已支持简体中文。

### New: Simplified Chinese

- Choose it in the last row of the **General** tab, **Language / 语言**. 在第一个标签页的最后一行选择。
- It changes everything: the menu with all its descriptions, the speedometer's own words (such as 公里/时, 转/分 and 燃油) and the message about new versions.
- It works with all 10 fonts and keeps their glow, outline and slant.
- English stays the default. **Reset all** leaves the language alone.
- If the menu cannot be shown in Chinese, it stays in English and says why.
- The translation has not been checked by a native speaker yet. If something reads wrong, please [open an issue](https://github.com/nfmous/Gaugeworks/issues). 翻译如有错误，欢迎指出。

### New: source code

- All of the code, with its tests, is in the [source](https://github.com/nfmous/Gaugeworks/tree/main/source) folder. [BUILDING.md](https://github.com/nfmous/Gaugeworks/blob/main/source/BUILDING.md) explains how to build it.
- Want Gaugeworks in your language? [LANGUAGES.md](https://github.com/nfmous/Gaugeworks/blob/main/source/LANGUAGES.md) goes through it step by step.

Your own settings and positions are kept. There are 236 settings now.

## 1.3

Gears for your car, and a speedometer that knows when you are on the water or in the air.

### New: gears

- **Gear number:** shows R, N, 1, 2, 3 and so on, plain or in a circle or box.
- **H-pattern:** a gear stick that moves through the gears. It has as many as your car.
- **Colors:** one color, a color for each gear, or the colors of the RPM line at your current revs.
- They can flash on every gear change, and turn to the warning color when it is time to shift up.
- Cars with one gear, like most electric ones, show only R while reversing. Turn on **D in single-gear cars** to see D as well.
- Both can be moved, resized and given a background. They are off until you turn them on in the new **Gears** tab.
- The gears need game version 1.0.2.1.

### New: boats

- Boats and jet skis show their speed in **KNOTS**. You can also choose MPH, KM/H or the same as in cars.

### New: planes and helicopters

- **Altitude** takes the place of the RPM number, and the RPM line is hidden. Choose feet or meters, above the sea or above the ground.
- **Climb arrow:** points up while you climb and down while you sink, and blinks faster the faster you go.
- **PULL UP** flashes in red when you sink too fast.
- **STALL** flashes in yellow when you climb too fast. Only planes show it.
- Both warnings start at 25 m/s, about 4,900 feet a minute, and you can set each limit yourself. STALL goes by how fast you climb, because the game does not report a real stall.
- The speed can be shown in knots too.
- **The warnings and the arrow blink**, up to 3 times a second. You can turn them off under **Other > Climb arrow**.

### New: own settings for aircraft and boats

- By default they look like your car speedometer.
- Turn on **Own settings for aircraft** or **Own settings for boats** in the new **Other** tab, and choose **Cars**, **Aircraft** or **Boats** at the top of the menu. Each has every tab to itself, and changing one leaves the others alone.
- They start as a copy of your car settings. **Copy cars** brings that copy back.

### Changed

- Planes, helicopters and boats now show their true speed. **Speed reading**, which matches cars to their real top speeds, is only used for cars, so aircraft and boats can read lower than before.
- The tab RPM line is now called **RPM**.
- 235 settings in all, up from 181.

### Menu

- If the speedometer was hidden while you played, the small text at the top right of the menu says why, for example "Was hidden by a pop-up".

Your own settings and positions are kept.

## 1.2

Two serious bugs are fixed, so please update even if you don't need the new features.

### Fixed

- **Game freeze in helicopters.** Taking the pilot's seat of a helicopter could freeze the game. Gaugeworks asked the game for the vehicle's number of gears, and the game itself crashes on that for some aircraft. It now only asks for cars.
- **Settings lost at every start.** With `enable_plugin_watch = true` in `vise.ini`, Gaugeworks saved its settings under a new name each time the game started, so they always went back to the defaults. They are now always in `plugins\Gaugeworks.ini`. If you have none there yet, the newest settings from `plugins\.vise-hot` are taken over by themselves.
- **MPH / KM/H got stuck** partway while you moved it, when its text was wide.
- **The preview faded away** while you were in the menu with the car standing still, if the speedometer was set to fade when stopped.

### New: the Equalizer plays your radio

- The Equalizer effect now follows the music on the car radio, from deep tones on one side to high ones on the other. This includes stations added by other mods.
- **Equalizer follows:** choose Radio, Revs, or Radio with the revs while the radio is off. The last one is the default, so an Equalizer you already use will look different while music plays.
- **Intensity:** how much the bars move with how loud the music is. 50 is normal, 0 stands still.
- Following the radio needs game version 1.0.2.1.

### New: a background for bright scenes

- A soft shadow behind the speedometer keeps it readable on bright streets, beaches and clouds.
- Two styles: **Soft shadow**, or **Solid** with a clear edge. Solid is a border at 2 px and grows into one rounded box from 24 px on.
- Set its size, color and opacity.
- Pick which of the 9 parts get it: speed number, MPH / KM/H, RPM line, RPM number, road and car name, engine icon, fuel gauge, handbrake icon and shift arrow.
- It is off until you turn it on under **Layout > Background**.

### New: the Position tab

- Everything that can be moved is now in one tab, sorted by part. A closed category shows whether you moved it.
- These can now be moved on their own: the speed number, the RPM line, the RPM number, the road and car name, and the animation on the RPM line.
- MPH / KM/H, the shift arrow and the text under the line can be moved much further than before.
- **Attach to speed number:** MPH / KM/H can stick to a corner of the speed number, however many digits it has, and moves along with it. Choose top left, top right, bottom left or bottom right, then fine-tune it from there.

### Menu

- Press **P** in the menu to hide or show the speedometer, or LT + A on a controller. You can change the key under **General > Keys and controller**.
- The RPM line in the preview moves up and down while the car stands still, so you can see what your settings do.
- 181 settings in all, up from 150.

Your own settings and positions are kept.

## 1.1

- Nine animated effects for the RPM bar: Neon, Liquid, Rainbow road, Equalizer, Aurora, Inferno, Police lights, Lightning and Nitro.
- Set their size, strength and pace, and whether speed, revs or acceleration makes them faster.
- The update message shows a shorter address.

## 1.0.1

- A message at the start of the game when there is a newer version. It can be turned off in the menu.

## 1.0

- First release.
