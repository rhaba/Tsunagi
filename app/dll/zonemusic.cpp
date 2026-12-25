#include "zonemusic.h"
#include "net.h"
#include "version.h"

#include <iterator>

namespace vcapp::zonemusic {

namespace {

// The commit of its release v2.0.7-vanacore, whose zip has these same files
constexpr wchar_t kFrom[] = L"https://raw.githubusercontent.com/OpMoonRise2/ZoneMusic-/4b271397c933c4ed76ac9260eaac926c2482a5ec/";

struct File {
    const wchar_t* name;
    const char* sha256;
};
// (zonemusic.lua last: installed() goes by it)
constexpr File kFiles[] = {
    {L"ZMHelper.dll", "c9fb8a182a5667fa30e915d1d4bfb596e7ca8ad8b663129297e5b507853cffbd"},
    {L"zm_boss_ids.lua", "bded451cf7e5647f7e188040bb9299ef5c25cf86cd6bef1ca24833bd8020229e"},
    {L"zm_doctor.lua", "13f8ad088164b1a4c992ba4e46d9b189afd9c30e8d345908d21484975e2b37f5"},
    {L"zm_shadow.lua", "6a5b41281b7410ba36dfbbac73da0632a57bd095bb6efa9a72db83a99660547d"},
    {L"zm_testboss.lua", "dc8c2eb8fb66a8497d1ebde5d79b96676797defeb7d6b91472011568bfeba5a5"},
    {L"zm_ui.lua", "85b95b34f2945a79d3ae00a50d46ae81e402778d3050a3927b83074143a786c1"},
    {L"zonemusic.lua", "565bd9292299058b3189f34e7858bc193102fdd59a8614ce61e755d9508cf788"},
};
constexpr std::size_t kMost = 4 * 1024 * 1024; // a file's size at most

bool exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

} // namespace

bool installed(const std::wstring& dir)
{
    return exists(dir + L"\\addons\\ashita\\zonemusic\\zonemusic.lua");
}

std::wstring get(const std::wstring& dir)
{
    net::Http http(L"TsunagiApp/" VCAPP_DLL_VERSION_STR);
    std::string data[std::size(kFiles)];
    for (std::size_t i = 0; i < std::size(kFiles); ++i) {
        if (!http.get(std::wstring(kFrom) + kFiles[i].name, L"*/*", kMost, data[i], nullptr))
            return http.status() == 404 ? L"Its author has taken this version down" : L"GitHub couldn't be reached: try again in a while";
        if (net::sha256_hex(data[i]) != kFiles[i].sha256)
            return std::wstring(kFiles[i].name) + L" isn't the file it should be, so nothing was added";
    }
    const std::wstring plugins = dir + L"\\plugins\\ashita", addon = dir + L"\\addons\\ashita\\zonemusic";
    for (const std::wstring& folder : {dir + L"\\plugins", plugins, dir + L"\\addons", dir + L"\\addons\\ashita", addon})
        CreateDirectoryW(folder.c_str(), nullptr);
    for (std::size_t i = 0; i < std::size(kFiles); ++i) {
        const std::wstring path = (i == 0 ? plugins : addon) + L"\\" + kFiles[i].name;
        if (!(i == 0 && exists(path)) && !net::write_file(path, data[i]))
            return L"Tsunagi's folder can't be written to";
    }
    return L"";
}

} // namespace vcapp::zonemusic
