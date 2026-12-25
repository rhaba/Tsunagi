// The server directory: res\server_directory.json (directory.h)
#include "directory.h"

#include "net.h"
#include "signin.h"
#include "../exe/json.h"

#include <algorithm>
#include <cstdio>

#include <windows.h>

namespace vcapp::directory {

namespace {

HMODULE module_self()
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&module_self), &module);
    return module;
}

// %VARIABLES% filled in
std::wstring filled(const std::wstring& path)
{
    wchar_t text[1024] = {};
    const DWORD n = path.empty() ? 0 : ExpandEnvironmentStringsW(path.c_str(), text, 1024);
    return n == 0 || n > 1024 ? L"" : text;
}

// A file of at most 1 MB, "" when it can't be read
std::string read_text(const std::wstring& path)
{
    std::string text;
    FILE* file = nullptr;
    if (path.empty() || _wfopen_s(&file, path.c_str(), L"rb") != 0 || file == nullptr)
        return text;
    char buffer[4096];
    for (std::size_t n; text.size() < (1u << 20) && (n = fread(buffer, 1, sizeof buffer, file)) > 0;)
        text.append(buffer, n);
    fclose(file);
    return text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text;
}

std::vector<Listing> load()
{
    std::vector<Listing> out;
    const HMODULE module = module_self();
    const HRSRC found = FindResourceW(module, L"SERVER_DIRECTORY", MAKEINTRESOURCEW(10)); // RT_RCDATA
    const HGLOBAL loaded = found != nullptr ? LoadResource(module, found) : nullptr;
    const char* bytes = loaded != nullptr ? static_cast<const char*>(LockResource(loaded)) : nullptr;
    json::Value v;
    if (bytes == nullptr || !json::parse(std::string(bytes, SizeofResource(module, found)), v))
        return out;
    for (const json::Value& s : v["servers"].items) {
        Listing l;
        l.name = net::wide(s["name"].str());
        l.host = net::wide(s["host"].str());
        if (l.name.empty() || l.host.empty())
            continue;
        l.version = net::wide(s["version"].str());
        l.link = net::wide(s["link"].str());
        l.icon = s["icon"].str().empty() ? L"" : L"res:" + net::wide(s["icon"].str());
        l.own = s["client"].str() == "own";
        l.signin = signin::origin_of(net::wide(s["signin"]["site"].str()));
        l.button = net::wide(s["signin"]["button"].str());
        l.settings = filled(net::wide(s["installed"]["settings"].str()));
        l.key = s["installed"]["key"].str();
        l.renderer = net::wide(s["renderer"].str());
        for (const json::Value& folder : s["installed"]["folders"].items)
            l.folders.push_back(filled(net::wide(folder.str())));
        out.push_back(std::move(l));
    }
    return out;
}

} // namespace

const std::vector<Listing>& list()
{
    static const std::vector<Listing> listings = load();
    return listings;
}

const Listing* find(const std::wstring& host)
{
    for (const Listing& l : list())
        if (!host.empty() && _wcsicmp(l.host.c_str(), host.c_str()) == 0)
            return &l;
    return nullptr;
}

std::vector<std::wstring> installed(const Listing& listing)
{
    std::vector<std::wstring> folders;
    json::Value settings;
    if (json::parse(read_text(listing.settings), settings)) {
        const json::Value* at = &settings;
        for (std::size_t from = 0; from <= listing.key.size();) {
            const std::size_t dot = std::min(listing.key.find('.', from), listing.key.size());
            at = &(*at)[listing.key.substr(from, dot - from).c_str()];
            from = dot + 1;
        }
        folders.push_back(net::wide(at->str()));
    }
    folders.insert(folders.end(), listing.folders.begin(), listing.folders.end());
    // (a folder on a drive of this PC's: a server that isn't answering would hold the App up)
    folders.erase(std::remove_if(folders.begin(), folders.end(), [](std::wstring& f) {
        while (!f.empty() && (f.back() == L'\\' || f.back() == L'/'))
            f.pop_back();
        const DWORD attributes = f.size() > 3 && f[1] == L':' ? GetFileAttributesW(f.c_str()) : INVALID_FILE_ATTRIBUTES;
        return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }), folders.end());
    return folders;
}

std::wstring button(const std::wstring& host)
{
    const Listing* l = find(host);
    return l != nullptr && !l->button.empty() ? l->button : L"Sign In";
}

} // namespace vcapp::directory
