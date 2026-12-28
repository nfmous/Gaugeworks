// Keeps the whole controller away from the game while one of our menus is open, and
// tells the menu what is really pressed. The same file is in ModHub and Gaugeworks;
// whichever loads first does the work for both (see Shared).
//
// The launcher (LarpMoreBetter) reads pads three ways, and only its own reads change:
//  - PlayStation pads: raw HID reports through ReadFile. Offsets as in its
//    crates/larp-hle/src/modules/gameinput/playstation.rs and touchpad.rs.
//  - other pads: SDL3's SDL_GetGamepadButton / SDL_GetGamepadAxis.
//  - without SDL: XInputGetState.
// VISE and other mods call SDL and XInput themselves and still see the real pad.
#pragma once
#include <windows.h>
#include <intrin.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace guard {
// The menus' button bits; 16..19 are the left stick up, down, left, right.
enum : uint32_t { gUp = 1, gDown = 2, gLeft = 4, gRight = 8, gA = 16, gB = 32, gX = 64, gY = 128, gLB = 256, gRB = 512,
                  gLT = 1024, gRT = 2048, gLS = 4096, gRS = 8192, gView = 16384, gStart = 32768 };
struct Shared { // one per process, found by name
  volatile LONG owner;                 // 1 once somebody installs the hooks
  volatile LONGLONG until;             // the game sees an idle pad up to this tick count
  volatile LONGLONG at;                // last PlayStation report
  volatile LONG down, family;          // what is really pressed; 2 DualSense, 3 DualShock
  volatile LONG presses[20];           // how often each button went down
};
inline Shared *shared() {
  static Shared *s = [] {
    char name[64];
    snprintf(name, sizeof name, "Local\\PadGuard1-%lu", GetCurrentProcessId());
    HANDLE m = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Shared), name);
    static Shared none{}; // no sharing, still harmless
    auto p = m ? (Shared *)MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared)) : nullptr;
    return p ? p : &none;
  }();
  return s;
}
// Call this while a menu shows, at least every few frames. It lapses by itself.
inline void hold() { InterlockedExchange64(&shared()->until, LONGLONG(GetTickCount64() + 500)); }

inline void release() { InterlockedExchange64(&shared()->until, 0); }
// Once a frame: holds while the menu shows, lets go as soon as it closes.
inline void menu(bool open) {
  static bool was = false;
  if (open) hold();
  else if (was) release();
  was = open;
}

// After the menu closes the pad stays idle until everything is let go (a second at
// most), so the button that closed the menu does nothing in the game.
struct Tail {
  bool was = false;
  LONGLONG ended = 0;
  bool idle(bool anyDown) {
    const LONGLONG now = LONGLONG(GetTickCount64());
    if (now < shared()->until) { was = true; ended = now; return true; }
    if (was && anyDown && now - ended < 1000) return true;
    return was = false;
  }
};

