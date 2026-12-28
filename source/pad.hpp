// Controller input for the settings menu. Included by menu.hpp after press().
// Gaugeworks.luau reads the pad through VISE (Xbox, PlayStation and others)
// and sends raw buttons; everything they do is decided here, on the overlay thread.
#pragma once
namespace pad {
enum : uint32_t {
  Up = 1, Down = 2, Left = 4, Right = 8, A = 16, B = 32, X = 64, Y = 128,
  LB = 256, RB = 512, LT = 1024, RT = 2048, LS = 4096, RS = 8192,
  View = 16384, Start = 32768, Buttons = 65535
}; // bits 16..19: left stick up, down, left, right. bits 20..22: Family.
enum Family { None, Xbox, DualSense, DualShock, Nintendo, Generic };

mutex door;
uint32_t bitsNow = 0, edgesNow = 0;
int familyNow = None;
chrono::steady_clock::time_point heard;
atomic<uint32_t> heldNow{0}; // for blockTick()
atomic<int> family{None};
bool hints = false; // the menu was last used with the pad

void receive(void *, vise_str_view_t, vise_str_view_t payload) {
  double n = 0;
  if (!payload.data || !payload.len || payload.len > 48)
    return;
  auto end = payload.data + payload.len;
  auto r = from_chars(payload.data, end, n);
  if (r.ec != errc{} || r.ptr != end || !(n >= 0 && n < (1 << 23)))
    return;
  uint32_t v = uint32_t(n), bits = v & 0xfffff;
  int f = int(v >> 20);
  if (f > Generic)
    return;
  lock_guard<mutex> lock(door);
  heard = chrono::steady_clock::now();
  if (!f)
    bits = 0;
  edgesNow |= bits & ~bitsNow;
  bitsNow = bits;
  familyNow = f;
  heldNow = bits;
}
const char *familyName(int f) {
  static const char *names[] = {"No controller", "Xbox controller", "DualSense",
                                "DualShock", "Nintendo controller", "Controller"};
  return names[f];
}
// What the button at this position is called on the connected pad.
const char *name(uint32_t b) {
  int f = family;
  bool ps = f == DualSense || f == DualShock, n = f == Nintendo;
  switch (b) {
  case A: return ps ? "Cross" : n ? "B" : "A";
  case B: return ps ? "Circle" : n ? "A" : "B";
  case X: return ps ? "Square" : n ? "Y" : "X";
  case Y: return ps ? "Triangle" : n ? "X" : "Y";
  case LB: return ps ? "L1" : n ? "L" : "LB";
  case RB: return ps ? "R1" : n ? "R" : "RB";
  case LT: return ps ? "L2" : n ? "ZL" : "LT";
  case RT: return ps ? "R2" : n ? "ZR" : "RT";
  }
  return "";
}
// LarpMoreBetter can show the keyboard to the game as a pad, so a pad press that
// comes with a key is that key. 0xC3..0xDA are Windows' own gamepad codes.
bool anyKeyDown() {
  for (int k = 8; k < 255; k++)
    if ((k < 0xC3 || k > 0xDA) && (GetAsyncKeyState(k) & 0x8000))
      return true;
  return false;
}
bool (*keyboardBusy)() = anyKeyDown;

void act(uint32_t b, uint32_t held, bool repeat) {
  unsigned mods = (held & RT ? VISE_KEY_MOD_SHIFT : 0) | (repeat ? VISE_KEY_MOD_REPEAT : 0);
  if (binding >= 0 && b != B && b != X) // waiting for a keyboard key
    return;
  switch (b) {
  case Up: press({VK_UP, mods}); break;
  case Down: press({VK_DOWN, mods}); break;
  case Left: press({VK_LEFT, mods}); break;
  case Right: press({VK_RIGHT, mods}); break;
  case A:
    if (held & LT && binding < 0)
      preview = !preview;
    else
      press({VK_RETURN, 0});
    break;
  case B: press({VK_ESCAPE, 0}); break;
  case X:
    if (held & LT && binding < 0)
      wantReload = true;
    else
      press({VK_DELETE, 0});
    break;
  case Y: press({unsigned(held & LT ? VK_HOME : 'R'), 0}); break;
  case LB: press({VK_PRIOR, 0}); break;
  case RB: press({VK_NEXT, 0}); break;
  }
}
// Once a frame. parked: the left stick may steer the menu, not a moving car.
void step(uint32_t bits, uint32_t edges, int f, bool parked) {
  static uint32_t muted = 0; // held buttons that must be let go before they count
  static double chordAt = 0, again = 0, keyAt = -1;
  static bool chordOn = false;
  if (f != family) {
    status = f ? "Controller connected" : "Controller disconnected";
    family = f;
    muted = bits | bits >> 16;
  }
  if (!f) {
    hints = chordOn = false;
    muted = 0;
    return;
  }
  auto fold = [&](uint32_t v) { return (v | (parked ? v >> 16 : 0)) & Buttons; };
  bits = fold(bits);
  edges = fold(edges);
  if (bits | edges) {
    if (keyboardBusy())
      keyAt = clockNow;
    if (keyAt >= 0 && clockNow - keyAt < .3)
      muted |= bits | edges;
  }
  edges &= ~muted;
  muted &= bits;
  uint32_t live = bits & ~muted;

  static const uint32_t chords[] = {0, LS | RS, LB | RB | Down, View};
  // With Mod Hub installed that shortcut opens the hub, which opens this menu.
  static const bool hub = GetModuleHandleW(L"!ModHub.asi") != nullptr;
  uint32_t chord = hub ? 0 : chords[int(V(PadMenu))];
  // View with Start is LarpMoreBetter's own menu, so View must be alone.
  bool on = chord && (live & chord) == chord && !(bits & Start) &&
            (chord != View || live == View);
  if (on && !chordOn)
    chordAt = clockNow;
  bool wasOn = chordOn;
  chordOn = on;
  if (on && wasOn && clockNow - chordAt >= (chord == View ? .6 : .2)) {
    commitTyped();
    openMenu(!menu);
    hints = menu;
    muted = bits;
    chordOn = false;
    return;
  }
  if (!menu || on)
    return;
  for (uint32_t b = 1; b <= RB; b <<= 1)
    if (edges & b) {
      hints = true;
      if (b <= Right)
        again = clockNow + .4;
      act(b, bits, false);
      if (!menu) {
        muted = bits;
        return;
      }
    }
  uint32_t way = live & (Up | Down | Left | Right);
  way &= ~(way - 1); // one direction at a time
  if (way && !(edges & way) && clockNow >= again) {
    again = clockNow + .08;
    act(way, bits, true);
  }
}
void poll(bool parked) {
  uint32_t bits, edges;
  int f;
  {
    lock_guard<mutex> lock(door);
    if (chrono::steady_clock::now() - heard > chrono::seconds(2)) {
      bitsNow = edgesNow = 0;
      familyNow = None;
      heldNow = 0;
    }
    bits = bitsNow;
    edges = edgesNow;
    edgesNow = 0;
    f = familyNow;
  }
  // A PlayStation pad straight from its own reports: VISE may see it idle, as the game does.
  static guard::Reader reader;
  uint32_t real, hits;
  int kind;
  if (reader.take(real, hits, kind)) {
    bits = real;
    edges = hits;
    f = kind;
    heldNow = real;
  }
  step(bits, edges, f, parked);
}
} // namespace pad
