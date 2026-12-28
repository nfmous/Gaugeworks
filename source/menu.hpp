// Settings panel for Gaugeworks, styled after LarpMoreBetter's F10 sheet.
// Included once by hud.cpp, inside its anonymous namespace. Everything here runs
// on the overlay thread except key() and blockTick().
#pragma once

enum Tab { General, Layout, Position, Text, RpmBar, GearTab, IconTab, Effects, Other, TabCount };
constexpr const char *tabNames[] = {"General", "Layout", "Position", "Text", "RPM",
                                    "Gears", "Icons", "Effects", "Other"};
struct Meta {
  const char *name;
  int tab;
  const char *section; // "" sits above the sections and is always in view
  const char *label, *about;
  const char *unit = "";    // "%" shows a 0..1 fraction as a percentage
  const char *options = ""; // choices separated by '|', first one = lo
  const char *needs = "";   // hidden until this setting is on (see usable)
  const char *inner = "";   // a section inside of the section
};
// Display order; a section's rows stand together. Every schema entry appears
// exactly once (checked below).
constexpr Meta meta[] = {
    {"Enabled", General, "", "Speedometer", "Shows the speedometer while you drive."},
    {"Units", General, "", "Units", "The unit your speed is shown in.", "", "MPH|KM/H"},
    {"SpeedCurve", General, "", "Speed reading",
     "Real cars: tops out like the real car, so a stock Thrax nears 236 MPH. Game: the game's own speed, near 171. Raw: no adjustment.", "",
     "Raw|Game|Real cars"},
    {"CheckForUpdates", General, "", "Check for updates", "Asks GitHub once, when the game starts, whether there is a newer version."},
    {"fSpeedMultiplier", General, "Fine-tuning", "Speed multiplier",
     "Scales the number shown. Your vehicle is not affected.", "x"},
    {"Deadzone", General, "Fine-tuning", "Standstill threshold",
     "Speeds under this show as 0, so a parked car does not flicker.", " m/s"},
    {"SteadyZero", General, "Fine-tuning", "Hide 1 MPH at idle",
     "Stays at 0 until you reach 2 MPH, so it cannot flicker 0, 1, 0. Slowing down still shows 1."},
    {"MakeRoom", General, "Auto-hide", "Hide for pop-ups", "Clears the way when the game shows something there: phone, calls, titles, notices.", "",
     "Off|If it overlaps|Always"},
    {"Beneath", General, "Auto-hide", "Draw under pop-ups", "Lets the game draw it, so notices cover it. It can blink when the game's scripts miss a frame."},
    {"FadeStopped", General, "Auto-hide", "Fade when stopped",
     "Hides the speedometer after you have been standing still."},
    {"Delay", General, "Auto-hide", "Fade delay", "How long to wait at a standstill before fading.",
     " s", "", "FadeStopped"},
    {"Duration", General, "Auto-hide", "Fade time", "How long the fade itself takes.", " s", "",
     "FadeStopped"},
    {"HidePaused", General, "Auto-hide", "Hide when paused", "Hides the HUD in the pause menu. No live data on this build."},
    {"MenuKey", General, "Keys and controller", "Menu key",
     "Opens this menu. F6 is recommended: LarpMoreBetter also frees the mouse on F6."},
    {"PadMenu", General, "Keys and controller", "Controller shortcut",
     "Opens and closes this menu from a controller. Hold for a moment.", "",
     "Off|Click both sticks|LB + RB + Down|Hold View"},
    {"PreviewKey", General, "Keys and controller", "Preview key",
     "Hides or shows the speedometer while this menu is open. LT + A on a controller. Delete clears it."},
    {"ReloadKey", General, "Keys and controller", "Reload key",
     "Re-reads Gaugeworks.ini after editing it by hand. Delete clears it."},
    // The last row, under a line of its own, so that it is found without reading the menu.
    {"Language", General, "", "Language", "The language of this menu and of the speedometer.", "", "English|Simplified Chinese|French|Spanish"},

    {"Scale", Layout, "", "Size", "Size of the whole speedometer.", "%"},
    {"Opacity", Layout, "", "Opacity", "How solid the speedometer looks.", "%"},

    {"Backing", Layout, "", "Background", "Darkens what is behind the speedometer, so it reads well in bright scenes. Its settings are below."},
    {"BackingStyle", Layout, "Background settings", "Style", "Soft shadow is dark at the letters and fades out. Solid has a clear edge: a border at 2 px, one rounded box from 24 px on.", "", "Soft shadow|Solid", "Backing"},
    {"BackingReach", Layout, "Background settings", "Size", "How far it grows off every part. The larger, the more the parts run together.", " px", "", "Backing"},
    {"BackingSpeed", Layout, "Background settings", "Speed number", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingUnit", Layout, "Background settings", "MPH / KM/H", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingBar", Layout, "Background settings", "RPM line", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingRpm", Layout, "Background settings", "RPM number", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingInfo", Layout, "Background settings", "Road and car name", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingEngine", Layout, "Background settings", "Engine icon", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingFuel", Layout, "Background settings", "Fuel / battery", "Is there a background behind it, and behind its label?", "", "", "Backing", "Elements"},
    {"BackingBrake", Layout, "Background settings", "Handbrake icon", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingArrow", Layout, "Background settings", "Shift arrow", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingGear", Layout, "Background settings", "Gear number", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingStick", Layout, "Background settings", "H-pattern", "Is there a background behind it?", "", "", "Backing", "Elements"},
    {"BackingColor", Layout, "Background settings", "Color", "Color of the background.", "", "", "Backing"},
    {"BackingShade", Layout, "Background settings", "Opacity", "How solid the background is.", "%", "", "Backing"},

    {"Anchor", Position, "Whole speedometer", "Screen corner", "Where the speedometer sits.", "",
     "Top left|Top right|Bottom left|Bottom right|Center"},
    {"MarginX", Position, "Whole speedometer", "Side margin", "Distance from the left or right screen edge.", " px"},
    {"MarginY", Position, "Whole speedometer", "Top / bottom margin", "Distance from the top or bottom screen edge.", " px"},
    {"X", Position, "Whole speedometer", "Move X", "Moves everything right, or left when negative.", " px"},
    {"Y", Position, "Whole speedometer", "Move Y", "Moves everything down, or up when negative.", " px"},
    {"SpeedX", Position, "Speed number", "Move X", "Moves the speed number right, or left when negative.", " px", "", ""},
    {"SpeedY", Position, "Speed number", "Move Y", "Moves the speed number down, or up when negative.", " px", "", ""},
    {"UnitAttach", Position, "MPH / KM/H", "Attach to speed number", "Keeps it right at the speed number, however many digits that has, and moves along with it."},
    {"UnitCorner", Position, "MPH / KM/H", "Corner", "Where at the speed number it sits.", "", "Top left|Top right|Bottom left|Bottom right", "UnitAttach"},
    {"UnitGapX", Position, "MPH / KM/H", "Move X", "Moves it right, or left when negative, from that corner.", " px", "", "UnitAttach"},
    {"UnitGapY", Position, "MPH / KM/H", "Move Y", "Moves it down, or up when negative, from that corner.", " px", "", "UnitAttach"},
    {"UnitX", Position, "MPH / KM/H", "Position X", "Where it starts, from the left of the speedometer.", " px", "", "Detached"},
    {"UnitY", Position, "MPH / KM/H", "Position Y", "Where it stands, from the top of the speedometer.", " px", "", "Detached"},
    {"BarX", Position, "RPM line", "Move X", "Moves the line, with its animation and the shift arrow, right, or left when negative.", " px", "", "Bar"},
    {"BarY", Position, "RPM line", "Move Y", "Moves the line, with its animation and the shift arrow, down, or up when negative.", " px", "", "Bar"},
    {"ColorX", Position, "Animation", "Move X", "Moves the animation alone right, or left when negative.", " px", "", "Wild"},
    {"ColorY", Position, "Animation", "Move Y", "Moves the animation alone down, or up when negative.", " px", "", "Wild"},
    {"RpmX", Position, "RPM number", "Move X", "Moves the RPM number right, or left when negative.", " px", "", "Numeric"},
    {"RpmY", Position, "RPM number", "Move Y", "Moves the RPM number down, or up when negative.", " px", "", "Numeric"},
    {"InfoX", Position, "Road and car name", "Move X", "Moves the road or car name right, or left when negative.", " px", "", "Info"},
    {"InfoY", Position, "Road and car name", "Move Y", "Moves the road or car name down, or up when negative.", " px", "", "Info"},
    {"TextY", Position, "RPM number + name together", "Height", "Where both of them stand, from the top of the speedometer.", " px"},
    {"GearX", Position, "Gear number", "Move X", "Moves the gear number right, or left when negative.", " px", "", "GearNumber"},
    {"GearY", Position, "Gear number", "Move Y", "Moves the gear number down, or up when negative.", " px", "", "GearNumber"},
    {"StickSpot", Position, "H-pattern", "Place", "Where the H-pattern sits.", "", "Left|Right|Above", "GearStick"},
    {"StickX", Position, "H-pattern", "Move X", "Moves the H-pattern right, or left when negative.", " px", "", "GearStick"},
    {"StickY", Position, "H-pattern", "Move Y", "Moves the H-pattern down, or up when negative.", " px", "", "GearStick"},
    {"TrendX", Position, "Climb arrow", "Move X", "Moves the arrow of planes and helicopters, and PULL UP and STALL, right, or left when negative.", " px", "", "Trend"},
    {"TrendY", Position, "Climb arrow", "Move Y", "Moves the arrow of planes and helicopters, and PULL UP and STALL, down, or up when negative.", " px", "", "Trend"},
    {"IconSpot", Position, "Engine and fuel icons", "Place", "Where the engine and fuel icons sit.", "",
     "Upper right|Along the upturn|Left side|Above speed"},
    {"IconX", Position, "Engine and fuel icons", "Move X", "Moves both icons right, or left when negative.", " px", "", ""},
    {"IconY", Position, "Engine and fuel icons", "Move Y", "Moves both icons down, or up when negative.", " px", "", ""},
    {"FuelSpot", Position, "Fuel gauge", "Place", "Where the fuel gauge sits.", "",
     "With engine icon|Under the road name|End of the line", "FuelIcon"},
    {"FuelX", Position, "Fuel gauge", "Move X", "Moves the fuel gauge alone right, or left when negative.", " px", "", "FuelIcon"},
    {"FuelY", Position, "Fuel gauge", "Move Y", "Moves the fuel gauge alone down, or up when negative.", " px", "", "FuelIcon"},
    {"FuelLabelAt", Position, "Fuel gauge label", "Side", "Where the label sits. It stays with the gauge when that moves.", "", "Above|Below|Left|Right", "Named"},
    {"FuelLabelX", Position, "Fuel gauge label", "Move X", "Moves the label right, or left when negative.", " px", "", "Named"},
    {"FuelLabelY", Position, "Fuel gauge label", "Move Y", "Moves the label down, or up when negative.", " px", "", "Named"},
    {"BrakeSpot", Position, "Handbrake icon", "Place", "Where the handbrake icon sits.", "",
     "By the RPM number|With other icons|End of the line|Left of speed", "BrakeIcon"},
    {"BrakeX", Position, "Handbrake icon", "Move X", "Moves the icon right, or left when negative.", " px", "", "BrakeIcon"},
    {"BrakeY", Position, "Handbrake icon", "Move Y", "Moves the icon down, or up when negative.", " px", "", "BrakeIcon"},
    {"ArrowX", Position, "Shift arrow", "Offset X", "Distance past the end of the line.", " px", "", "Arrow"},
    {"ArrowY", Position, "Shift arrow", "Offset Y", "Height relative to the line.", " px", "", "Arrow"},

    {"Font", Text, "", "Font for all text", "Used by every text below that is set to Same as all."},
    {"Shadow", Text, "", "Drop shadow", "Keeps the text readable over bright scenes."},
    {"SpeedFont", Text, "Speed number", "Font", "The font of the speed number."},
    {"SpeedColor", Text, "Speed number", "Color", "Color of the speed number."},
    {"SpeedSize", Text, "Speed number", "Size", "Height of the digits.", " px"},
    {"Tracking", Text, "Speed number", "Spacing", "Gap between digits.", " px"},
    {"Italic", Text, "Speed number", "Slanted", "Leans the digits to the right."},
    {"Stroke", Text, "Speed number", "Thickness", "Line weight of the Original font's digits.", " px", "", "SpeedFont"},
    {"UnitFont", Text, "MPH / KM/H", "Font", "The font of the MPH or KM/H label."},
    {"UnitColor", Text, "MPH / KM/H", "Color", "Color of the MPH or KM/H label."},
    {"UnitSize", Text, "MPH / KM/H", "Size", "Height of the label.", " px"},
    {"UnitSpacing", Text, "MPH / KM/H", "Spacing", "Gap between letters.", " px"},
    {"Numeric", Text, "RPM number", "Show", "Shows RPM as a number under the line."},
    {"RpmRound", Text, "RPM number", "Round to 100", "Shows the nearest 100, so the number is calmer. A running engine shows at least 100.", "", "", "Numeric"},
    {"RpmFont", Text, "RPM number", "Font", "The font of the RPM number.", "", "", "Numeric"},
    {"RpmColor", Text, "RPM number", "Color", "Color of the RPM number.", "", "", "Numeric"},
    {"RpmSize", Text, "RPM number", "Size", "Text size.", " px", "", "Numeric"},
    {"WarningTint", Text, "RPM number", "Redline tint", "Tints the RPM number near the redline.", "", "", "Numeric"},
    {"Warning", Text, "RPM number", "Redline color", "The color it turns near the redline.", "", "", "WarningTint"},
    {"Estimate", Text, "RPM number", "Estimate", "Guesses an RPM figure when only a fraction is known.", "", "", "Numeric"},
    {"EstimateLimit", Text, "RPM number", "Estimated redline", "Redline used for the guess.", " rpm", "", "Estimate"},
    {"Info", Text, "Road and car name", "Show", "What the line under the bar says.", "",
     "Off|Street|County|Make|Make + model|Model"},
    {"InfoFont", Text, "Road and car name", "Font", "The font of the road or car name.", "", "", "Info"},
    {"InfoColor", Text, "Road and car name", "Color", "Color of the road or car name.", "", "", "Info"},
    {"ContextSize", Text, "Road and car name", "Size", "Text size. Long names shrink to fit.", " px", "", "Info"},

    {"Bar", RpmBar, "", "RPM line", "The line under the speed."},
    {"LineShape", RpmBar, "Shape", "Line shape", "Engine wave and Engine rumble follow the engine and are flat in electric cars. From Ripple on it is a pattern with settings of its own.", "",
     "Soft bend|Swoosh|Wave|Hills|Engine wave|Engine rumble|Ripple|Zigzag|Pulses|Heartbeat|Bursts|Rough road", "Bar"},
    {"BumpHeight", RpmBar, "Shape", "Bump height", "Height of the bumps in the line.", " px", "", "LineShape"},
    {"Softness", RpmBar, "Shape", "Softness", "How gently the line turns up at the end.", " px", "", "Bar"},
    {"Thickness", RpmBar, "Shape", "Thickness", "Thickness of the line.", " px", "", "Bar"},
    {"Width", RpmBar, "Shape", "Length", "Length up to where it turns up.", " px", "", "Bar"},
    {"Incline", RpmBar, "Shape", "Upturn", "Length of the end that turns up.", " px", "", "Bar"},
    {"PatternLength", RpmBar, "Pattern", "Length", "From one repeat to the next.", " px", "", "Pattern"},
    {"PatternSharp", RpmBar, "Pattern", "Sharpness", "From round to pointed. A tall, short pattern stays rounder.", "%", "", "Pattern"},
    {"PatternLean", RpmBar, "Pattern", "Lean", "Makes one side steeper, like a breaking wave.", "%", "", "Pattern"},
    {"PatternMix", RpmBar, "Pattern", "Second wave", "Mixes in the same pattern at another length, so it repeats less evenly.", "%", "", "Pattern"},
    {"PatternRatio", RpmBar, "Pattern", "Second length", "Length of the second wave, compared to the first.", "x", "", "PatternMix"},
    {"PatternEnds", RpmBar, "Pattern", "Fade at the ends", "How softly the pattern starts and stops along the line.", "%", "", "Pattern"},
    {"PatternGrow", RpmBar, "Pattern", "Height grows with", "Speed makes it flat when standing and full at the full speed below. Bump height is the most it gets.", "", "Nothing|Speed|Revs|Speed and revs|Acceleration", "Pattern"},
    {"Streaks", RpmBar, "Flow", "Streaks of light", "Light running along the filled part of the line. Works with every shape.", "%", "", "Bar"},
    {"StreakGap", RpmBar, "Flow", "Streak distance", "From one streak to the next.", " px", "", "Streaks"},
    {"StreakLength", RpmBar, "Flow", "Streak length", "How much of that distance is lit.", "%", "", "Streaks"},
    {"FlowBy", RpmBar, "Flow", "Moves with", "What sets the pace of the pattern and the streaks.", "", "Steady|Speed|Revs|Speed and revs|Acceleration", "Flow"},
    {"FlowReverse", RpmBar, "Flow", "Reverse when not accelerating", "The pattern runs backwards while you coast or brake, faster the harder you brake.", "", "", "Pushed"},
    {"FlowForce", RpmBar, "Flow", "Full acceleration at", "Speed gained in a second where movement and height are at their most.", " mph/s", "", "Push"},
    {"FlowPace", RpmBar, "Flow", "Pace", "How fast they move. 0 stands still.", "x", "", "Flow"},
    {"FlowTop", RpmBar, "Flow", "Full speed at", "The car's speed where the movement and height are at their most.", " mph", "", "Flow"},
    {"FlowBack", RpmBar, "Flow", "Move left", "Moves them to the left instead of the right.", "", "", "Flow"},
    {"Theme", RpmBar, "Colors", "Color theme", "The line's gradient. Custom lets you pick the colors.", "",
     "Vice|Motorsport|Arctic|Amber|Emerald|Monochrome|Custom", "Bar"},
    {"Start", RpmBar, "Colors", "Low RPM color", "Left end of the gradient.", "", "", "Theme"},
    {"Middle", RpmBar, "Colors", "Mid RPM color", "Middle of the gradient.", "", "", "Theme"},
    {"End", RpmBar, "Colors", "High RPM color", "Right end of the gradient.", "", "", "Theme"},
    {"StopA", RpmBar, "Colors", "Low color stop", "Where the low color ends.", "%", "", "Theme"},
    {"StopB", RpmBar, "Colors", "Mid color stop", "Where the middle color sits.", "%", "", "Theme"},
    {"StopC", RpmBar, "Colors", "High color stop", "Where the high color begins.", "%", "", "Theme"},
    {"Track", RpmBar, "Colors", "Empty color", "Color of the unfilled part.", "", "", "Bar"},
    {"TrackAlpha", RpmBar, "Colors", "Empty opacity", "Opacity of the unfilled part.", "%", "", "Bar"},
    {"ColorMove", RpmBar, "Animation", "Style", "Big effects that burst out of the line and follow the engine. Police lights and Lightning flash.", "",
     "Off|Neon|Liquid|Rainbow road|Equalizer|Aurora|Inferno|Police lights|Lightning|Nitro", "Bar"},
    {"EqualizerBy", RpmBar, "Animation", "Equalizer follows", "Radio shows the music itself, from deep tones to high ones, also of stations added by other mods.", "",
     "Revs|Radio|Radio, else revs", "Equalizer"},
    {"EqualizerForce", RpmBar, "Animation", "Intensity", "How much the bars move with how loud the music is. 50 is normal, 0 stands still.", "", "", "Heard"},
    {"ColorWild", RpmBar, "Animation", "Size", "How far it breaks out of the line. At 0 only the line itself changes color.", "%", "", "ColorMove"},
    {"ColorBright", RpmBar, "Animation", "Strength", "Opacity of what is outside of the line.", "%", "", "Wild"},
    {"ColorPace", RpmBar, "Animation", "Pace", "How fast the colors move. 0 stands still.", "x", "", "ColorMove"},
    {"ColorBy", RpmBar, "Animation", "Faster with", "Slow at first, and up to the full pace with this.", "", "Nothing|Speed|Revs|Speed and revs|Acceleration", "ColorMove"},
    {"ColorSpan", RpmBar, "Animation", "Color length", "How much of the line one run through the colors takes.", "%", "", "ColorMove"},
    {"ColorBack", RpmBar, "Animation", "Move left", "Moves the colors to the left instead of the right.", "", "", "ColorMove"},
    {"ShiftSlam", RpmBar, "Movement", "Drop on gear change", "The line slams down when a gear is changed and climbs slowly back to the real revs.", "", "", "Bar"},
    {"ShiftDepth", RpmBar, "Movement", "Drop depth", "How much of the line is lost at a gear change.", "%", "", "ShiftSlam"},
    {"ShiftRise", RpmBar, "Movement", "Climb back", "How long the way back up takes.", " s", "", "ShiftSlam"},
    {"Smoothing", RpmBar, "Movement", "Smoothing", "Higher values make the line move more softly.", " s", "", "Bar"},
    {"Retraction", RpmBar, "Movement", "Shift drop speed", "How fast the line falls after a shift.", "", "", "Bar"},

    {"GearNumber", GearTab, "", "Gear number", "Shows the gear you are in: R, N, 1, 2, 3 and so on."},
    {"GearStick", GearTab, "", "H-pattern", "Shows a gear stick that moves through the gears. It has as many as your car."},
    {"GearIdle", GearTab, "", "N when standing", "Shows N while you stand still. Off: only what the game has in, which is mostly 1.", "", "", "GearAny"},
    {"GearSingle", GearTab, "", "D in single-gear cars", "Off: cars with one gear, as most electric ones, show only R while reversing.", "", "", "GearAny"},
    {"GearFlash", GearTab, "", "Flash on a change", "Lights up for a moment when the gear changes.", "", "", "GearAny"},
    {"GearWarn", GearTab, "", "Shift warning", "Turns to the warning color when it is time to shift up.", "", "", "GearAny"},
    {"GearColorBy", GearTab, "", "Color", "One color, a color for each gear, or the RPM line's color at the revs you have.", "", "One color|By gear|Like the RPM line", "GearAny"},
    {"GearR", GearTab, "Gear colors", "R", "Color of reverse.", "", "", "GearMany"},
    {"GearN", GearTab, "Gear colors", "N", "Color of neutral.", "", "", "GearMany"},
    {"Gear1", GearTab, "Gear colors", "1", "Color of first gear, and of D.", "", "", "GearMany"},
    {"Gear2", GearTab, "Gear colors", "2", "Color of second gear.", "", "", "GearMany"},
    {"Gear3", GearTab, "Gear colors", "3", "Color of third gear.", "", "", "GearMany"},
    {"Gear4", GearTab, "Gear colors", "4", "Color of fourth gear.", "", "", "GearMany"},
    {"Gear5", GearTab, "Gear colors", "5", "Color of fifth gear.", "", "", "GearMany"},
    {"Gear6", GearTab, "Gear colors", "6", "Color of sixth gear.", "", "", "GearMany"},
    {"Gear7", GearTab, "Gear colors", "7 and up", "Color of all gears above the sixth.", "", "", "GearMany"},
    {"GearColor", GearTab, "Gear number look", "Color", "Color of the gear number.", "", "", "GearOne"},
    {"GearSize", GearTab, "Gear number look", "Size", "Size of the gear number.", " px", "", "GearNumber"},
    {"GearFont", GearTab, "Gear number look", "Font", "Font of the gear number and of the H-pattern's letters.", "", "", "GearAny"},
    {"GearFrame", GearTab, "Gear number look", "Frame", "A line around the gear number.", "", "None|Circle|Box", "GearNumber"},
    {"StickInk", GearTab, "H-pattern look", "Knob color", "Color of the knob and of the gear that is in.", "", "", "StickOne"},
    {"StickColor", GearTab, "H-pattern look", "Pattern color", "Color of the grooves and the other gears.", "", "", "GearStick"},
    {"StickAlpha", GearTab, "H-pattern look", "Pattern opacity", "How solid the grooves and the other gears are.", "%", "", "GearStick"},
    {"StickSize", GearTab, "H-pattern look", "Size", "Height of the pattern.", " px", "", "GearStick"},
    {"StickThick", GearTab, "H-pattern look", "Thickness", "Thickness of the grooves.", " px", "", "GearStick"},
    {"StickBall", GearTab, "H-pattern look", "Knob size", "Radius of the knob.", " px", "", "GearStick"},
    {"StickLabels", GearTab, "H-pattern look", "Letters", "Writes the gears at the ends of the pattern.", "", "", "GearStick"},
    {"StickLeft", GearTab, "H-pattern look", "Reverse at the left", "Puts R at the upper left. Off: at the lower right.", "", "", "GearStick"},

    {"EngineIcon", IconTab, "", "Engine", "Lights up when the engine is damaged: amber first, then red.", "", "Off|When damaged|Always"},
    {"FuelIcon", IconTab, "", "Fuel / battery", "How much is left. In this menu a gauge that is hidden right now is faint, so you can place it.", "", "Off|When low|Always"},
    {"FuelBelow", IconTab, "", "Low means below", "The gauge appears when less than this is left.", "%", "", "FuelLow"},
    {"BrakeIcon", IconTab, "", "Handbrake", "Shows while the handbrake is on."},
    {"IconLevels", IconTab, "", "Fill the icons", "Fills the icons with the fuel left and the engine's condition."},
    {"FuelStyle", IconTab, "Fuel gauge", "Style", "The bar and triangle fill from left to right. The dial goes from E to F.", "", "Icon|Bar|Triangle|Dial", "FuelIcon"},
    {"FuelLabel", IconTab, "Fuel gauge", "Label", "Writes Fuel, or Battery in electric cars, at the bar or triangle.", "", "", "FuelHeight"},
    {"DialLabel", IconTab, "Fuel gauge", "Label", "Writes Fuel, or Battery in electric cars, at the icon or dial.", "", "", "DialLabel"},
    {"FuelLabelSize", IconTab, "Fuel gauge", "Label size", "Size of the label's letters.", " px", "", "Named"},
    {"FuelLength", IconTab, "Fuel gauge", "Length", "Length of the bar or triangle, width of the dial.", " px", "", "FuelStyle"},
    {"FuelHeight", IconTab, "Fuel gauge", "Height", "Height of the bar. The triangle's tall end is twice this.", " px", "", "FuelHeight"},
    {"FuelFill", IconTab, "Fuel gauge", "Fill color", "What is left, or the dial's pointer and letters.", "", "", "FuelStyle"},
    {"FuelBack", IconTab, "Fuel gauge", "Background color", "The empty part, or the dial's arc.", "", "", "FuelStyle"},
    {"FuelBackAlpha", IconTab, "Fuel gauge", "Background opacity", "Opacity of the background.", "%", "", "FuelStyle"},
    {"FuelWarn", IconTab, "Fuel gauge", "Warning colors", "Changes the fill to the warning color below 25% and the alert color below 10%.", "", "", "FuelStyle"},
    {"IconSize", IconTab, "Engine and fuel", "Size", "Height of the icons.", " px"},
    {"BrakeSize", IconTab, "Handbrake icon", "Size", "Height of the icon.", " px", "", "BrakeIcon"},
    {"IconColor", IconTab, "Icon colors", "Normal", "When all is well. Also the fuel gauge's label."},
    {"IconWarn", IconTab, "Icon colors", "Warning", "Damaged engine, or little fuel left."},
    {"IconAlert", IconTab, "Icon colors", "Alert", "Nearly broken or empty, and the handbrake."},

    {"StartUp", Effects, "Engine start", "Start-up", "Dashes while the engine is off and the car stands still. When it starts, the speed and the RPM line sweep once.", "", "Off|Engine starts|Every time you get in"},
    {"StartTime", Effects, "Engine start", "Duration", "From ignition until everything is back to normal.", " s", "", "StartUp"},
    {"StartTop", Effects, "Engine start", "Sweep up to", "The speed the number runs up to.", "", "", "StartUp"},
    {"StartFill", Effects, "Engine start", "RPM fill", "How far the RPM line fills before it drains.", "%", "", "StartUp"},
    {"Arrow", Effects, "Shift arrow", "Show", "Shows an arrow when it is time to shift up."},
    {"Threshold", Effects, "Shift arrow", "Shift point", "RPM at which the arrow appears.", "%", "", "Arrow"},
    {"ArrowColor", Effects, "Shift arrow", "Color", "Color of the arrow.", "", "", "Arrow"},
    {"ArrowSize", Effects, "Shift arrow", "Size", "Size of the arrow.", " px", "", "Arrow"},
    {"Pulse", Effects, "Shift arrow", "Pulse", "How fast the arrow pulses. 0 keeps it steady.", " Hz", "", "Arrow"},
    {"Erratic", Effects, "Redline shake", "Shake", "Shakes the line's tip near the redline."},
    {"Onset", Effects, "Redline shake", "Start", "RPM at which the shake begins.", "%", "", "Erratic"},
    {"Jitter", Effects, "Redline shake", "Amount", "How far the tip moves.", " px", "", "Erratic"},
    {"Frequency", Effects, "Redline shake", "Speed", "How fast the tip moves.", " Hz", "", "Erratic"},
    {"Sparks", Effects, "Edge sparks", "Edge sparks", "A few tiny sparks fly off the tip of the line at extreme revs."},
    {"SparkAmount", Effects, "Edge sparks", "Amount", "How many there are.", "%", "", "Sparks"},
    {"SparkFrom", Effects, "Edge sparks", "Start", "RPM at which they begin.", "%", "", "Sparks"},
    {"SparkColor", Effects, "Edge sparks", "Color", "Color of a new spark. It cools down to the line's own color.", "", "", "Sparks"},
    {"Glow", Effects, "Redline glow", "Glow", "Adds a glow to the line's tip near the redline."},
    {"Intensity", Effects, "Redline glow", "Strength", "Opacity of the glow.", "%", "", "Glow"},
    {"GlowColor", Effects, "Redline glow", "Color", "Color of the glow, also behind white neon text."},
    {"Flicker", Effects, "Redline glow", "Flicker", "Brightness flicker of the tip near the redline.", "%"},

    {"AirOwn", Other, "", "Own settings for aircraft", "Adds Aircraft at the top of this menu, with settings of its own for planes and helicopters. They start as a copy of those for cars."},
    {"BoatOwn", Other, "", "Own settings for boats", "Adds Boats at the top of this menu, with settings of its own for boats and jet skis. They start as a copy of those for cars."},
    {"AirAltitude", Other, "Aircraft", "Altitude", "Shows how high you are in place of the RPM, without the RPM line. Its font and color are in Text, RPM number."},
    {"AltUnits", Other, "Aircraft", "Altitude unit", "The unit your altitude is shown in.", "", "Feet|Meters", "AirAltitude"},
    {"AltFrom", Other, "Aircraft", "Measured from", "Sea, as on a real altimeter, or the ground right below you.", "", "Sea|Ground", "AirAltitude"},
    {"AirUnits", Other, "Aircraft", "Speed unit", "The unit your speed is shown in, in planes and helicopters.", "", "Same as cars|MPH|KM/H|Knots"},
    {"Trend", Other, "Climb arrow", "Climb arrow", "In planes and helicopters: points up or down, and blinks faster the faster you climb or sink."},
    {"TrendWarn", Other, "Climb arrow", "PULL UP and STALL", "Flashes PULL UP when you sink too fast. In planes also STALL when you climb too fast.", "", "", "Trend"},
    {"TrendPull", Other, "Climb arrow", "PULL UP from", "How fast you have to sink. 25 m/s is about 4900 feet a minute.", " m/s", "", "Trend"},
    {"TrendStall", Other, "Climb arrow", "STALL from", "How fast a plane has to climb. The game does not tell of a real stall.", " m/s", "", "Trend"},
    {"TrendSize", Other, "Climb arrow", "Size", "Size of the arrow and the words.", " px", "", "Trend"},
    {"TrendFont", Other, "Climb arrow", "Font", "Font of PULL UP and STALL.", "", "", "Trend"},
    {"TrendDown", Other, "Climb arrow", "Down color", "Color of the arrow while you sink.", "", "", "Trend"},
    {"TrendUp", Other, "Climb arrow", "Up color", "Color of the arrow while you climb.", "", "", "Trend"},
    {"TrendPullColor", Other, "Climb arrow", "PULL UP color", "Color of the words PULL UP.", "", "", "Trend"},
    {"TrendStallColor", Other, "Climb arrow", "STALL color", "Color of the word STALL.", "", "", "Trend"},
    {"BoatUnits", Other, "Boats", "Speed unit", "The unit your speed is shown in, on boats and jet skis.", "", "Same as cars|MPH|KM/H|Knots"},
};
constexpr bool covered() {
  if (size(meta) != N)
    return false;
  for (auto &s : schema) {
    int n = 0;
    for (auto &m : meta)
      n += string_view(m.name) == s.name;
    if (n != 1)
      return false;
  }
  return true;
}
static_assert(covered(), "every setting needs exactly one menu entry");

enum Kind { Toggle, Choice, Slider, Color, Key, FontPick };
Kind kindOf(const Meta &m) {
  int i = Config::index(m.name);
  string_view n = m.name;
  if (n == "MenuKey" || n == "ReloadKey" || n == "PreviewKey")
    return Key;
  if (color(i))
    return Color;
  if (n.size() >= 4 && n.substr(n.size() - 4) == "Font")
    return FontPick;
  if (*m.options)
    return Choice;
  return schema[i].lo == 0 && schema[i].hi == 1 && schema[i].step == 1 ? Toggle
                                                                       : Slider;
}
bool percent(const Meta &m) { return *m.unit == '%'; }
// The look a font setting ends up with; 0 on a text's own setting means Font.
int faceOf(int i, double v) {
  return schema[i].hi < faceCount ? int(v) : v ? int(v) - 1 : int(V(Font));
}
bool usable(const Meta &m) {
  if (looks.worn != Cars && sharedSetting(Config::index(m.name))) // those are with the cars, but for its own
    if (string_view(m.section) != craftNames[looks.worn] && !(looks.worn == Aircraft && string_view(m.section) == "Climb arrow"))
      return false;
  if (!*m.needs)
    return true;
  string_view n = m.needs;
  if (n == "FuelLow") // two that need more than a setting being on
    return V(FuelIcon) == 1;
  if (n == "Pattern")
    return V(Bar) && V(LineShape) >= FirstPattern;
  if (n == "GearAny")
    return V(GearNumber) || V(GearStick);
  if (n == "GearMany")
    return (V(GearNumber) || V(GearStick)) && V(GearColorBy) == 1;
  if (n == "GearOne")
    return V(GearNumber) && !V(GearColorBy);
  if (n == "StickOne")
    return V(GearStick) && !V(GearColorBy);
  if (n == "Pushed" || n == "Push")
    return V(Bar) && (V(LineShape) >= FirstPattern && (V(FlowBy) == 4 || n == "Push" && V(PatternGrow) == 4) || V(Streaks) && V(FlowBy) == 4);
  if (n == "Flow")
    return V(Bar) && (V(LineShape) >= FirstPattern || V(Streaks));
  if (n == "Equalizer")
    return V(Bar) && V(ColorMove) == ColorCycle;
  if (n == "Detached")
    return !V(UnitAttach);
  if (n == "Heard")
    return V(Bar) && V(ColorMove) == ColorCycle && V(EqualizerBy);
  if (n == "Wild")
    return V(Bar) && V(ColorMove) && V(ColorWild);
  if (n == "DialLabel")
    return V(FuelIcon) && V(FuelStyle) != FuelBar && V(FuelStyle) != FuelTriangle;
  if (n == "Named")
    return V(FuelIcon) && Canvas::named();
  if (n == "FuelHeight")
    return V(FuelIcon) && (V(FuelStyle) == 1 || V(FuelStyle) == 2);
  for (auto &other : meta)
    if (other.name == n && !usable(other))
      return false;
  int i = Config::index(m.needs);
  double v = cfg.v[i];
  return n == "Theme"       ? v == 6 // Custom
         : n == "LineShape" ? v >= 2 // the shapes with bumps
         : n == "SpeedFont" ? !faceOf(i, v)
                            : v != 0;
}
string keyName(int vk) {
  if (!vk)
    return L("None");
  char b[64]{};
  UINT scan = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC_EX);
  LONG l = LONG((scan & 0xff) << 16);
  if ((scan & 0xff00) || (vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT ||
      vk == VK_DELETE)
    l |= 1 << 24;
  if (!scan || !GetKeyNameTextA(l, b, sizeof b))
    sprintf_s(b, "Key %d", vk);
  return b;
}
string shown(const Meta &m, double v) {
  int i = Config::index(m.name);
  char b[64];
  switch (kindOf(m)) {
  case Toggle:
    return L(v ? "On" : "Off");
  case Key:
    return keyName(int(v));
  case Color:
    return value(i, v);
  case FontPick:
    return schema[i].hi < faceCount ? faces[int(v)].name : v ? faces[int(v) - 1].name : L("Same as all");
  case Choice: {
    if (string_view(m.name) == "Language" && (v != Chinese || han.hasFont())) // each in its own language
      return tongues[int(v)].name;
    string_view o = m.options;
    for (int n = int(v - schema[i].lo); n > 0; n--)
      o.remove_prefix(o.find('|') + 1);
    return L(string(o.substr(0, o.find('|'))));
  }
  default:
    if (percent(m))
      sprintf_s(b, "%.0f%%", v * 100);
    else
      sprintf_s(b, "%.6g%s", v, m.unit);
    return b;
  }
}

// ---- state ----------------------------------------------------------------
struct KeyPress {
  unsigned vk, mods;
};
mutex keyGate;
vector<KeyPress> keyQueue;
atomic<bool> menu{false}, releasing{false};
atomic<uint64_t> lastDraw{0}, closedAt{0};
int openSection[TabCount] = {-1, -1, -1, -1, -1, -1, -1, -1, -1}; // one at a time per tab
int openInner = -1; // and one inside of it
bool focusedOn(const char *section);
int tab = General, focusRow = 0, revealEnd = -1, picking = -1, binding = -1, dragging = -1;
int confirming = 0; // 1 reset tab, 2 reset all
double confirmUntil = 0, clockNow = 0, dirtyAt = 0, scroll = 0;
bool preview = true; // the speedometer shows while the menu is open
bool dirty = false, wantReload = false, revealFocus = true;
string typed;
double hsv[3]{};
struct Anim {
  double open = 0, focus = 0, tab = 0, knob[N]{};
} anim;

void key(void *, uint32_t vk, int32_t down, uint32_t mods) {
  if (!down)
    return;
  bool arrows = vk >= VK_LEFT && vk <= VK_DOWN;
  if ((mods & VISE_KEY_MOD_REPEAT) && !(arrows || vk == VK_BACK))
    return;
  lock_guard<mutex> lock(keyGate);
  if (keyQueue.size() < 32)
    keyQueue.push_back({vk, mods});
}

// ---- edits ----------------------------------------------------------------
void touch() {
  dirty = true;
  dirtyAt = clockNow;
}
void assign(int i, double x) {
  auto &a = schema[i];
  if (!isfinite(x))
    return;
  x = clamp(x, a.lo, a.hi);
  if (!color(i))
    x = clamp(a.initial + round((x - a.initial) / a.step) * a.step, a.lo, a.hi);
  if (x == cfg.v[i])
    return;
  cfg.v[i] = x;
  touch();
}
// What the list shows: loose settings, then sections, the open one with its rows.
struct Row {
  const Meta *m; // the section's first setting for a header
  bool header;
  int section; // index within meta of the section's first setting, -1 for none
  int inner = -1; // the same of the section inside of that
  bool open() const { return inner >= 0 ? openInner == inner : openSection[m->tab] == section; }
  const char *name() const { return inner >= 0 ? m->inner : m->section; }
  bool holds(const Meta &o) const { // is it in here?
    return o.tab == m->tab && string_view(o.section) == m->section && (inner < 0 || string_view(o.inner) == m->inner);
  }
};
vector<Row> rowsOf(int t) {
  vector<Row> r;
  int section = -1, inner = -1;
  for (int i = 0; i < int(size(meta)); i++) {
    auto &m = meta[i];
    if (m.tab != t || !usable(m))
      continue;
    if (!*m.section)
      section = -1;
    else if (section < 0 || string_view(meta[section].section) != m.section) {
      section = i;
      r.push_back({&m, true, i});
    }
    if (section >= 0 && openSection[t] != section)
      continue;
    if (!*m.inner)
      inner = -1;
    else if (inner < 0 || string_view(meta[inner].inner) != m.inner)
      r.push_back({&m, true, section, inner = i});
    if (inner < 0 || openInner == inner)
      r.push_back({&m, false, section, inner});
  }
  return r;
}
// What a closed section of the tab Position says: the place chosen, and if it was moved.
string placed(const Row &row) {
  if (row.m->tab != Position)
    return "";
  bool moved = false;
  for (auto &m : meta)
    moved |= row.holds(m) && usable(m) && !*m.options && string_view(m.name) != "UnitAttach" && cfg.v[Config::index(m.name)] != usual(Config::index(m.name));
  const string place = string_view(row.m->name) == "UnitAttach" ? V(UnitAttach) ? L("Attached") : ""
                       : *row.m->options ? shown(*row.m, cfg.v[Config::index(row.m->name)]) : "";
  return place.empty() ? L(moved ? "Moved" : "Not moved") : moved ? L("%s, moved", {place}) : place;
}
// Is a setting of this section selected, so that it should be shown?
bool focusedOn(const char *section) {
  auto rows = rowsOf(tab);
  return focusRow < int(rows.size()) && string_view(rows[focusRow].m->section) == section;
}
void toggleSection(int section, int inner = -1) {
  if (inner >= 0)
    openInner = openInner == inner ? -1 : inner;
  else
    openSection[tab] = openSection[tab] == section ? -1 : section, openInner = -1;
  auto rows = rowsOf(tab);
  for (int r = 0; r < int(rows.size()); r++) {
    if (rows[r].header && rows[r].section == section && rows[r].inner == inner)
      focusRow = r;
    if (rows[r].section == section && (inner < 0 || rows[r].inner == inner))
      revealEnd = r; // bring the whole section into view
  }
  revealFocus = true;
}
// Lists the fonts, or edits a color, in place of the settings.
bool fontPage() { return picking >= 0 && !color(picking); }
int pageRows() { return fontPage() ? int(schema[picking].hi) + 1 : 4; }
int hsvToRgb(const double *c) {
  auto f = [&](double n) {
    double k = fmod(n + c[0] / 60, 6);
    return int(round(255 * (c[2] - c[2] * c[1] * max(0., min({k, 4 - k, 1.})))));
  };
  return f(5) << 16 | f(3) << 8 | f(1);
}
void rgbToHsv(int c, double *out) {
  double r = (c >> 16) / 255., g = (c >> 8 & 255) / 255., b = (c & 255) / 255.;
  double hi = max({r, g, b}), d = hi - min({r, g, b});
  if (d > 0) // keep the old hue for greys, so the slider does not jump
    out[0] = 60 * (hi == r   ? fmod((g - b) / d + 6, 6)
                   : hi == g ? (b - r) / d + 2
                             : (r - g) / d + 4);
  out[1] = hi > 0 ? d / hi : 0;
  out[2] = hi;
}
constexpr int swatches[] = {0xf4f4f5, 0x888888, 0xff4d5e, 0xff7f3e, 0xffc24b,
                            0xe6ff69, 0x3ddc97, 0x69dce1, 0x6cb8ff, 0xb79cff,
                            0xc5a2c9, 0xff69b4};
int nextLook(int by) { // the one after this, or before; round and round
  int n = looks.worn;
  do
    n = (n + by + Crafts) % Crafts;
  while (!ownLook(n));
  return n;
}
void setTab(int t) {
  if (t < 0 || t >= TabCount) // past the end come the settings of the next look
    wear(nextLook(t < 0 ? -1 : 1));
  tab = (t + TabCount) % TabCount;
  focusRow = 0;
  revealEnd = -1;
  scroll = 0;
  picking = binding = dragging = -1;
  typed.clear();
  confirming = 0;
  motion = {};
}
void pick(int i) {
  picking = i;
  focusRow = color(i) ? 0 : int(cfg.v[i]);
  typed.clear();
  if (!color(i))
    return;
  hsv[0] = 0;
  rgbToHsv(int(cfg.v[i]), hsv);
  typed.clear();
}
void unpick() {
  auto rows = rowsOf(tab);
  for (int r = 0; r < int(rows.size()); r++)
    if (!rows[r].header && Config::index(rows[r].m->name) == picking)
      focusRow = r;
  picking = -1;
  typed.clear();
  revealFocus = true;
}
void adjust(const Meta &m, int dir, double mult = 1) {
  int i = Config::index(m.name);
  auto &a = schema[i];
  if (!usable(m))
    return;
  switch (kindOf(m)) {
  case Toggle:
    assign(i, !cfg.v[i]);
    for (int c : {Aircraft, Boats}) // a copy of what the cars have now
      if (string_view(m.name) == (c == Aircraft ? "AirOwn" : "BoatOwn") && cfg.v[i] && !looks.made[c])
        looks.set[c] = cfg, looks.made[c] = true;
    if (string_view(m.name) == "Backing" && cfg.v[i]) { // on: its settings come up
      const int row = focusRow;
      for (auto &r : rowsOf(tab))
        if (r.header && !r.open() && string_view(r.m->needs) == m.name) {
          toggleSection(r.section);
          break;
        }
      focusRow = row;
    }
    break;
  case FontPick:
  case Choice: {
    double n = a.hi - a.lo + 1;
    assign(i, a.lo + fmod(cfg.v[i] - a.lo + dir + n, n));
    break;
  }
  case Slider:
    assign(i, cfg.v[i] + dir * a.step * mult);
    break;
  case Color:
    if (dir > 0)
      pick(i);
    break;
  case Key:
    binding = i;
    break;
  }
}
void adjustColor(int row, int dir, double mult) {
  if (row == 0)
    hsv[0] = clamp(hsv[0] + dir * 3 * mult, 0., 359.);
  else if (row < 3)
    hsv[row] = sat(hsv[row] + dir * .01 * mult);
  else {
    int n = int(size(swatches)), at = dir > 0 ? -1 : 0;
    for (int j = 0; j < n; j++)
      if (swatches[j] == int(cfg.v[picking]))
        at = j;
    assign(picking, swatches[(at + dir + n) % n]);
    rgbToHsv(int(cfg.v[picking]), hsv);
    return;
  }
  assign(picking, hsvToRgb(hsv));
}
void reset(int scope) { // 1 this tab, 2 everything
  if (confirming != scope || clockNow > confirmUntil) {
    confirming = scope;
    confirmUntil = clockNow + 3;
    return;
  }
  confirming = 0;
  for (auto &m : meta)
    if ((scope == 2 || m.tab == tab) && (looks.worn == Cars || !sharedSetting(Config::index(m.name)) || usable(m))) {
      int i = Config::index(m.name);
      if (string_view(m.name) != "Language") // or the menu could not be read any more
        assign(i, usual(i));
    }
  if (scope == 2 && looks.worn == Cars) // really everything
    looks.made[Aircraft] = looks.made[Boats] = false, touch();
}
void openMenu(bool open) {
  if (menu == open)
    return;
  if (!open) {
    closedAt = GetTickCount64();
    releasing = true;
    if (dirty)
      dirtyAt = -1e9; // save now
  }
  menu = open;
  preview = true;
  picking = binding = dragging = -1;
  confirming = 0;
  typed.clear();
  motion = {};
  revealFocus = true;
}
void commitTyped() {
  if (typed.empty() || picking >= 0)
    return;
  auto rows = rowsOf(tab);
  if (focusRow >= int(rows.size()) || rows[focusRow].header)
    return typed.clear();
  auto &m = *rows[focusRow].m;
  char *end = nullptr;
  double x = strtod(typed.c_str(), &end);
  if (!*end && end != typed.c_str())
    assign(Config::index(m.name), percent(m) ? x / 100 : x);
  typed.clear();
}
void press(KeyPress p) {
  unsigned k = p.vk;
  if (binding >= 0) {
    int i = binding;
    const bool shows = string_view(schema[i].name) == "PreviewKey", clears = shows || string_view(schema[i].name) == "ReloadKey";
    bool taken = false;
    for (const char *n : {"MenuKey", "ReloadKey", "PreviewKey"})
      taken = taken || Config::index(n) != i && k == cfg.v[Config::index(n)];
    // It only counts in the menu, so a letter will do, but for those that do something there.
    const bool letter = shows && k > 'F' && k <= 'Z' && k != 'Q' && k != 'R';
    bool reserved = k < 8 || k == VK_RETURN || k == VK_TAB || k == VK_BACK ||
                    k == VK_SPACE || k == VK_F10 || (k >= VK_PRIOR && k <= VK_DOWN) ||
                    (k >= VK_SHIFT && k <= VK_MENU) || (k >= '0' && k <= 'Z' && !letter);
    if (k == VK_ESCAPE)
      binding = -1;
    else if (k == VK_DELETE) {
      if (clears)
        assign(i, 0);
      binding = -1;
    } else if (reserved || taken)
      status = taken ? "Already in use" : "That key is reserved";
    else {
      assign(i, k);
      status = "";
      binding = -1;
    }
    return;
  }
  if (k == V(MenuKey)) {
    commitTyped();
    openMenu(!menu);
    return;
  }
  if (V(ReloadKey) && k == V(ReloadKey)) {
    wantReload = true;
    return;
  }
  if (!menu)
    return;
  if (V(PreviewKey) && k == V(PreviewKey)) {
    preview = !preview;
    return;
  }

  static int held = 0;
  held = (p.mods & VISE_KEY_MOD_REPEAT) ? held + 1 : 0;
  double mult = (p.mods & VISE_KEY_MOD_SHIFT) ? 10 : held > 40 ? 10 : held > 15 ? 4 : 1;
  auto rows = rowsOf(tab);
  int count = picking >= 0 ? pageRows() : int(rows.size());
  if (picking < 0)
    focusRow = min(focusRow, count - 1);
  const Row &row = rows[picking >= 0 ? 0 : focusRow];
  const Meta &m = *row.m;
  const bool header = picking < 0 && row.header;
  bool digit = (k >= '0' && k <= '9') || (k >= VK_NUMPAD0 && k <= VK_NUMPAD9);
  char ch = digit ? char(k >= VK_NUMPAD0 ? k - VK_NUMPAD0 + '0' : k) : 0;

  if (picking >= 0) {
    if (!fontPage() && (ch || (k >= 'A' && k <= 'F'))) {
      typed += ch ? ch : char(k);
      if (typed.size() == 6) {
        assign(picking, strtol(typed.c_str(), nullptr, 16));
        rgbToHsv(int(cfg.v[picking]), hsv);
        typed.clear();
      }
      return;
    }
  } else if (!header && kindOf(m) == Slider) {
    if (k == VK_OEM_PERIOD || k == VK_DECIMAL)
      ch = '.';
    if (k == VK_OEM_MINUS || k == VK_SUBTRACT)
      ch = '-';
    if (ch) {
      if (typed.size() < 8)
        typed += ch;
      return;
    }
  }
  if (!typed.empty() && k == VK_BACK) {
    typed.pop_back();
    return;
  }
  if (!typed.empty() && k == VK_ESCAPE) {
    typed.clear();
    return;
  }
  bool had = !typed.empty();
  commitTyped();
  if (had && k == VK_RETURN) {
    typed.clear();
    return;
  }
  typed.clear();

  switch (k) {
  case VK_ESCAPE:
  case VK_BACK:
    if (picking >= 0)
      unpick();
    else
      openMenu(false);
    break;
  case VK_UP:
  case VK_DOWN:
    focusRow = (focusRow + count + (k == VK_UP ? -1 : 1)) % count;
    revealFocus = true;
    if (fontPage()) // try it on right away
      assign(picking, focusRow);
    break;
  case VK_LEFT:
  case VK_RIGHT:
    if (fontPage())
      break;
    if (header) {
      if (row.open() == (k == VK_LEFT))
        toggleSection(row.section, row.inner);
    } else if (picking >= 0)
      adjustColor(focusRow, k == VK_LEFT ? -1 : 1, mult);
    else if (kindOf(m) != Key)
      adjust(m, k == VK_LEFT ? -1 : 1, mult);
    break;
  case VK_RETURN:
  case VK_SPACE:
    if (picking >= 0)
      unpick();
    else if (header)
      toggleSection(row.section, row.inner);
    else if (kindOf(m) == FontPick)
      pick(Config::index(m.name));
    else if (kindOf(m) != Slider)
      adjust(m, 1);
    break;
  case VK_DELETE:
    if (picking >= 0) {
      assign(picking, usual(picking));
      if (fontPage())
        focusRow = int(cfg.v[picking]);
      else
        rgbToHsv(int(cfg.v[picking]), hsv);
    } else if (!header)
      assign(Config::index(m.name), usual(Config::index(m.name)));
    break;
  case VK_TAB:
    setTab(tab + ((p.mods & VISE_KEY_MOD_SHIFT) ? -1 : 1));
    break;
  case 'Q':
  case VK_PRIOR:
    setTab(tab - 1);
    break;
  case 'E':
  case VK_NEXT:
    setTab(tab + 1);
    break;
  case 'R':
    reset(1);
    break;
  case VK_HOME:
    reset(2);
    break;
  }
}

// ---- background load / save -------------------------------------------------
#include "pad.hpp"
// Keeps menu keys and clicks away from the game. blockGameInput is ViceHook's
// per-tick block (1 keyboard, 2 pad D-pad/A/B, 4 mouse buttons and wheel over the
// window); it lapses by itself, and is optional. The script switches off the other
// pad actions while this says the menu is open.
void blockTick(void *, double) {
  if (V(GearNumber) || V(GearStick))
    gearbox::tick(gameBase);
  auto now = GetTickCount64();
  bool hold = menu && now - lastDraw < 500;
  if (!hold && releasing) {
    // Wait for the closing key to come up, or Esc would open the pause menu.
    auto age = now - closedAt;
    hold = age < 200 || (age < 1500 && ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) || pad::heldNow));
    if (!hold)
      releasing = false;
  }
  static bool told = false;
  static uint64_t toldAt = 0;
  if (api.emit_event && (hold != told || (hold && now - toldAt > 200))) {
    told = hold;
    toldAt = now;
    api.emit_event(api.ctx, view("speedometer.v1.menu"), view(hold ? "1" : "0"), 0);
  }
  if (!hold)
    return;
  if (auto module = GetModuleHandleW(L"ViceHook.dll"))
    if (auto block = (void(__cdecl *)(unsigned))GetProcAddress(module,
                                                               "blockGameInput"))
      block(1 | (pad::family ? 2 : 0) | 4);
}

