// Where the settings go, with the real plugin file: beside it, and also when VISE runs a
// renamed copy from plugins\.vise-hot (enable_plugin_watch).
void testSettings(const char *asi) {
  assert(settingsFile(L"C:\\x\\plugins\\Gaugeworks.asi") == L"C:\\x\\plugins\\Gaugeworks.ini");
  assert(settingsFile(L"C:\\x\\plugins\\.vise-hot\\Gaugeworks.3.12345.asi") == L"C:\\x\\plugins\\Gaugeworks.ini");
  assert(settingsFile(L"C:\\x\\plugins\\.vise-hot\\My.Hud.3.12345.asi") == L"C:\\x\\plugins\\My.Hud.ini");
  const auto root = fs::absolute("test-settings-" + to_string(GetCurrentProcessId()));
  const auto hot = root / ".vise-hot", right = root / "Gaugeworks.ini";
  fs::create_directories(hot);
  const auto keep = file;
  auto write = [&](fs::path p, double scale, int hoursOld) {
    Config c;
    c.v[Config::index("CheckForUpdates")] = 0; // leaves GitHub alone
    c.v[Config::index("Scale")] = scale;
    file = p;
    assert(save(c));
    fs::last_write_time(p, fs::file_time_type::clock::now() - chrono::hours(hoursOld));
  };
  auto scaleIn = [&](fs::path p) {
    file = p;
    return readIni().config.v[Config::index("Scale")];
  };
  auto start = [&](fs::path plugin) {
    fs::copy_file(asi, plugin);
    auto dll = LoadLibraryW(plugin.c_str());
    assert(dll);
    vise_host_api_v1 host{};
    host.size = offsetof(vise_host_api_v1, read_log);
    host.abi_major = 1, host.abi_minor = 6;
    host.subscribe_event = [](void *, vise_str_view_t, vise_event_fn, void *, vise_handle_t *out) { *out = {1, 0}; return VISE_OK; };
    host.register_hud = [](void *, vise_hud_fn, void *, vise_handle_t *out) { *out = {2, 0}; return VISE_OK; };
    host.register_key = [](void *, vise_key_fn, void *, vise_handle_t *out) { *out = {3, 0}; return VISE_OK; };
    host.unsubscribe_event = host.unregister_hud = host.unregister_key = [](void *, vise_handle_t) { return VISE_OK; };
    vise_plugin_info_v1 info{};
    assert(!((vise_plugin_entry_fn)GetProcAddress(dll, "vise_plugin_init"))(&host, &info));
    ((vise_plugin_shutdown_fn)GetProcAddress(dll, "vise_plugin_shutdown"))(&host);
  };
  auto inis = [&] {
    int n = 0;
    for (auto &f : fs::directory_iterator(hot))
      n += f.path().extension() == L".ini";
    return n;
  };
  // Settings an older version left beside its copies: the newest are taken over.
  write(hot / "Gaugeworks.1.100.ini", 1.2, 5);
  write(hot / "Gaugeworks.2.200.ini", 1.5, 1);
  write(hot / "Other.3.300.ini", 1.8, 0);
  start(hot / "Gaugeworks.4.400.asi");
  assert(fs::exists(right) && scaleIn(right) == 1.5 && inis() == 3);
  // From then on that one file counts, whatever the copy is called.
  write(right, 2, 9);
  start(hot / "Gaugeworks.5.500.asi");
  assert(scaleIn(right) == 2 && inis() == 3);
  // Without the option nothing is different.
  start(root / "Gaugeworks.asi");
  assert(scaleIn(right) == 2 && inis() == 3);
  file = keep;
  puts("Settings: one file in all 3 starts"), fflush(stdout);
}
