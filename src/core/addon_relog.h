// The addons and boot.txt's plugins unloaded as a character logs out, and boot.txt run again as the next one is in, as at a
// game start ([addons] reload.login, default 1): an addon that keeps the last character's data starts clean. addons.cpp
// includes this inside its anonymous namespace, after the scripts; it is no file of its own.
#pragma once

relog::Watch g_relog;
bool g_relog_unloaded = false; // unloaded at the last logout: the next login loads them
double g_logout_at = 0; // the last zone-out packet looked at (packets::last's time)

// Whether the server's logout packet came since the last look: 0x00B with type 1 at byte 4 (packets.cpp's remember)
bool logout_packet()
{
    double at = 0;
    const std::string packet = packets::last(true, 0x00B, &at);
    if (at <= g_logout_at)
        return false;
    g_logout_at = at;
    return packet.size() > 4 && packet[4] == 1;
}

bool plugin_loaded(const std::string& name)
{
    const auto list = plugins::loaded_list();
    return std::any_of(list.begin(), list.end(), [&](const auto& each) { return lower(each.first) == name; });
}

// The names a script line loads as plugins ("/plugin load findall screenshot ashita"), lower case; none for another line
std::vector<std::string> plugin_load_names(const std::string& line)
{
    std::vector<std::string> parts = words(line);
    if (parts.size() < 3 || (lower(parts[0]) != "/plugin" && lower(parts[0]) != "//plugin") || lower(parts[1]) != "load")
        return {};
    if (parts.size() > 3 && source_named(lower(parts.back())) != nullptr)
        parts.pop_back();
    std::vector<std::string> names;
    for (size_t i = 2; i < parts.size(); ++i)
        names.push_back(lower(parts[i]));
    return names;
}

// boot.txt's own loaded plugins. Those it doesn't load stay, as nothing would load them again; so do CatsEyeXI's required
// ones and TrueFPS, which patch the client as it starts and keep nothing of a character.
std::vector<std::string> relog_plugins()
{
    std::string text;
    std::vector<std::string> out;
    if (!read_script(boot_name(), text, true))
        return out;
    for (size_t start = 0; start < text.size();) {
        const size_t end = std::min(text.find('\n', start), text.size());
        for (const std::string& name : plugin_load_names(text.substr(start, end - start)))
            if (!is_required(name, true) && name != "truefps" && plugin_loaded(name))
                out.push_back(name);
        start = end + 1;
    }
    return out;
}

void unload_for_logout()
{
    log::write(L"Addons: the character logged out: addons and scripts\\boot.txt's plugins are unloaded until the next login "
               L"([addons] reload.login)");
    std::erase_if(g_script_lines, [](const ScriptLine& line) { return line.login; }); // (its waits still running)
    std::vector<std::string> names;
    for (const auto& addon : g_addons)
        if (!is_own_default(lower(addon->context.name)) && !is_required(lower(addon->context.name), false))
            names.push_back(addon->context.name);
    for (auto name = names.rbegin(); name != names.rend(); ++name) // (last loaded first; by name, as one may take another with it)
        if (Addon* addon = find(*name))
            unload(*addon, true, "the character logged out");
    for (const std::string& name : relog_plugins())
        plugins::unload(name);
}

// boot.txt again, plugins first as at a start; a plugin that stayed loaded isn't loaded twice
void load_for_login()
{
    log::write(L"Addons: %hs is in: scripts\\boot.txt runs again ([addons] reload.login)", game::local_player_name().c_str());
    const size_t from = g_script_lines.size();
    run_script(boot_name(), true, Lines::Plugins);
    const auto stayed = [](const ScriptLine& line) {
        const std::vector<std::string> names = plugin_load_names(line.line);
        return !names.empty() && std::all_of(names.begin(), names.end(), &plugin_loaded);
    };
    const auto first = g_script_lines.begin() + static_cast<std::ptrdiff_t>(from);
    g_script_lines.erase(std::remove_if(first, g_script_lines.end(), stayed), g_script_lines.end());
    run_script(boot_name(), true, Lines::Rest);
    queue_after("//keybinds apply");
}

// Once a frame, on the game's thread
void relog_frame()
{
    if (g_boot_pending) // no character yet since the game started
        return;
    const std::uint32_t id = game::local_player_name().empty() ? 0 : game::local_player_id();
    const relog::Step step = g_relog.step({GetTickCount64(), id, packets::zoning(id != 0), logout_packet()});
    if (step == relog::Step::None)
        return;
    if (step == relog::Step::Entered) {
        if (g_relog_unloaded)
            load_for_login();
        g_relog_unloaded = false;
    } else if (g_settings_ini.empty() || GetPrivateProfileIntW(L"addons", L"reload.login", 1, g_settings_ini.c_str()) != 0) {
        g_relog_unloaded = true;
        unload_for_logout();
    }
}
