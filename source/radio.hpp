// The radio, for the Equalizer: 32 tones from deep to high, as loud as they are right now.
// The game mixes its sound in groups: Radio, Music, Speech, SFX Mix and so on, each on its
// own. The game's mixer calls one function for each group, 187 times a second; ours goes in
// front of it and copies the group "Radio" alone, so engines, guns, voices and whatever else
// the PC plays never get in. Stations of other mods play through the game's radio too.
// Nothing is changed in the sound, kept or sent anywhere. All of it is for game 1.0.2.1, and
// is only used where the code is exactly as expected. Included once by hud.cpp.
#pragma once
namespace radio {
constexpr int Bands = 32, Size = 2048;
constexpr float Quiet = 3e-5f; // less than this is silence
using Levels = array<float, Bands>;
double clockTime() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
// Sound in, 32 heights from 0 to 1 out. No Windows in here, so it can be tested.
struct Ear {
  array<float, Size> x{};
  uint32_t count = 0;
  Levels level{};
  float loudest = 0;   // of any tone lately, so that the volume setting does not matter
  double silent = 1e9; // seconds since there was anything
  array<complex<float>, Size / 2> turn; // of the transform
  array<float, Size> window;
  array<uint16_t, Size> swap;
  array<int, Bands + 1> edge;
  Ear() {
    for (int i = 0; i < Size / 2; i++)
      turn[i] = polar(1.f, float(-6.283185307 * i / Size));
    for (int i = 0; i < Size; i++) {
      window[i] = float(.5 - .5 * cos(6.283185307 * i / Size)) * 4 / Size, swap[i] = 0;
      for (int k = 1, j = i; k < Size; k *= 2, j /= 2)
        swap[i] = uint16_t(swap[i] * 2 + j % 2);
    }
    for (int i = 0; i <= Bands; i++) { // 40 Hz to 15 kHz, each at least one step of the transform wide
      edge[i] = int(lround(40 * pow(375., double(i) / Bands) * Size / 48000));
      if (i)
        edge[i] = max(edge[i], edge[i - 1] + 1);
    }
  }
  void push(float v) { x[count++ % Size] = isfinite(v) ? v : 0; }
  void update(double dt) {
    static thread_local array<complex<float>, Size> z;
    for (int i = 0; i < Size; i++)
      z[swap[i]] = x[(count + i) % Size] * window[i];
    for (int half = 1; half < Size; half *= 2)
      for (int from = 0; from < Size; from += 2 * half)
        for (int k = 0; k < half; k++) {
          const auto w = turn[k * (Size / 2 / half)], b = z[from + half + k], a = z[from + k];
          const complex<float> c(b.real() * w.real() - b.imag() * w.imag(), b.real() * w.imag() + b.imag() * w.real());
          z[from + k] = a + c, z[from + half + k] = a - c;
        }
    Levels now;
    float most = 0;
    for (int n = 0; n < Bands; n++) {
      float power = 0;
      for (int k = edge[n]; k < edge[n + 1]; k++)
        power += norm(z[k]);
      // High tones are always weaker in music: lifted, so they show as much as the deep ones.
      now[n] = sqrtf(power) * powf(float(edge[n] + edge[n + 1]) / 2 * 48000 / Size / 100, .35f);
      most = max(most, now[n]);
    }
    silent = most > Quiet ? 0 : silent + dt;
    // Quick to follow a louder song, slow to forget one, so a quiet part still looks quiet.
    loudest = most > loudest ? loudest + (most - loudest) * float(1 - exp(-dt / .06)) : loudest * float(exp(-dt / 12));
    const float top = max(loudest, Quiet * 3);
    for (int n = 0; n < Bands; n++) {
      const float want = now[n] <= Quiet ? 0 : clamp(1 + 20 * log10f(now[n] / top) / 34, 0.f, 1.f); // 34 dB from bottom to top
      level[n] += (want - level[n]) * float(1 - exp(-dt / (want > level[n] ? .012 : .11)));
    }
  }
};
mutex lock;
Levels latest{};     // from here to loudNow, by the lock
double latestAt = 0; // when anything was heard; 0: nothing yet
float loudNow = 0;
atomic<bool> quit{false}, running{false};
atomic<double> wanted{0};
HANDLE worker = nullptr;
namespace tap {
constexpr uint32_t STEP = 0x4E59960, MANAGER = 0xA924088, RADIO = 0xAA36936, READS_MANAGER = 0x4E597DC, SETS_RADIO = 0x58FBA54;
constexpr uint32_t GROUP = 0x820, BUFFERS = 0x670, CHANNELS = 0x7D0, FRAME = 256;
constexpr uint8_t HEAD[] = {0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xA0, 0, 0, 0, 0x48, 0x8B, 0xB1, 0xB0, 0x07, 0, 0};
constexpr uint8_t NEXT[] = {0x48, 0x85, 0xF6, 0x75, 0x0B};
constexpr uint8_t MANAGER_CODE[] = {0x48, 0x8B, 0x0D, 0xA5, 0xA8, 0xAC, 0x05}, RADIO_CODE[] = {0x66, 0x89, 0x05, 0xDB, 0xAE, 0x13, 0x05};
constexpr uint8_t JUMP[] = {0xFF, 0x25, 0, 0, 0, 0}; // to the address right after it
using Step = uintptr_t(__fastcall *)(uintptr_t);
constexpr uint32_t Ring = 16384;
float ring[Ring];
atomic<uint32_t> wrote{0};
atomic<bool> open{false};
void *original = nullptr; // what ours goes on to
uint64_t base = 0;
const char *state = "not tried";
bool hooked = false, tried = false;
void **swapped = nullptr;
vise_handle_t handle{};
void take(uintptr_t group) { // on the game's mixer thread
  __try {
    const uint64_t manager = *(volatile uint64_t *)(base + MANAGER);
    if (!manager)
      return;
    const uint32_t id = *(volatile uint16_t *)(base + RADIO), count = *(volatile uint32_t *)(manager + 0x14);
    const uint64_t groups = *(volatile uint64_t *)(manager + 0x18);
    if (!groups || id >= count || group != groups + uint64_t(id) * GROUP)
      return;
    const uint32_t channels = *(volatile uint32_t *)(group + CHANNELS);
    const float *left = *(const float **)(group + BUFFERS), *right = channels > 1 ? *(const float **)(group + BUFFERS + 8) : left;
    if (!channels || !left || !right)
      return;
    const uint32_t at = wrote.load(memory_order_relaxed);
    for (uint32_t i = 0; i < FRAME; i++)
      ring[(at + i) % Ring] = (left[i] + right[i]) / 2;
    wrote.store(at + FRAME, memory_order_release);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    open = false;
  }
}
uintptr_t __fastcall step(uintptr_t group) {
  if (open.load(memory_order_relaxed))
    take(group);
  return ((Step)original)(group);
}
bool point(void **at, void *to) { // aligned within 16 bytes, so the change is seen whole
  DWORD old;
  if (!VirtualProtect(at, 8, PAGE_EXECUTE_READWRITE, &old))
    return false;
  InterlockedExchange64((volatile LONG64 *)at, (LONG64)to);
  VirtualProtect(at, 8, old, &old);
  return true;
}
bool is(uint32_t at, const uint8_t *bytes, size_t n) {
  __try {
    return !memcmp((void *)(base + at), bytes, n);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}
bool hook(const vise_host_api_v1 &api, uint64_t image, uint64_t size) {
  if (hooked || tried)
    return hooked;
  tried = true;
  base = image;
  if (!image || size < RADIO + 2 || !is(STEP + sizeof HEAD, NEXT, sizeof NEXT) || !is(READS_MANAGER, MANAGER_CODE, sizeof MANAGER_CODE) ||
      !is(SETS_RADIO, RADIO_CODE, sizeof RADIO_CODE))
    return state = "another game version", false;
  HMODULE self; // the game may be inside our function whenever this plugin goes: stay loaded
  if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCWSTR)&step, &self))
    return state = "could not stay loaded", false;
  if (is(STEP, HEAD, sizeof HEAD)) {
    vise_hook_desc_v1 d{sizeof d};
    d.target_rva = STEP, d.detour = (void *)&step, d.original = &original, d.expected = HEAD, d.expected_len = sizeof HEAD;
    const bool can = api.size >= offsetof(vise_host_api_v1, unregister_hook) + sizeof(void *) && api.register_hook;
    hooked = can && !api.register_hook(api.ctx, &d, &handle);
    return state = hooked ? "hooked" : "VISE could not hook it", hooked;
  }
  if (!is(STEP, JUMP, sizeof JUMP))
    return state = "something else is hooked there", false;
  swapped = (void **)(base + STEP + sizeof JUMP);
  original = *swapped;
  hooked = original && point(swapped, (void *)&step);
  return state = hooked ? "shared with the loader" : "could not be changed", hooked;
}
void leave(const vise_host_api_v1 &api) {
  open = false;
  if (!hooked)
    return;
  if (swapped) { // with another mod's hook on top, ours stays: hooking again would go in a circle
    if (*swapped != (void *)&step || !point(swapped, original))
      return;
  } else if (api.unregister_hook(api.ctx, handle))
    return;
  hooked = tried = false, swapped = nullptr;
}
} // namespace tap
// Turns what was copied into tones, until nobody has asked for them for 3 seconds.
void listen() {
  auto ear = make_unique<Ear>();
  uint32_t read = tap::wrote;
  double before = clockTime();
  tap::open = true;
  while (!quit && clockTime() - wanted < 3) {
    Sleep(14);
    const double now = clockTime(), dt = min(.1, now - before);
    before = now;
    const uint32_t wrote = tap::wrote.load(memory_order_acquire);
    if (wrote == read) // the game skips a silent group
      for (int i = 0; i < int(dt * 48000); i++)
        ear->push(0);
    if (wrote - read > Size)
      read = wrote - Size;
    for (; read != wrote; read++)
      ear->push(tap::ring[read % tap::Ring]);
    ear->update(dt);
    lock_guard<mutex> hold(lock);
    latest = ear->level, loudNow = ear->loudest;
    if (ear->silent <= 0)
      latestAt = now;
  }
  tap::open = false;
}
unsigned __stdcall work(void *) {
  try {
    listen();
  } catch (...) {
    tap::open = false;
  }
  {
    lock_guard<mutex> hold(lock);
    latestAt = 0;
  }
  running = false;
  return 0;
}
// The equalizer is on screen: keep listening.
void want() {
  static double next = 0;
  const double now = clockTime();
  wanted = now;
  if (running || !tap::hooked || now < next)
    return;
  if (worker)
    WaitForSingleObject(worker, INFINITE), CloseHandle(worker);
  next = now + 1;
  running = true;
  worker = (HANDLE)_beginthreadex(nullptr, 0, work, nullptr, 0, nullptr);
  if (!worker)
    running = false, next = now + 30;
}
// False when the radio has been off or silent for a moment. Songs may pause that long.
bool hear(Levels &out) {
  lock_guard<mutex> hold(lock);
  if (!latestAt || clockTime() - latestAt > 1.5)
    return false;
  out = latest;
  return true;
}
void stop(const vise_host_api_v1 &api) {
  quit = true;
  if (worker)
    WaitForSingleObject(worker, INFINITE), CloseHandle(worker);
  worker = nullptr, quit = false;
  tap::leave(api);
}
// For vise.log: how the hook went, and the first few times the radio is heard or falls silent.
string note() {
  static const char *said = nullptr;
  static bool was = false;
  static int left = 12;
  if (tap::tried && said != tap::state)
    return said = tap::state, string("equalizer: the game's radio channel: ") + said;
  Levels l;
  const bool now = hear(l);
  if (now == was || !left)
    return "";
  was = now, left--;
  char text[80];
  sprintf_s(text, now ? "equalizer: radio heard, loudness %.5f" : "equalizer: radio off or silent", loudNow);
  return text;
}
} // namespace radio
