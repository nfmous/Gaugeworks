# Changelog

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