// ---- PlayStation reports ----
enum Kind { None, DualSense = 2, DualShock4 = 3 };
struct Layout { int sticks = -1, triggers = 0, buttons = 0, gyro = -1, touch = -1, touches = 0; };
inline Layout layout(Kind k, const uint8_t *r, uint32_t size) {
  Layout l;
  if (size < 10) return l;
  if (k == DualSense) {
    if (r[0] == 0x31 && size >= 42) l = {2, 6, 9, 17, 34, 1};
    else if (r[0] == 0x01 && size == 64) l = {1, 5, 8, 16, 33, 1};
    else if (r[0] == 0x01) l = {1, 8, 5};
  } else if (k == DualShock4) {
    if (r[0] == 0x11 && size >= 45) l = {3, 10, 7, 15, 37, 4};
    else if (r[0] == 0x01 && size >= 43) l = {1, 8, 5, 13, 35, 3};
    else if (r[0] == 0x01) l = {1, 8, 5};
  }
  return l;
}
inline uint32_t pressed(const Layout &l, const uint8_t *r) {
  static constexpr uint8_t hat[] = {gUp, gUp | gRight, gRight, gRight | gDown, gDown, gDown | gLeft, gLeft, gLeft | gUp};
  const uint8_t *b = r + l.buttons;
  uint32_t v = (b[0] & 15) < 8 ? hat[b[0] & 15] : 0;
  const struct { int at; uint8_t mask; uint32_t bit; } map[] = {
      {0, 0x10, gX}, {0, 0x20, gA}, {0, 0x40, gB}, {0, 0x80, gY}, {1, 0x01, gLB}, {1, 0x02, gRB},
      {1, 0x10, gView}, {1, 0x20, gStart}, {1, 0x40, gLS}, {1, 0x80, gRS}, {2, 0x02, gView}};
  for (auto &m : map) if (b[m.at] & m.mask) v |= m.bit;
  if (r[l.triggers] > 100) v |= gLT;
  if (r[l.triggers + 1] > 100) v |= gRT;
  const int x = r[l.sticks] - 128, y = r[l.sticks + 1] - 128, ax = abs(x), ay = abs(y);
  if ((ax > ay ? ax : ay) > 77) v |= ay >= ax ? (y < 0 ? 1u << 16 : 1u << 17) : (x < 0 ? 1u << 18 : 1u << 19);
  return v;
}
inline void clear(const Layout &l, uint8_t *r, uint32_t size) {
  memset(r + l.sticks, 0x80, 4);
  r[l.triggers] = r[l.triggers + 1] = 0;
  r[l.buttons] = 8; // no face button, D-pad centred
  r[l.buttons + 1] = 0;
  r[l.buttons + 2] &= ~0xF2 | (l.touches > 1 ? 0xF0 : 0); // PS and mute stay; on a DualShock the high bits count reports
  if (l.gyro > 0 && uint32_t(l.gyro) + 6 <= size) memset(r + l.gyro, 0, 6);
  for (int i = 0; i < l.touches; i++) {
    const uint32_t at = l.touch + i * 9;
    if (at + 5 > size) break;
    r[at] |= 0x80; r[at + 4] |= 0x80; // no finger down
  }
}
inline Kind kindOf(HANDLE h) {
  if (GetFileType(h) == FILE_TYPE_DISK) return None;
  struct { ULONG size; USHORT vendor, product, version; } a{sizeof a};
  static const auto get = (BOOLEAN(WINAPI *)(HANDLE, void *))GetProcAddress(LoadLibraryW(L"hid.dll"), "HidD_GetAttributes");
  if (!get || !get(h, &a) || a.vendor != 0x054C) return None;
  switch (a.product) {
  case 0x0CE6: case 0x0DF2: return DualSense;
  case 0x05C4: case 0x09CC: case 0x0BA0: return DualShock4;
  }
  return None;
}
inline BOOL(WINAPI *realRead)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED) = nullptr;
inline BOOL(WINAPI *realDone)(HANDLE, LPOVERLAPPED, LPDWORD, DWORD, BOOL) = nullptr;
struct Reading { HANDLE file; LPOVERLAPPED io; uint8_t *data; DWORD size; HANDLE known; Kind kind; uint32_t last; Tail tail; };
inline thread_local Reading reading{};
inline BOOL WINAPI readWrap(HANDLE h, LPVOID data, DWORD size, LPDWORD got, LPOVERLAPPED io) {
  // Only the pad loop's reads: overlapped, with an event, no size asked for, a report's size.
  if (io && io->hEvent && !got && size >= 10 && size <= 1024) {
    reading.file = h; reading.io = io; reading.data = (uint8_t *)data; reading.size = size;
  }
  return realRead(h, data, size, got, io);
}
inline BOOL WINAPI doneWrap(HANDLE h, LPOVERLAPPED io, LPDWORD got, DWORD ms, BOOL alertable) {
  const BOOL ok = realDone(h, io, got, ms, alertable);
  auto &r = reading;
  if (!ok || !r.io || io != r.io || h != r.file) return ok;
  const DWORD error = GetLastError();
  r.io = nullptr;
  if (r.known != h) { r.known = h; r.kind = kindOf(h); r.last = 0; r.tail = {}; }
  const Layout l = r.kind && got && *got <= r.size ? layout(r.kind, r.data, *got) : Layout{};
  if (l.sticks >= 0) {
    const uint32_t down = pressed(l, r.data), fresh = down & ~r.last;
    r.last = down;
    auto s = shared();
    for (int i = 0; i < 20; i++) if (fresh >> i & 1) InterlockedIncrement(&s->presses[i]);
    s->down = LONG(down);
    s->family = r.kind;
    InterlockedExchange64(&s->at, LONGLONG(GetTickCount64()));
    if (r.tail.idle(down & 0xffff)) clear(l, r.data, *got);
  }
  SetLastError(error);
  return ok;
}
// What a PlayStation pad really does; false when there is none, then ask VISE.
struct Reader {
  LONG seen[20]{};
  bool started = false;
  bool take(uint32_t &down, uint32_t &fresh, int &family) {
    auto s = shared();
    const bool live = s->at && LONGLONG(GetTickCount64()) - s->at < 500;
    uint32_t hits = 0;
    for (int i = 0; i < 20; i++) {
      const LONG n = s->presses[i];
      if (started && n != seen[i]) hits |= 1u << i;
      seen[i] = n;
    }
    started = true;
    if (!live) return false;
    down = uint32_t(s->down); fresh = hits; family = s->family;
    return true;
  }
};