void pump() {
  if (job.valid() && job.wait_for(chrono::seconds(0)) == future_status::ready) {
    try {
      auto doc = job.get();
      if (doc.ok && loading) {
        apply(doc);
        dirty = false;
      }
      status = doc.ok ? (loading ? "Reloaded" : "Saved") : "Could not access INI";
    } catch (...) {
      status = "Could not access INI";
    }
  }
  if (V(MenuKey) == V(ReloadKey))
    V(ReloadKey) = 0;
  if (job.valid())
    return;
  if (wantReload) {
    wantReload = dirty = false;
    typed.clear();
    disk(true);
  } else if (dirty && dragging < 0 && clockNow - dirtyAt > .5) {
    dirty = false;
    disk(false);
  }
}

// ---- drawing ----------------------------------------------------------------
// LarpMoreBetter's in-game palette (larp-ui theme.rs).
namespace ink {
constexpr int voidc = 0x07060b, base = 0x0d0b14, hover = 0x262136,
              primary = 0xf7f2ee, secondary = 0xbdb4c8, tertiary = 0x958ca3,
              disabled = 0x6a6377, hairline = 0x2e2840, strong = 0x4a4160,
              control = 0x756b8c, focus = 0x5eeaf4, sunset = 0xffa27a,
              coral = 0xff7f8e, magenta = 0xff5fa2, cyan = 0x4fe3f0,
              ok = 0x3ddc97, info = 0x6cb8ff, warn = 0xffc24b;
}
struct Mouse {
  double x = -1, y = -1, wheel = 0;
  bool live = false, down = false, click = false;
};
struct Panel {
  const vise_draw_api_v1 *d;
  double ox, oy, u, alpha;
  Mouse mouse;
  bool rich, clipped = false;
  double clipTop = 0, clipEnd = 0;

