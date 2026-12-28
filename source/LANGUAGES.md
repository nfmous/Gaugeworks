# Adding a language

How Simplified Chinese was made, in the order to work in for the next one.

## Where things are

| File | What |
|---|---|
| `chinese.hpp` | The words. `phrases`: the menu, by its English text. `spoken`: the speedometer and the update notice. |
| `language.hpp` | `L()` looks up menu text, `W()` looks up the speedometer's words. `Han` draws what VISE's own text cannot. |
| `fonts.hpp` | `isHan`, `HanSize`, `Type::step`, `Type::build`: the speedometer's letters in all ten fonts. |
| `menu.hpp` | The Language row in `meta[]`, its options, and `shown()` for the language's own name. |
| `hud.cpp` | The setting `Language` (0 English, 1 Chinese). It is in `sharedSetting`, so all vehicles use the same. |
| `test_language.hpp` | The checks, `test.exe l`. |

Only English and Chinese exist so far. `L()`, `W()`, `shown()` and `speaksChinese()` ask "Chinese or not". The second language has to turn that into a table picked by the value of `Language`. Do this first, with Chinese as the only entry, and run the tests before adding words.

## Steps

1. **Find out how it can be drawn.** VISE's text has Latin letters up to U+017F and general punctuation, nothing else.
   - Latin alphabet (French, German, Spanish, Polish, Turkish): no drawing work. Check that every letter is in that range.
   - Anything else (Japanese, Korean, Russian): it needs `Han`. `Han::in()` looks for bytes from 0xE3 up, which finds Chinese, Japanese and Korean. It misses Cyrillic and Greek (0xCE to 0xD1), so widen it and `isHan` for those. Letters there are not square: `Type::step` needs their real widths.
   - Pick a font that comes with Windows and add it to `hasFont()` with a few of the language's own letters to test for. Never show boxes: without the font the menu stays in English and says why.
   - Right-to-left scripts (Arabic, Hebrew) are not possible with this layout as it is.
2. **Add the words.** Copy `chinese.hpp`, translate both tables, keep every `%s`. Rules:
   - Short names. Tabs have room for about 50 px, a name must not reach its slider, a description gets two lines.
   - Stay the same as English: names of fonts, keys, INI, MPH and KM/H where the language uses them, gears (R N D 1), E and F on the dial. Roads and cars are named by the game.
   - Where the menu quotes a word of the speedometer, use the word that is shown there.
   - One English word can need two translations. The menu's "RPM" tab and the "RPM" behind the number are separate for that reason. If two rows need different words for the same English, change the English of one.
3. **Add it to the menu.** `Language` in `hud.cpp`: raise the maximum and the comment. In `menu.hpp`: the option in English, and its own name in `shown()`, so that anyone can find it in any language. The row stays last in General, under its separator. English stays the default (0), and new languages get the next number: the number is what is saved in players' INI files.
4. **Text written later.** New menu text goes through `L()`, new words of the speedometer through `W()`. With something in the middle: `L("Hold %s", {key})`, never pieces put together, as word order differs.
5. **Test.** `test.exe l` fails with the text in question when:
   - a menu text has no translation, or the number of `%s` differs;
   - the font has no such letter;
   - in any tab, section or warning, at 1080p and 4K, text overlaps, leaves the panel or is still English;
   - a word of the speedometer is missing in any font, vehicle or drawing mode;
   - the language takes more than one canvas, or keeps it when the menu is closed.

   Run its loops for the new language too. They set `V(Language) = 1` now.
6. **Look at it.** `tools/menu-pictures.js` and `tools/speedometer-pictures.js` put code into a copy of `test.cpp` that draws the menu and all fonts as SVG. Each says at its top how to use it. They found what tests did not: bold letters that ran together at 14 px, a broken slash in Digital Dash, strokes too thin in Muscle.
7. **Full build** with `build.cmd`: all parts have to pass, as English must not change.
8. **A native speaker reads it** before it is called finished, with the pictures at hand. Then try it in the game.
9. **README**: say where the row is, in English and in the language itself.

Source files are UTF-8 without a BOM, compiled with `/utf-8` (in `build.cmd`). Without it the build stops with a message.
