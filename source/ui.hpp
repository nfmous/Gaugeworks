// What the game's own interface has on the screen, and where (build 1.0.2.1).
// Read-only. The interface is a set of scenes, each with a flat list of elements;
// an element has a parent, a visible mark, a position and a size. The code that uses
// these is compared first, so on another build nothing here runs.
// Positions are an element's top left corner in units of its scene's root, 3840 x 2160
// for what is on the screen (seen in the game). Things drawn onto something else, such
// as the phone's own screen, have a differently shaped root.
namespace ui {
using game::get;
const game::Check CODE[] = {
    {0x22D33E0, "488b05091ab507c3"},                 // the interface object
    {0x5842104, "4c8db730080a00488d87f8970800"},     // where that pointer sits in it
    {0x5841EB1, "4c8db718cd0800"},                   // and where the scenes sit
    {0x526ADE0, "8b6b1c"},                           // how many scenes
    {0x526ADFA, "488b4320"},                         // their list
    {0x530D60A, "488b9ef8120000"},                   // elements: marks
    {0x530D61D, "488b86e8120000488b0cf8"},           // elements: list
    {0x530EC90, "80b955010000" "00488d91b0000000"},  // visible, size
};
const uint32_t OBJECT = 0x9E24DF0, TEXT_A = 0x61A2C90, TEXT_B = 0x61A38E0;
const int64_t SCENES = 0x8CD18 - 0x897F8;
struct Item {
  uint64_t at;
  uint32_t kind, text, scene;
  float x, y, w, h, bw, bh; // place, drawn size, laid out size
  float rw, rh;             // the scene's root
};
const size_t MOST = 4096;
int ready = -1; // not checked yet
// Plain reads under SEH: the game may free an element while this looks at it.
// One element, if it and everything it sits in is showing.
bool look(uint64_t base, uint64_t at, Item &o) {
  __try {
    uint64_t table = get<uint64_t>(at);
    if (table < base + 0x5F41000 || table >= base + 0x67E2000)
      return false;
    uint64_t root = at;
    int depth = 0;
    for (uint64_t up = at; up; up = get<uint64_t>(up + 0x70)) {
      if (++depth > 64 || get<uint8_t>(up + 0x155) != 1 || !get<uint8_t>(up + 0x157))
        return false;
      root = up;
    }
    o.at = at;
    o.kind = uint32_t(table - base);
    o.text = o.kind == TEXT_A || o.kind == TEXT_B ? get<uint32_t>(at + 0x198) : 0;
    o.x = get<float>(at + 0x120), o.y = get<float>(at + 0x124);
    o.w = get<float>(at + 0x118), o.h = get<float>(at + 0x11C);
    o.bw = get<float>(at + 0xB0), o.bh = get<float>(at + 0xB4);
    o.rw = get<float>(root + 0x118), o.rh = get<float>(root + 0x11C);
    return isfinite(o.x + o.y + o.w + o.h + o.bw + o.bh + o.rw + o.rh) && o.w > 0 && o.h > 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}
int scene(uint64_t scenes, uint32_t i, uint64_t &list, uint64_t &marks) {
  __try {
    if (i >= min(get<uint32_t>(scenes + 0x1C), 256u))
      return -1;
    uint64_t s = get<uint64_t>(get<uint64_t>(scenes + 0x20) + i * 8);
    if (!s)
      return 0;
    list = get<uint64_t>(s + 0x12E8), marks = get<uint64_t>(s + 0x12F8);
    return list && marks ? int(min(get<uint32_t>(s + 0x12E4), 20000u)) : 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return -1;
  }
}
uint64_t element(uint64_t list, uint64_t marks, int i) {
  __try {
    return get<uint8_t>(marks + i) & 4 ? 0 : get<uint64_t>(list + i * 8);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}
uint64_t object(uint64_t base) {
  __try {
    return get<uint64_t>(base + OBJECT);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}
size_t showing(uint64_t base, vector<Item> &out) {
  out.clear();
  if (ready < 0)
    ready = game::matches(base, CODE, size(CODE));
  uint64_t top = ready ? object(base) : 0, list = 0, marks = 0;
  if (!top)
    return 0;
  for (uint32_t s = 0; out.size() < MOST; ++s) {
    int count = scene(top + SCENES, s, list, marks);
    if (count < 0)
      break;
    for (int i = 0; i < count && out.size() < MOST; ++i) {
      Item item{};
      uint64_t at = element(list, marks, i);
      if (at && look(base, at, item)) {
        item.scene = s;
        out.push_back(item);
      }
    }
  }
  return out.size();
}
// Text, pictures and boxes. The rest only hold others and can be there while empty.
bool drawn(uint32_t kind) {
  for (uint32_t k : {0x619D8F0u, 0x619DBA0u, 0x61A0F90u, TEXT_A, TEXT_B, 0x61A3E80u, 0x61A7660u, 0x630F060u})
    if (k == kind)
      return true;
  return false;
}
struct Area { // fractions of the screen
  double x0, y0, x1, y1;
};
bool within(const Item &i, const Area &a) {
  if (!drawn(i.kind) || i.rw < 1000 || i.rw < i.rh * 1.2 || i.w > i.rw * .6 && i.h > i.rh * .6)
    return false;
  return i.x < a.x1 * i.rw && i.x + i.w > a.x0 * i.rw && i.y < a.y1 * i.rh && i.y + i.h > a.y0 * i.rh;
}
bool working = false; // read something at least once: positions can be relied on
// Solid things: whatever is drawn beneath them is covered by them.
bool solid(uint32_t kind) { return kind == 0x619DBA0 || kind == 0x61A0F90 || kind == 0x630F060; }
// Text or a symbol with no box or picture of its own scene behind it.
bool bare(const Item &i, const vector<Item> &all) {
  if (solid(i.kind))
    return false;
  const float x = i.x + i.w / 2, y = i.y + i.h / 2;
  for (const auto &b : all)
    if (b.scene == i.scene && solid(b.kind) && b.rw == i.rw && b.w >= i.w && b.h >= i.h * .8f && x > b.x && x < b.x + b.w && y > b.y && y < b.y + b.h)
      return false;
  return true;
}
// Whether the game shows something in an area, looked up 20 times a second. Whatever
// stays for over a minute belongs there and no longer counts, until it goes away.
// One per area to watch. Nothing here knows what the area is for.
struct Watch {
  vector<Item> items;
  map<uint64_t, double> since;
  double last = -1;
  bool result = false, bareOnly = false;
  bool covers(uint64_t base, const Area &area, double now, bool onlyBare = false) {
    if (!base || !ready)
      return false;
    if (last >= 0 && now >= last && now - last < .05 && onlyBare == bareOnly)
      return result;
    last = now, bareOnly = onlyBare;
    showing(base, items);
    working = working || !items.empty();
    map<uint64_t, double> still;
    result = false;
    for (const auto &i : items) {
      if (!within(i, area))
        continue;
      auto old = since.find(i.at);
      double start = still[i.at] = old == since.end() ? now : old->second;
      if (now - start > 60 || onlyBare && !bare(i, items))
        continue;
      result = true;
    }
    since.swap(still);
    return result;
  }
};
} // namespace ui