  void rect(double x, double y, double w, double h, Tint c, double a = 1,
            double r = 0) {
    if (w > 0 && h > 0)
      d->draw_rect(d->ctx, ox + x * u, oy + y * u, w * u, h * u, c.r, c.g, c.b,
                   a * alpha, min({r, w / 2, h / 2}) * u);
  }
  void border(double x, double y, double w, double h, Tint c, double a = 1,
              double r = 0, double t = 1) {
    d->draw_rect_outline(d->ctx, ox + x * u, oy + y * u, w * u, h * u, c.r, c.g,
                         c.b, a * alpha, min({r, w / 2, h / 2}) * u,
                         max(1., t * u));
  }
  void line(double x, double y, double X, double Y, Tint c, double t) {
    d->draw_line(d->ctx, ox + x * u, oy + y * u, ox + X * u, oy + Y * u, c.r,
                 c.g, c.b, alpha, t * u);
  }
  void gradient(double x, double y, double w, double h, Tint a, Tint b,
                double opacity = 1) {
    if (rich)
      d->draw_rect_gradient(d->ctx, ox + x * u, oy + y * u, w * u, h * u, a.r,
                            a.g, a.b, alpha * opacity, b.r, b.g, b.b,
                            alpha * opacity, VISE_GRADIENT_HORIZONTAL);
    else
      rect(x, y, w, h, mix(a, b, .5), opacity);
  }
  // Pill filled with the sunset accent, blended left to right.
  void sunset(double x, double y, double w, double h) {
    rect(x, y, h, h, ink::sunset, 1, h);
    rect(x + w - h, y, h, h, ink::magenta, 1, h);
    double half = (w - h) / 2;
    gradient(x + h / 2, y, half, h, ink::sunset, ink::coral);
    gradient(x + h / 2 + half, y, half, h, ink::coral, ink::magenta);
  }
  bool px() {
    return d->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void *) &&
           d->draw_text_px && d->measure_text_px;
  }
  double width(const string &s, double size, int weight = 1) {
    if (Han::in(s))
      return han.width(s, size * u, weight) / u;
    float w = 0, h = 0;
    if (px())
      d->measure_text_px(d->ctx, {s.data(), s.size()}, size * u, weight, &w, &h);
    else
      d->measure_text(d->ctx, {s.data(), s.size()}, size * u / 16, &w, &h);
    return w / u;
  }
  // Vertically centred on cy.
  void text(double x, double cy, const string &s, double size, Tint c,
            int weight = 1, int align = 0) {
    if (Han::in(s))
      return han.text(ox + x * u, oy + cy * u, s, size * u, c, weight, align, alpha, clipped ? oy + clipTop * u : -1e6, clipped ? oy + clipEnd * u : 1e6);
    double top = oy + (cy - size * .5) * u;
    if (px())
      d->draw_text_px(d->ctx, ox + x * u, top, {s.data(), s.size()}, size * u,
                      weight, c.r, c.g, c.b, alpha, align);
    else
      d->draw_text(d->ctx, ox + x * u, top, {s.data(), s.size()}, size * u / 16,
                   c.r, c.g, c.b, alpha, align);
  }
  void wrap(double x, double y, double w, const string &s, double size, Tint c,
            int lines) {
    if (Han::in(s)) { // anywhere between letters, but no sign that ends something at the start
      const wstring all = widen(s);
      auto narrow = [](const wstring &w) {
        string out(w.size() * 3, 0);
        out.resize(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), out.data(), int(out.size()), nullptr, nullptr));
        return out;
      };
      auto latin = [](wchar_t c) { return c < 0x2000 && c != ' '; };
      wstring row;
      for (size_t i = 0; i < all.size();) {
        size_t n = 1;
        while (i + n < all.size() && (latin(all[i + n - 1]) && latin(all[i + n]) || wcschr(L"，。、：；）”%", all[i + n])))
          n++;
        const wstring word = all.substr(i, n);
        if (!row.empty() && lines > 1 && width(narrow(row + word), size, 0) > w) {
          text(x, y, narrow(row), size, c, 0);
          y += size * 1.35, lines--, row.clear();
        }
        if (!row.empty() || word != L" ")
          row += word;
        i += n;
      }
      return text(x, y, narrow(row), size, c, 0);
    }
    istringstream in(s);
    string word, row;
    while (in >> word) {
      if (!row.empty() && width(row + " " + word, size, 0) > w && lines > 1) {
        text(x, y, row, size, c, 0);
        y += size * 1.35;
        lines--;
        row = word;
      } else
        row += (row.empty() ? "" : " ") + word;
    }
    text(x, y, row, size, c, 0);
  }
  // Text in one of the HUD's own fonts. align 2: x is the right edge.
  void styled(double x, double cy, const string &s, int face, double cap, Tint c, int align = 0) {
    wstring w = widen(s);
    int f = face ? faceFor(face, w) : 0;
    if (f) {
      type.begin(Type::Menu), type.full = alpha;
      double left = x - (align == 2 ? type.width(f, w, cap) : 0);
      if (type.draw(d, f, w, cap * u, 0, faces[f].lean, ox + left * u, oy + (cy + cap / 2) * u, c,
                    int(V(GlowColor)), alpha, false, u))
        return;
    }
    text(x, cy, s, cap * 1.45, c, 0, align);
  }
  double styledWidth(const string &s, int face, double cap) {
    wstring w = widen(s);
    int f = face ? faceFor(face, w) : 0;
    return f ? type.width(f, w, cap) : width(s, cap * 1.45, 0);
  }
  bool over(double x, double y, double w, double h) {
    return mouse.live && mouse.x >= x && mouse.x < x + w && mouse.y >= y &&
           mouse.y < y + h &&
           (!clipped || (mouse.y >= clipTop && mouse.y < clipEnd));
  }
  bool clicked(double x, double y, double w, double h) {
    return mouse.click && over(x, y, w, h);
  }
  void arrow(double x, double cy, int dir, Tint c) {
    line(x - dir * 3, cy - 6, x + dir * 3, cy, c, 2);
    line(x + dir * 3, cy, x - dir * 3, cy + 6, c, 2);
  }
  bool button(double x, double y, double w, const string &s, bool hot) {
    bool on = over(x, y, w, 36);
    rect(x, y, w, 36, on ? ink::hover : ink::base, .85, 18);
    border(x, y, w, 36, hot ? ink::warn : ink::strong, 1, 18);
    text(x + w / 2, y + 18, s, 15 * min(1., (w - 24) / width(s, 15)), hot ? ink::warn : ink::primary, 1, 1);
    return clicked(x, y, w, 36);
  }
  double keycap(double x, double cy, const string &name, const char *text0) {
    const string s = L(name);
    const char *what = L(text0);
    double w = max(24., width(s, 13) + 14);
    rect(x, cy - 12, w, 24, ink::hover, 1, 6);
    border(x, cy - 12, w, 24, ink::strong, 1, 6);
    text(x + w / 2, cy, s, 13, ink::primary, 1, 1);
    text(x + w + 7, cy, what, 14, ink::secondary, 0);
    return x + w + 7 + width(what, 14, 0) + 16;
  }
};

