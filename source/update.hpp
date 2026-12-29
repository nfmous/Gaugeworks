// Looks once, while the game starts, whether GitHub has a newer release, and says so for
// ten seconds at the right of the screen. Only mod-specific parts: NAME, VERSION and REPO.
#pragma once
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
constexpr char NAME[] = "Gaugeworks", VERSION[] = "1.3.3", REPO[] = "github.com/nfmous/Gaugeworks";
namespace update {
// "1.0.1" or "v1.0.1", up to four numbers. Anything else is no version.
bool parse(string_view s, array<int, 4> &out) {
  out = {};
  if (!s.empty() && (s[0] == 'v' || s[0] == 'V'))
    s.remove_prefix(1);
  for (int n = 0; n < 4; n++) {
    const auto r = from_chars(s.data(), s.data() + s.size(), out[n]);
    if (r.ec != errc{} || out[n] < 0)
      return false;
    s.remove_prefix(r.ptr - s.data());
    if (s.empty())
      return true;
    if (s[0] != '.')
      return false;
    s.remove_prefix(1);
  }
  return false;
}
bool newer(string_view found, string_view mine) {
  array<int, 4> a, b;
  return parse(found, a) && parse(mine, b) && a > b;
}
// The version in the address that ".../releases/latest" leads to; empty when it is another.
string versionIn(string_view address) {
  const string start = "https://" + string(REPO) + "/releases/tag/";
  array<int, 4> any;
  if (address.substr(0, start.size()) != start || !parse(address.substr(start.size()), any))
    return "";
  address.remove_prefix(start.size());
  if (address[0] == 'v' || address[0] == 'V')
    address.remove_prefix(1);
  return string(address);
}
// Asks GitHub where the latest release is. Nothing is downloaded and nothing about the player is sent.
string ask() {
  string found;
  const string repo = REPO;
  const size_t cut = repo.find('/');
  const wstring host(repo.begin(), repo.begin() + cut), path = wstring(repo.begin() + cut, repo.end()) + L"/releases/latest";
  HINTERNET web = WinHttpOpen(L"update-check", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
  if (web)
    WinHttpSetTimeouts(web, 5000, 5000, 5000, 5000);
  HINTERNET site = web ? WinHttpConnect(web, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0) : nullptr;
  HINTERNET page = site ? WinHttpOpenRequest(site, L"HEAD", path.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
  DWORD off = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
  if (page && WinHttpSetOption(page, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof off) &&
      WinHttpSendRequest(page, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(page, nullptr)) {
    wchar_t to[512];
    DWORD bytes = sizeof to;
    if (WinHttpQueryHeaders(page, WINHTTP_QUERY_LOCATION, nullptr, to, &bytes, nullptr)) {
      string address;
      for (const wchar_t *c = to; *c; c++)
        address += *c < 128 ? char(*c) : '?';
      found = versionIn(address);
    }
  }
  for (HINTERNET h : {page, site, web})
    if (h)
      WinHttpCloseHandle(h);
  return found;
}
atomic<bool> asked{false}, answered{false}; // latest is only read once answered
string latest;
DWORD WINAPI work(void *self) {
  try {
    latest = ask();
    answered = true;
  } catch (...) {
  }
  FreeLibraryAndExitThread((HMODULE)self, 0); // held until here, so closing the game never waits for the network
}
void start() {
  HMODULE self = nullptr;
  if (asked.exchange(true) || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&work, &self))
    return;
  if (HANDLE thread = CreateThread(nullptr, 0, work, self, 0, nullptr))
    CloseHandle(thread);
  else
    FreeLibrary(self);
}
// Several mods can have news at once: each takes the first free place in the column.
// The name, place and height are agreed with OneBind; change them only together.
struct Seat {
  HANDLE held = nullptr;
  int row = 0;
  void take() {
    for (row = 0; !held && row < 8; row++) {
      wchar_t name[64];
      swprintf_s(name, L"Local\\ModUpdateToast.%lu.%d", GetCurrentProcessId(), row);
      held = CreateMutexW(nullptr, FALSE, name);
      if (held && GetLastError() != ERROR_ALREADY_EXISTS)
        return;
      if (held)
        CloseHandle(held), held = nullptr;
    }
    row = 0;
  }
  void leave() {
    if (held)
      CloseHandle(held);
    held = nullptr;
  }
};
struct Toast {
  static constexpr double Lasts = 10, Tall = 96, Edge = 24, Top = 150, Gap = 10;
  Seat seat;
  double t = -1; // seconds on the screen; under 0 before it starts
  bool over = false;
  void close() {
    seat.leave();
    over = true;
  }
  // How much of it shows, from 0 to 1.
  static double shown(double t) {
    const double k = clamp(min(t / .35, (Lasts - t) / .5), 0., 1.);
    return k * k * (3 - 2 * k);
  }
  void show(const vise_draw_api_v1 *d, double u, double dt) {
    static auto spot = canvasapi::toast("gaugeworks_update", "Gaugeworks update");
    if (over || !answered)
      return;
    if (t < 0) {
      if (!V(CheckForUpdates) || !newer(latest, VERSION))
        return close();
      seat.take();
      t = 0;
    } else
      t += min(dt, .1); // a loading hitch does not use up its time
    if (t >= Lasts || !V(CheckForUpdates)) {
      spot.hide();
      return close();
    }
    Panel p{d, 0, 0, u, shown(t)};
    p.rich = false;
    const string from = VERSION, arrow = "->", where = W("Get updates @ ") + REPO;
    const double wide = max({p.width(NAME, 15), p.width(from, 22) + p.width(arrow, 22) + p.width(latest, 22) + 2 * Gap, p.width(where, 14, 0)}) + 48;
    const double x = d->viewport_width / u - Edge - wide, y = Top + seat.row * (Tall + 12);
    const auto at = spot.place(float(x * u), float(y * u), float(wide * u), float(Tall * u));
    p.ox = at.x + (1 - p.alpha) * 40 * u, p.oy = at.y, p.alpha *= at.alpha;
    if (p.alpha <= 0)
      return;
    p.rect(0, 0, wide, Tall, ink::voidc, .90, 16);
    p.border(0, 0, wide, Tall, ink::hairline, 1, 16);
    p.text(24, 23, NAME, 15, ink::cyan);
    p.text(24, 48, from, 22, ink::secondary);
    double pen = 24 + p.width(from, 22) + Gap;
    p.text(pen, 48, arrow, 22, ink::tertiary);
    pen += p.width(arrow, 22) + Gap;
    p.text(pen, 48, latest, 22, ink::primary);
    p.text(24, 74, where, 14, ink::secondary, 0);
    if (Han::in(where))
      han.show(d, false);
  }
} toast;
} // namespace update
