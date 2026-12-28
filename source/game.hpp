// Reading the game's memory (build 1.0.2.1). Plain reads under SEH: something may be freed
// while this looks at it. The code that uses what is read is compared first, so on another
// build nothing here runs. Included once by hud.cpp.
#pragma once
namespace game {
struct Check {
  uint32_t at;
  const char *hex;
};
template <class T> T get(uint64_t at) { return *(const volatile T *)at; }
inline bool matches(uint64_t base, const Check *all, size_t count) {
  __try {
    for (size_t n = 0; n < count; ++n)
      for (int i = 0; all[n].hex[i * 2]; ++i) {
        auto digit = [](char h) { return h <= '9' ? h - '0' : h - 'a' + 10; };
        if (get<uint8_t>(base + all[n].at + i) != digit(all[n].hex[i * 2]) * 16 + digit(all[n].hex[i * 2 + 1]))
          return false;
      }
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}
} // namespace game