constexpr double SheetW = 600, Pad = 36, RowH = 54, RowsTop = 176, TrackW = 150, Apart = 24;
// Where a row stands. The language has some room above it, for the line that sets it apart.
bool apart(const vector<Row> &rows, int r) { return r > 0 && r < int(rows.size()) && !rows[r].header && string_view(rows[r].m->name) == "Language"; }
double rowAt(const vector<Row> &rows, int r) { return r * RowH + (apart(rows, r) ? Apart : 0); }
double ease(double from, double to, double dt, double rate) {
  double x = to + (from - to) * exp(-dt * rate);
  return abs(x - to) < 1e-3 ? to : x;
}
// Slider track; returns the dragged fraction, or -1.
double track(Panel &p, double x, double cy, double w, double f, int id) {
  if (p.clicked(x - 10, cy - 18, w + 20, 36))
    dragging = id;
  p.rect(x + w * f - 9, cy - 9, 18, 18, ink::primary, 1, 9);
  return dragging == id && p.mouse.down ? sat((p.mouse.x - x) / w) : -1;
}
void focusFrame(Panel &p, double y) {
  p.rect(Pad - 16, y, SheetW - 2 * Pad + 32, RowH - 6, ink::focus, .10, 14);
  p.border(Pad - 16, y, SheetW - 2 * Pad + 32, RowH - 6, ink::focus, 1, 14, 2);
}
void swatch(Panel &p, double x, double cy, double s, int c, bool on) {
  p.rect(x, cy - s / 2, s, s, c, 1, 7);
  p.border(x, cy - s / 2, s, s, on ? ink::focus : ink::control, 1, 7, on ? 2 : 1);
}
void colorRows(Panel &p, double view) {
  const char *names[] = {"Hue", "Saturation", "Brightness", "Presets"};
  double right = SheetW - Pad;
  focusFrame(p, RowsTop + anim.focus);
  for (int r = 0; r < 4; r++) {
    double y = RowsTop + r * RowH, cy = y + (RowH - 6) / 2;
    if (p.clicked(Pad - 16, y, SheetW - 2 * Pad + 32, RowH - 6))
      focusRow = r;
    p.text(Pad, cy, L(names[r]), 17, ink::primary);
    if (r == 3) {
      int n = int(size(swatches));
      for (int j = 0; j < n; j++) {
        double x = right - (n - j) * 30 + 6;
        swatch(p, x, cy, 24, swatches[j], swatches[j] == int(cfg.v[picking]));
        if (p.clicked(x - 3, cy - 15, 30, 30)) {
          assign(picking, swatches[j]);
          rgbToHsv(swatches[j], hsv);
        }
      }
      continue;
    }
    double w = 260, x = right - 64 - w;
    for (int j = 0; j < 6; j++) {
      double a[] = {hsv[0], hsv[1], hsv[2]}, b[] = {hsv[0], hsv[1], hsv[2]};
      double full = r ? 1 : 360;
      a[r] = full * j / 6;
      b[r] = full * (j + 1) / 6;
      if (!r)
        a[1] = b[1] = a[2] = b[2] = 1;
      p.gradient(x + w * j / 6, cy - 4, w / 6, 8, hsvToRgb(a), hsvToRgb(b));
    }
    double at = track(p, x, cy, w, r ? hsv[r] : hsv[0] / 360, 1000 + r);
    if (at >= 0) {
      hsv[r] = r ? at : min(359., at * 360);
      assign(picking, hsvToRgb(hsv));
    }
    char b[16];
    sprintf_s(b, r ? "%.0f%%" : "%.0f", r ? hsv[r] * 100 : hsv[0]);
    p.text(right, cy, b, 17, ink::secondary, 1, 2);
  }
  double y = RowsTop + 4 * RowH + 12;
  if (y + 90 < RowsTop + view) {
    p.rect(Pad, y, 90, 90, int(cfg.v[picking]), 1, 14);
    p.border(Pad, y, 90, 90, ink::strong, 1, 14);
    p.text(Pad + 110, y + 28, typed.empty() ? value(picking, cfg.v[picking]) : "#" + typed + "_",
           28, ink::primary);
    p.text(Pad + 110, y + 62, L("Type six hex digits to set an exact color"), 15,
           ink::secondary, 0);
  }
}
// All the looks under one another, each drawn as itself.
void fontRows(Panel &p) {
  double right = SheetW - Pad;
  string_view n = schema[picking].name;
  const string sample = n == "UnitFont"   ? W(unitName())
                        : n == "RpmFont"  ? "6800 " + W("RPM")
                        : n == "InfoFont" ? "Ocean Drive"
                        : n == "Font"     ? (W("MPH") == "MPH" ? "128 mph" : "128 " + W("MPH"))
                                          : "128";
  focusFrame(p, RowsTop + anim.focus);
  for (int r = 0; r < pageRows(); r++) {
    double y = RowsTop + r * RowH, cy = y + (RowH - 6) / 2, left = Pad - 16, wide = SheetW - 2 * Pad + 32;
    bool focused = r == focusRow, hover = p.over(left, y, wide, RowH - 6);
    if (hover && !focused)
      p.rect(left, y, wide, RowH - 6, ink::hover, .7, 14);
    else if (!focused)
      p.rect(Pad, y + RowH - 4, SheetW - 2 * Pad, 1, ink::hairline, .7);
    if (p.clicked(left, y, wide, RowH - 6)) {
      focusRow = r;
      assign(picking, r);
    }
    bool inherit = schema[picking].hi >= faceCount && !r;
    int face = faceOf(picking, r);
    p.text(Pad, cy, inherit ? L("Same as all") : faces[face].name, 17, focused ? ink::primary : ink::secondary);
    if (inherit)
      p.text(Pad + p.width(L("Same as all"), 17) + 12, cy, faces[face].name, 14, ink::tertiary, 0);
    p.styled(right, cy, sample, face, 19, ink::primary, 2);
  }
  type.show(p.d, Type::Menu);
}
string upper(string s) {
  wstring w = widen(s);
  CharUpperW(w.data()); // accents too
  s.resize(w.size() * 3);
  s.resize(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr));
  return s;
}
// A section: its name and, while closed, what is in it.
void headerRow(Panel &p, const Row &row, int r, double y) {
  const double inset = row.inner >= 0 ? 14 : 0;
  double cy = y + (RowH - 6) / 2, right = SheetW - Pad, left = Pad - 16 + inset, wide = SheetW - 2 * Pad + 32 - inset;
  bool open = row.open(), focused = r == focusRow, hover = p.over(left, y, wide, RowH - 6);
  if (!focused)
    p.rect(left, y, wide, RowH - 6, hover || open ? ink::hover : ink::base, .8, 14);
  if (p.clicked(left, y, wide, RowH - 6)) {
    commitTyped();
    toggleSection(row.section, row.inner);
    return;
  }
  if (inset) // belongs to the header above
    p.rect(Pad, cy - RowH / 2, 2, RowH, ink::cyan, .55);
  p.text(Pad + inset, cy, L(row.name()), 17, ink::primary);
  double x = right - 6; // a chevron, down when open
  if (open) {
    p.line(x - 6, cy - 3, x, cy + 3, ink::cyan, 2);
    p.line(x, cy + 3, x + 6, cy - 3, ink::cyan, 2);
    return;
  }
  p.arrow(x, cy, 1, ink::secondary);
  x = right - 24;
  if (inset) { // how many of them are on
    int on = 0, all = 0;
    for (auto &m : meta)
      if (row.holds(m))
        all++, on += cfg.v[Config::index(m.name)] != 0;
    p.text(x, cy, on == all ? string(L("All")) : on ? L("%s of %s", {to_string(on), to_string(all)}) : string(L("None")), 15, on ? ink::secondary : ink::disabled, 0, 2);
    return;
  }
  if (const string place = placed(row); !place.empty()) {
    p.text(x, cy, place, 15, place == L("Not moved") ? ink::disabled : ink::secondary, 0, 2);
    return;
  }
  int first = Config::index(row.m->name);
  double v = cfg.v[first];
  Kind kind = kindOf(*row.m);
  bool off = kind == Toggle && !v || string_view(row.m->name) == "Info" && !v;
  if (!off)
    for (auto &m : meta) // its color
      if (m.tab == tab && string_view(m.section) == row.m->section && kindOf(m) == Color && usable(m)) {
        swatch(p, x - 18, cy, 18, int(cfg.v[Config::index(m.name)]), false);
        x -= 30;
        break;
      }
  const Meta *font = nullptr;
  for (auto &m : meta)
    if (m.tab == tab && string_view(m.section) == row.m->section && kindOf(m) == FontPick)
      font = &m;
  if (!off && font) {
    int i = Config::index(font->name), face = faceOf(i, cfg.v[i]);
    p.styled(x, cy, faces[face].name, face, 10.5, ink::secondary, 2);
    x -= p.styledWidth(faces[face].name, face, 10.5) + 14;
    if (kind == Choice)
      p.text(x, cy, shown(*row.m, v), 15, ink::tertiary, 0, 2);
  } else
    p.text(x, cy, shown(*row.m, v), 15, off ? ink::disabled : ink::secondary, 0, 2);
}
void settingRow(Panel &p, const Meta &m, int r, double y, double dt) {
  int i = Config::index(m.name);
  double cy = y + (RowH - 6) / 2, right = SheetW - Pad, v = cfg.v[i];
  double left = Pad - 16, wide = SheetW - 2 * Pad + 32;
  bool on = usable(m), focused = r == focusRow, hover = p.over(left, y, wide, RowH - 6);
  Kind kind = kindOf(m);
  if (hover && !focused)
    p.rect(left, y, wide, RowH - 6, ink::hover, .7, 14);
  else if (!focused)
    p.rect(Pad, y + RowH - 4, SheetW - 2 * Pad, 1, ink::hairline, .7);
  bool click = p.clicked(left, y, wide, RowH - 6);
  if (click) {
    if (r != focusRow) {
      commitTyped();
      typed.clear();
    }
    focusRow = r;
  }
  int c = !on ? ink::disabled : focused || hover ? ink::primary : ink::secondary;
  const string label = string_view(m.name) == "Language" && han.hasFont() ? "Language / 语言" : L(m.label);
  double lw = p.width(label, 17), inset = *m.inner ? 28 : *m.section ? 14 : 0;
  if (inset) { // belongs to the header above
    p.rect(Pad, cy - RowH / 2, 2, RowH, ink::cyan, .55);
    if (*m.inner)
      p.rect(Pad + 14, cy - RowH / 2, 2, RowH, ink::magenta, .55);
    lw += inset;
  }
  p.text(Pad + inset, cy, label, 17, on ? ink::primary : ink::disabled);
  if (on && v != usual(i)) // changed from default
    p.rect(Pad + lw + 9, cy - 3, 6, 6, ink::magenta, 1, 3);

  auto s = shown(m, v);
  auto knob = &anim.knob[i];
  switch (kind) {
  case Toggle: {
    *knob = ease(*knob, v, dt, 22);
    double x = right - 52;
    if (v && on)
      p.sunset(x, cy - 14, 52, 28);
    else {
      p.rect(x, cy - 14, 52, 28, ink::hover, 1, 14);
      p.border(x, cy - 14, 52, 28, on ? ink::control : ink::strong, 1, 14);
    }
    p.rect(x + 4 + 24 * *knob, cy - 10, 20, 20, c, 1, 10);
    if (click)
      adjust(m, 1);
    break;
  }
  case FontPick: { // in its own look; opens the list
    int face = faceOf(i, v);
    p.arrow(right - 6, cy, 1, ink::secondary);
    p.styled(right - 24, cy, faces[face].name, face, 12, c, 2);
    if (!v && schema[i].hi >= faceCount)
      p.text(right - 24 - p.styledWidth(faces[face].name, face, 12) - 14, cy, L("Same as all:"), 14,
             ink::tertiary, 0, 2);
    if (click)
      pick(i);
    break;
  }
  case Choice: {
    double w = p.width(s, 17), x = right - 24 - w - 18;
    p.arrow(right - 6, cy, 1, on ? ink::secondary : ink::disabled);
    p.text(right - 24, cy, s, 17, c, 1, 2);
    p.arrow(x, cy, -1, on ? ink::secondary : ink::disabled);
    if (click)
      adjust(m, p.mouse.x >= x - 16 && p.mouse.x < x + 12 ? -1 : 1);
    break;
  }
  case Slider: {
    auto &a = schema[i];
    bool typing = focused && !typed.empty();
    p.text(right, cy, typing ? typed + "_" : s, 17, typing ? ink::cyan : c, 1, 2);
    double x = right - 92 - TrackW, f = (v - a.lo) / (a.hi - a.lo),
           df = (usual(i) - a.lo) / (a.hi - a.lo);
    p.rect(x, cy - 3, TrackW, 6, ink::hover, 1, 3);
    p.rect(x, cy - 3, TrackW * f, 6, on ? ink::cyan : ink::strong, 1, 3);
    p.rect(x + TrackW * df - 1, cy - 9, 2, 18, ink::tertiary, on ? 1 : .4);
    if (on) {
      double at = track(p, x, cy, TrackW, f, i);
      if (at >= 0)
        assign(i, a.lo + at * (a.hi - a.lo));
    }
    break;
  }
  case Color:
    p.arrow(right - 6, cy, 1, on ? ink::secondary : ink::disabled);
    p.text(right - 24, cy, s, 17, c, 1, 2);
    swatch(p, right - 24 - p.width(s, 17) - 36, cy, 24, int(v), false);
    if (click)
      adjust(m, 1);
    break;
  case Key: {
    bool waiting = binding == i;
    if (waiting)
      s = L("Press a key...");
    double w = p.width(s, 15) + 24;
    p.rect(right - w, cy - 15, w, 30, ink::hover, 1, 8);
    p.border(right - w, cy - 15, w, 30, waiting ? ink::cyan : ink::control, 1, 8);
    p.text(right - w / 2, cy, s, 15, waiting ? ink::cyan : c, 1, 1);
    if (click)
      adjust(m, 1);
    break;
  }
  }
}