// ---- SDL and XInput ----
inline bool fromLauncher(void *caller) {
  static const auto exe = (uint8_t *)GetModuleHandleW(nullptr);
  static const auto size = ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage;
  return (uint8_t *)caller >= exe && (uint8_t *)caller < exe + size;
}
using SdlButton = bool(__cdecl *)(void *, int);
using SdlAxis = int16_t(__cdecl *)(void *, int);
inline SdlButton realButton = nullptr;
inline SdlAxis realAxis = nullptr;
inline bool sdlIdle(void *pad) {
  static Tail tail;
  bool any = false;
  if (tail.was) {
    for (int i = 0; i < 15 && !any; i++) any = realButton(pad, i);
    any = any || realAxis(pad, 4) > 6000 || realAxis(pad, 5) > 6000;
  }
  return tail.idle(any);
}
inline bool __cdecl buttonWrap(void *pad, int button) {
  if (button != 5 && fromLauncher(_ReturnAddress()) && sdlIdle(pad)) return false; // 5: Guide
  return realButton(pad, button);
}
inline int16_t __cdecl axisWrap(void *pad, int axis) {
  if (fromLauncher(_ReturnAddress()) && sdlIdle(pad)) return 0;
  return realAxis(pad, axis);
}
struct XState { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
inline DWORD(WINAPI *realX)(DWORD, XState *) = nullptr;
inline DWORD WINAPI xWrap(DWORD user, XState *out) {
  const DWORD r = realX(user, out);
  if (r || !out || user > 3) return r;
  static Tail tail[4];
  static XState last[4];
  static DWORD count[4];
  if (tail[user].idle(out->buttons || out->lt > 30 || out->rt > 30)) *out = {out->packet};
  // The number must change whenever the rest does, or the change could go unnoticed.
  if (memcmp(&out->buttons, &last[user].buttons, sizeof *out - sizeof out->packet)) { last[user] = *out; count[user]++; }
  out->packet += count[user];
  return r;
}

// ---- installing ----
inline bool put(void **slot, void *to) {
  DWORD old;
  if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return false;
  InterlockedExchangePointer(slot, to);
  VirtualProtect(slot, sizeof *slot, old, &old);
  return true;
}
inline void **importSlot(HMODULE module, const char *name) {
  auto b = (uint8_t *)module;
  auto &dir = ((IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew))->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (!dir.VirtualAddress) return nullptr;
  for (auto d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dir.VirtualAddress); d->Name; d++) {
    if (!d->OriginalFirstThunk) continue;
    auto n = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
    auto calls = (void **)(b + d->FirstThunk);
    for (; n->u1.AddressOfData; n++, calls++)
      if (!IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal) && !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(b + n->u1.AddressOfData))->Name, name))
        return calls;
  }
  return nullptr;
}
template <class F> bool swap(void **slot, F to, F &was) {
  if (!slot || !*slot) return false;
  was = (F)*slot; // before the first call can come in
  return put(slot, (void *)to);
}
// Every SDL3 export is a jump through a table in its data: that entry is swapped.
inline void **sdlSlot(HMODULE sdl, const char *name) {
  auto p = (uint8_t *)GetProcAddress(sdl, name);
  if (!p) return nullptr;
  if (*p == 0x48) p++;
  if (p[0] != 0xFF || p[1] != 0x25) return nullptr;
  int32_t far_;
  memcpy(&far_, p + 2, 4);
  return (void **)(p + 6 + far_);
}
inline bool mine = false;
// Call from the plugin's start. The module stays loaded: its functions are in use.
inline void install() {
  if (mine || InterlockedCompareExchange(&shared()->owner, 1, 0)) return;
  mine = true;
  HMODULE self, exe = GetModuleHandleW(nullptr);
  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&readWrap, &self);
  void **read = importSlot(exe, "ReadFile"), **done = importSlot(exe, "GetOverlappedResultEx");
  if (read && done) swap(read, &readWrap, realRead) && swap(done, &doneWrap, realDone);
  swap(importSlot(exe, "XInputGetState"), &xWrap, realX);
}
// Call now and then: the launcher loads SDL after the plugins.
inline void tick() {
  static bool finished = false;
  if (!mine || finished) return;
  HMODULE sdl = GetModuleHandleW(L"SDL3.dll");
  if (!sdl) return;
  finished = true;
  void **b = sdlSlot(sdl, "SDL_GetGamepadButton"), **a = sdlSlot(sdl, "SDL_GetGamepadAxis");
  if (!a || !b || !*a || !*b) return;
  realAxis = (SdlAxis)*a; // each wrapper may need both
  realButton = (SdlButton)*b;
  put(a, (void *)axisWrap);
  put(b, (void *)buttonWrap);
}
} // namespace guard