Mouse readMouse(const vise_draw_api_v1 *d, double ox, double oy, double u) {
  static bool held = false;
  static int wheel = 0;
  static bool wheelKnown = false;
  Mouse m;
  HWND window = GetForegroundWindow();
  DWORD pid = 0;
  GetWindowThreadProcessId(window, &pid);
  POINT pt;
  RECT rc, clip;
  // LarpMoreBetter pins the pointer to one pixel while it steers the camera.
  bool pinned = GetClipCursor(&clip) && clip.right - clip.left <= 2;
  bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
  if (pid == GetCurrentProcessId() && !pinned && GetCursorPos(&pt) &&
      ScreenToClient(window, &pt) && GetClientRect(window, &rc) && rc.right &&
      rc.bottom) {
    m.live = true;
    m.x = (pt.x * d->viewport_width / rc.right - ox) / u;
    m.y = (pt.y * d->viewport_height / rc.bottom - oy) / u;
    m.down = down;
    m.click = down && !held;
  }
  held = down;
  // Wheel total from ViceHook, when present.
  struct {
    uint32_t size = 24;
    float x = 0, y = 0;
    int32_t inside = 0;
    uint32_t buttons = 0;
    int32_t wheel = 0;
  } state;
  static_assert(sizeof state == 24);
  if (auto module = GetModuleHandleW(L"ViceHook.dll"))
    if (auto get = (int(__cdecl *)(void *))GetProcAddress(module, "getMouseState")) {
      get(&state);
      if (wheelKnown && m.live)
        m.wheel = (state.wheel - wheel) / 120.;
      wheel = state.wheel;
      wheelKnown = true;
    }
  return m;
}
Mouse (*mouseSource)(const vise_draw_api_v1 *, double, double, double) = readMouse;

string defaultIs(int i) { return L(looks.worn == Cars || sharedSetting(i) ? "Default: " : "Cars: "); }
// The line under LIVE or SAMPLE. Why there is no speedometer without the menu comes before
// "Saved", but not before trouble.
const char *noteFor(const char *source, bool online) {
  const char *why = online ? hiddenBy : source;
  return !preview ? "Preview hidden" : dirty ? "Saving..." : *why && (!*status || !strcmp(status, "Saved")) ? why : status;
}
void drawMenu(const vise_draw_api_v1 *d, double u, double dt, const char *source,
              bool online, bool driving) {
  anim.open = ease(anim.open, menu ? 1 : 0, dt, 16);
  if (anim.open <= 0) {
    han.close(d);
    return;
  }
  double W = d->viewport_width / u, H = d->viewport_height / u;
  // Sit opposite the speedometer, so every change stays visible.
  int corner = int(V(Anchor));
  bool leftSide = corner == 4 || corner % 2 == 1;
  double sheetH = H - 48, slide = (1 - anim.open) * (SheetW + 24);
  double sx = leftSide ? 24 - slide : W - 24 - SheetW + slide;
  Panel p{d, sx * u, 24 * u, u, min(1., anim.open * 1.6)};
  p.rich = d->size >= offsetof(vise_draw_api_v1, pop_clip_rect) + sizeof(void *) &&
           d->draw_rect_gradient && d->push_clip_rect && d->pop_clip_rect;
  tongue = V(Language) != Chinese || han.ready(d, p.rich) ? int(V(Language)) : English;
  if (V(Language) != Chinese)
    han.close(d);
  if (menu)
    p.mouse = mouseSource(d, p.ox, p.oy, u);
  if (!p.mouse.down)
    dragging = -1;
  static double mx = 0, my = 0;
  if (p.mouse.live && (p.mouse.click || p.mouse.wheel || abs(p.mouse.x - mx) + abs(p.mouse.y - my) > 6)) {
    mx = p.mouse.x;
    my = p.mouse.y;
    pad::hints = false;
  }
  const bool padded = pad::hints;
  if (binding >= 0 && p.mouse.click) {
    binding = -1;
    p.mouse.click = false;
  }

  p.rect(0, 0, SheetW, sheetH, ink::voidc, .90, 28);
  p.border(0, 0, SheetW, sheetH, ink::hairline, 1, 28);
  double right = SheetW - Pad;

  // Header
  string title = picking >= 0 ? "" : L(tabNames[tab]);
  string where = "GAUGEWORKS";
  if (picking >= 0)
    for (auto &m : meta)
      if (Config::index(m.name) == picking) {
        title = L(m.label);
        where = upper(L(*m.section ? m.section : tabNames[m.tab]));
      }
  p.text(Pad, 36, where, 13, ink::cyan);
  p.text(Pad, 64, title, 28, ink::primary);
  {
    const char *chip = L(!V(Enabled) ? "HUD OFF" : online ? "LIVE" : "SAMPLE");
    int c = !V(Enabled) ? ink::warn : online ? ink::ok : ink::info;
    double w = p.width(chip, 13) + 34;
    p.rect(right - w, 30, w, 28, ink::base, .85, 14);
    p.border(right - w, 30, w, 28, ink::hairline, 1, 14);
    p.rect(right - w + 12, 41, 6, 6, c, 1, 3);
    p.text(right - w + 24, 44, chip, 13, c);
    const char *note = L(noteFor(source, online));
    p.text(right, 74, note, 14, ink::tertiary, 0, 2);
  }

  // Whose settings these are, once aircraft or boats have their own.
  if (picking < 0 && (ownLook(Aircraft) || ownLook(Boats))) {
    double w = 0, x = 196;
    for (int c = 0; c < Crafts; c++)
      w += ownLook(c) ? p.width(L(craftNames[c]), 14) + 26 : 0;
    p.rect(x, 28, w, 32, ink::base, .85, 16);
    p.border(x, 28, w, 32, ink::hairline, 1, 16);
    for (int c = 0; c < Crafts; c++) {
      if (!ownLook(c))
        continue;
      const double wide = p.width(L(craftNames[c]), 14) + 26;
      const bool on = c == looks.worn;
      if (on)
        p.rect(x + 3, 31, wide - 6, 26, ink::hover, 1, 13);
      p.text(x + wide / 2, 44, L(craftNames[c]), 14, on ? ink::cyan : ink::secondary, 0, 1);
      if (p.clicked(x, 28, wide, 32) && !on) {
        wear(c);
        setTab(tab);
        break;
      }
      x += wide;
    }
  }

  // Tabs
  {
    double inner = SheetW - 2 * Pad, w = inner / TabCount, y = 98;
    p.rect(Pad, y, inner, 42, ink::base, .85, 21);
    anim.tab = ease(anim.tab, tab, dt, 20);
    double x = Pad + anim.tab * w;
    p.rect(x + 3, y + 3, w - 6, 36, ink::hover, 1, 18);
    p.gradient(x + w / 2 - 16, y + 35, 16, 3, ink::sunset, ink::coral);
    p.gradient(x + w / 2, y + 35, 16, 3, ink::coral, ink::magenta);
    for (int t = 0; t < TabCount; t++) {
      p.text(Pad + (t + .5) * w, y + 20, L(tabNames[t]), 14,
             t == tab ? ink::primary : ink::secondary,
             0, 1);
      if (p.clicked(Pad + t * w, y, w, 42))
        setTab(t);
    }
  }

  // Bottom stack: hints, buttons, description, sample notice
  double hintsY = sheetH - 30, buttonsY = sheetH - 104, cardY = buttonsY - 104;
  bool inert = tab == Effects || (tab == RpmBar || tab == Text) && !online && picking < 0;
  double end = cardY - 10;
  // The big effects are left out: say so, and why.
  const char *blocked = tab == Layout && picking < 0 && V(Backing) ? V(Beneath) ? "The background does not show with Draw under pop-ups on."
                          : backing.missing ? "No room for the background: other mods use all of VISE's pictures." : nullptr
                        : tab != RpmBar || picking >= 0 || !V(Bar) || !V(ColorMove) || !V(ColorWild) ? nullptr
                        : V(Beneath) ? "Big effects do not show with Draw under pop-ups on."
                        : show.missing ? "No room for the big effects: other mods use all of VISE's pictures." : nullptr;
  // Why the equalizer does not move with the radio, or not at all.
  radio::Levels levels;
  if (!blocked && tab == RpmBar && picking < 0 && V(Bar) && V(ColorMove) == ColorCycle && V(ColorWild) && V(EqualizerBy) && radio::tap::tried && !radio::hear(levels))
    blocked = !radio::tap::hooked ? "The Equalizer cannot hear the radio in this version of the game." : V(EqualizerBy) == 1 ? "The radio is off or silent, so the bars are flat." : "The radio is off or silent, so the bars follow the revs.";
  if (!blocked && tab == GearTab && picking < 0 && driving && !online && (V(GearNumber) || V(GearStick)))
    blocked = gearbox::ready ? "This vehicle has no gears to show, so this is a sample." : "The gear cannot be read in this version of the game.";
  if (picking < 0 && riding == Aircraft && altitudeShown() && tab == RpmBar)
    blocked = "Aircraft show their altitude instead: see Altitude in the tab Other.";
  if (picking < 0 && riding == Aircraft && tab == GearTab)
    blocked = "Aircraft have no gears.";
  // Asked for, but not possible: said in English, as the menu is.
  if (V(Language) == Chinese && tongue != Chinese && picking < 0)
    blocked = han.trouble == Han::NoFont ? "Windows has no font with Chinese letters, so the menu is in English."
              : han.trouble == Han::OldHost ? "Chinese needs a newer version of VISE, so the menu is in English."
                                            : "No room for Chinese: other mods use all of VISE's pictures.";
  inert = inert || blocked;

  if (inert)
    end -= 46;
  double view = end - RowsTop;

  auto rows = rowsOf(tab);
  if (picking < 0)
    focusRow = clamp(focusRow, 0, int(rows.size()) - 1);
  if (picking >= 0) {
    anim.focus = ease(anim.focus, focusRow * RowH, dt, 28);
    if (fontPage())
      fontRows(p);
    else
      colorRows(p, view);
  } else {
    double content = rowAt(rows, int(rows.size()) - 1) + RowH - 6, most = max(0., content - view);
    if (p.mouse.wheel) {
      scroll -= p.mouse.wheel * RowH * 2;
      revealFocus = false;
    }
    static int lastFocus = -1;
    if (lastFocus != focusRow && !p.mouse.click)
      revealFocus = true;
    static int lastOpen = -1, lastInner = -1;
    if (lastFocus != focusRow && lastOpen == openSection[tab] && lastInner == openInner)
      revealEnd = -1;
    lastOpen = openSection[tab], lastInner = openInner;
    lastFocus = focusRow;
    if (revealFocus)
      scroll = clamp(scroll, min(rowAt(rows, max(revealEnd, focusRow)) + RowH - view, focusRow * RowH), focusRow * RowH);
    scroll = clamp(scroll, 0., most);
    anim.focus = ease(anim.focus, rowAt(rows, focusRow), dt, 28);
    static double shift = 0;
    shift = ease(shift, scroll, dt, 24);
    p.clipped = true;
    p.clipTop = RowsTop - 3;
    p.clipEnd = end;
    if (p.rich)
      d->push_clip_rect(d->ctx, p.ox, p.oy + p.clipTop * u, SheetW * u,
                        (end - p.clipTop) * u);
    auto fits = [&](double y) {
      return p.rich ? y + RowH > p.clipTop && y < end
                    : y >= RowsTop - 1 && y + RowH - 6 <= end + 1;
    };
    if (fits(RowsTop + anim.focus - shift))
      focusFrame(p, RowsTop + anim.focus - shift);
    int before = tab, was = openSection[tab], within = openInner;
    for (int r = 0; r < int(rows.size()) && tab == before && openSection[tab] == was && openInner == within && picking < 0; r++) {
      double y = RowsTop + rowAt(rows, r) - shift;
      if (apart(rows, r) && y - Apart / 2 - 4 > p.clipTop && y - Apart / 2 < end)
        p.gradient(Pad - 16, y - Apart / 2 - 4, SheetW - 2 * Pad + 32, 2, ink::cyan, ink::magenta, .8);
      if (fits(y)) {
        if (rows[r].header)
          headerRow(p, rows[r], r, y);
        else
          settingRow(p, *rows[r].m, r, y, dt);
      }
    }
    type.show(d, Type::Menu); // while its rows are clipped
    if (p.rich)
      d->pop_clip_rect(d->ctx);
    p.clipped = false;
    if (most > 0) {
      double h = view * view / content;
      p.rect(SheetW - 12, RowsTop + (view - h) * shift / most, 4, h, ink::strong, 1, 2);
    }
  }

  if (inert) {
    double y = end + 6;
    p.rect(Pad - 12, y, SheetW - 2 * Pad + 24, 36, ink::warn, .10, 10);
    p.rect(Pad, y + 15, 6, 6, ink::warn, 1, 3);
    p.text(Pad + 16, y + 18, L(blocked ? blocked
           : tab == Effects ? "Sample sweep, so you can see the effects at work."
           : driving      ? "Sample shown: no engine RPM from this vehicle."
                          : "Sample shown. Live RPM appears while you drive."),
           15, ink::warn, 0);
  }

  // Description of the focused row
  {
    p.rect(Pad - 12, cardY, SheetW - 2 * Pad + 24, 92, ink::base, .85, 14);
    p.border(Pad - 12, cardY, SheetW - 2 * Pad + 24, 92, ink::hairline, 1, 14);
    string about, foot;
    if (fontPage()) {
      about = L("Up and Down try a font on right away.");
      foot = defaultIs(picking) + (schema[picking].hi < faceCount ? faces[int(usual(picking))].name : usual(picking) ? faces[int(usual(picking)) - 1].name : L("Same as all"));
    } else if (picking >= 0) {
      about = L("Left and Right fine-tune the slider. Hold %s for bigger steps.", {padded ? pad::name(pad::RT) : "Shift"});
      foot = defaultIs(picking) + value(picking, usual(picking));
    } else if (auto &row = rows[min(focusRow, int(rows.size()) - 1)]; row.header) {
      string_view last;
      for (auto &m : meta) // what is inside
        if (row.holds(m) && usable(m)) {
          const char *name = row.inner < 0 && *m.inner ? m.inner : m.label;
          if (name != last)
            about += (about.empty() ? "" : L(", ")) + string(L(name));
          last = name;
        }
      foot = L(row.open() ? "Open. Press again to close." : "Press to open.");
    } else {
      auto &m = *row.m;
      int i = Config::index(m.name);
      about = L(m.about);
      if (string_view(m.name) == "PadMenu")
        about += pad::family ? L(" Detected: %s.", {L(pad::familyName(pad::family))})
                             : string(L(" No controller detected."));
      foot = defaultIs(i) + shown(m, usual(i));
      if (kindOf(m) == Slider)
        foot += L("   |   Range: %s to %s", {shown(m, schema[i].lo), shown(m, schema[i].hi)}) +
                (padded ? L("   |   Hold %s for bigger steps", {pad::name(pad::RT)})
                        : string(L("   |   Type a number to set it")));
    }
    p.wrap(Pad + 4, cardY + 21, SheetW - 2 * Pad - 8, about, 15, ink::secondary, 2);
    p.text(Pad + 4, cardY + 73, foot, 13, ink::tertiary, 0);
  }

  // Buttons
  {
    if (confirming && clockNow > confirmUntil)
      confirming = 0;
    string combo = string(pad::name(pad::LT)) + "+";
    string resetTab = L("Reset tab  (%s)", {padded ? pad::name(pad::Y) : "R"}),
           resetAll = L(looks.worn != Cars ? "Copy cars  (%s)" : "Reset all  (%s)", {padded ? combo + pad::name(pad::Y) : "Home"});
    double w = (SheetW - 2 * Pad + 24 - 24) / 3, x = Pad - 12;
    if (p.button(x, buttonsY, w, confirming == 1 ? string(L("Press again")) : resetTab,
                 confirming == 1))
      reset(1);
    if (p.button(x + w + 12, buttonsY, w,
                 confirming == 2 ? string(L("Press again")) : resetAll, confirming == 2))
      reset(2);
    if (p.button(x + 2 * (w + 12), buttonsY, w,
                 padded         ? L("Reload INI  (%s)", {combo + pad::name(pad::X)})
                 : V(ReloadKey) ? L("Reload INI  (%s)", {keyName(int(V(ReloadKey)))})
                              : string(L("Reload INI")),
                 false))
      wantReload = true;
  }

  // Key hints
  p.rect(Pad, sheetH - 56, SheetW - 2 * Pad, 1, ink::hairline);
  double x = Pad;
  if (padded) {
    auto cap = [&](uint32_t b, const char *what) { x = p.keycap(x, hintsY, pad::name(b), what); };
    if (binding >= 0) {
      cap(pad::B, "Cancel");
      cap(pad::X, "Clear");
    } else {
      x = p.keycap(x, hintsY, "D-pad", fontPage() ? "Choose" : picking >= 0 ? "Adjust" : "Change");
      if (picking < 0) {
        cap(pad::A, "OK");
        cap(pad::LB, "");
        x -= 16;
        cap(pad::RB, "Tabs");
      }
      cap(pad::X, "Default");
      cap(pad::B, picking >= 0 ? "Back" : "Close");
    }
  } else if (binding >= 0) {
    x = p.keycap(x, hintsY, "Esc", "Cancel");
    p.keycap(x, hintsY, "Del", "Clear");
  } else if (picking >= 0) {
    x = p.keycap(x, hintsY, "Arrows", fontPage() ? "Choose" : "Adjust");
    x = p.keycap(x, hintsY, "Del", "Default");
    p.keycap(x, hintsY, "Esc", "Back");
  } else {
    x = p.keycap(x, hintsY, "Arrows", "Change");
    x = p.keycap(x, hintsY, "Q", "");
    x = p.keycap(x - 16, hintsY, "E", "Tabs");
    x = p.keycap(x, hintsY, "Del", "Default");
    if (V(PreviewKey))
      x = p.keycap(x, hintsY, keyName(int(V(PreviewKey))), "Preview");
    p.keycap(x, hintsY, "Esc", "Close");
  }
  han.show(d, p.rich);
}
