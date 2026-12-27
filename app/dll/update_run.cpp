#include "update_run.h"

#include <windows.h>

#include <shellapi.h>

#include <algorithm>
#include <cwctype>
#include <vector>

#include "home.h" // (product_version)
#include "net.h"
#include "update_check.h"
#include "version.h"
#include "../../src/shared/vanacore/log_file.hpp" // (logs\vanacore.log, as VanaCore.exe and the game write it)

namespace vcapp {

namespace {

constexpr wchar_t kLatest[] = L"https://api.github.com/repos/" VCAPP_GITHUB_REPO L"/releases/latest";
constexpr wchar_t kTag[] = L"https://api.github.com/repos/" VCAPP_GITHUB_REPO L"/releases/tags/v"; // + the version picked
constexpr std::size_t kMostJson = 4u << 20, kMostManifest = 1024, kMostSetup = 512u << 20;
constexpr int kTries = 3; // at the installer's download
constexpr ULONGLONG kCrawlTime = 10 * 1000; // ms in which less than kCrawl came (50 KB a second): that connection is let go
constexpr std::size_t kCrawl = 512u << 10;
constexpr DWORD kMostInstall = 5 * 60 * 1000; // ms the installer has

// "0.9.11" (a leading v allowed) into its three numbers; false when it isn't one
bool parse(const std::wstring& text, unsigned (&v)[3])
{
    std::size_t at = !text.empty() && (text[0] == L'v' || text[0] == L'V') ? 1 : 0;
    for (int i = 0; i < 3; ++i) {
        if (at >= text.size() || !iswdigit(text[at]))
            return false;
        v[i] = 0;
        while (at < text.size() && iswdigit(text[at]))
            v[i] = v[i] * 10 + static_cast<unsigned>(text[at++] - L'0');
        if (i < 2 && (at >= text.size() || text[at++] != L'.'))
            return false;
    }
    return true;
}

bool parse_ok(const std::wstring& text)
{
    unsigned v[3] = {};
    return parse(text, v);
}

// A JSON string's value after `"key":` from `from` on, "" when there's none; `end` where it stopped
std::string json_string(const std::string& body, const char* key, std::size_t from, std::size_t* end = nullptr)
{
    const std::string quoted = std::string("\"") + key + "\"";
    std::size_t at = body.find(quoted, from);
    if (at == std::string::npos)
        return {};
    at = body.find_first_not_of(" \t\r\n:", at + quoted.size());
    if (at == std::string::npos || body[at] != '"')
        return {};
    std::string value;
    for (++at; at < body.size() && body[at] != '"'; ++at) {
        if (body[at] == '\\' && at + 1 < body.size())
            ++at;
        value += body[at];
    }
    if (end != nullptr)
        *end = at;
    return value;
}

bool exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// The installer's log, kept beside it (VanaCoreInstaller-<version>.log in %TEMP%\VanaCore, the installer deleted after)
std::wstring setup_log(const std::wstring& setup)
{
    return setup.substr(0, setup.size() - 4) + L".log"; // (".exe" to ".log")
}

// A line in <dir>\logs\vanacore.log, the one VanaCore.exe and the game write (appended to, as they do)
void log_line(const std::wstring& dir, const std::wstring& message)
{
    vanacore::LogFile file;
    file.open(dir);
    file.write(L"Tsunagi App: " + message);
    file.close();
}

// What the installer's exit code means (Inno Setup's codes; -1 is run_setup's own)
const wchar_t* setup_code(long code)
{
    switch (code) {
    case -1: return L"it couldn't be started, or took over 5 minutes";
    case 1: return L"it couldn't start up";
    case 2: return L"cancelled before installing";
    case 3: return L"a fatal error getting ready to install";
    case 4: return L"a fatal error while installing";
    case 5: return L"stopped partway: a file it couldn't write (in use, or no permission)";
    case 6: return L"it was ended by another program";
    case 7: case 8: return L"it found it couldn't install here";
    default: return L"unknown";
    }
}

// The lines of a failed install's log that say why: the file it was on when it went wrong, then the error, exception,
// failed and abort lines (Inno's own time in front of each cut: vanacore.log's is enough). None when there's no log.
std::vector<std::wstring> setup_failure(const std::wstring& log)
{
    constexpr std::size_t kMostLines = 12;
    std::vector<std::wstring> out;
    const HANDLE h = CreateFileW(log.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    std::string data;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (4 << 20)) {
        data.resize(static_cast<std::size_t>(size.QuadPart));
        DWORD got = 0;
        if (!ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &got, nullptr))
            got = 0;
        data.resize(got);
    }
    CloseHandle(h);
    if (data.compare(0, 3, "\xEF\xBB\xBF") == 0)
        data.erase(0, 3);
    std::wstring file; // (the last "Dest filename:" seen)
    bool named = false;
    for (std::size_t at = 0; at < data.size() && out.size() < kMostLines;) {
        std::size_t end = data.find('\n', at);
        if (end == std::string::npos)
            end = data.size();
        std::wstring line = net::wide(data.substr(at, end - at));
        at = end + 1;
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' '))
            line.pop_back();
        if (line.size() > 26 && line[4] == L'-' && line[13] == L':') { // ("2026-12-09 10:00:00.123   ")
            const std::size_t text = line.find_first_not_of(L' ', 23);
            line = text == std::wstring::npos ? std::wstring() : line.substr(text);
        }
        if (line.compare(0, 14, L"Dest filename:") == 0) {
            const std::size_t name = line.find_first_not_of(L' ', 14);
            file = name == std::wstring::npos ? std::wstring() : line.substr(name);
            continue;
        }
        std::wstring lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
        if (lower.find(L"error") == std::wstring::npos && lower.find(L"exception") == std::wstring::npos &&
            lower.find(L"failed") == std::wstring::npos && lower.find(L"abort") == std::wstring::npos)
            continue;
        if (!named && !file.empty())
            out.push_back(L"on the file " + file);
        named = true;
        out.push_back(line);
    }
    return out;
}

// `setup` run silently over `dir` and waited for: its exit code (0: installed), -1 when it couldn't be run. It writes
// setup_log(setup): a failed install's file and Windows error are in it
long run_setup(const std::wstring& setup, const std::wstring& dir)
{
    const std::wstring log = setup_log(setup);
    const std::wstring args =
        L"/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /NOCLOSEAPPLICATIONS \"/DIR=" + dir + L"\" \"/LOG=" + log + L"\"";
    SHELLEXECUTEINFOW info{sizeof info};
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpFile = setup.c_str();
    info.lpParameters = args.c_str();
    info.nShow = SW_HIDE;
    if (!ShellExecuteExW(&info) || info.hProcess == nullptr)
        return -1;
    DWORD code = static_cast<DWORD>(-1);
    if (WaitForSingleObject(info.hProcess, kMostInstall) != WAIT_OBJECT_0 || !GetExitCodeProcess(info.hProcess, &code))
        code = static_cast<DWORD>(-1);
    CloseHandle(info.hProcess);
    return static_cast<long>(code);
}

// The address of the release's file called `name`, "" when it has none (`body`: the release as GitHub gives it)
std::wstring asset_url(const std::string& body, const std::string& name)
{
    const std::string end = "/" + name;
    for (std::size_t at = 0;;) {
        const std::string u = json_string(body, "browser_download_url", at, &at);
        if (u.empty())
            return {};
        if (u.size() > end.size() && u.compare(u.size() - end.size(), std::string::npos, end) == 0)
            return net::wide(u);
    }
}

// `setup` (checked, and held open meanwhile) run over `dir`, this app's own two files moved aside for the installer's and
// back again when it fails and left none
long install(const std::wstring& setup, const std::wstring& dir)
{
    static const wchar_t* const kOwn[] = {L"\\TsunagiApp.exe", L"\\TsunagiApp.dll"};
    for (const wchar_t* f : kOwn)
        MoveFileExW((dir + f).c_str(), (dir + f + L".old").c_str(), MOVEFILE_REPLACE_EXISTING);
    const long code = run_setup(setup, dir);
    // the two back over the installer's when this app is newer than the one it carries (an older version picked brings the
    // App of its day)
    const bool keep_own = version_newer(product_version(dir + L"\\TsunagiApp.dll.old"), product_version(dir + L"\\TsunagiApp.dll"));
    for (const wchar_t* f : kOwn)
        if (keep_own || !exists(dir + f))
            MoveFileExW((dir + f + L".old").c_str(), (dir + f).c_str(), MOVEFILE_REPLACE_EXISTING);
    return code;
}

} // namespace

// both versions, and the same one
bool same_version(const std::wstring& a, const std::wstring& b)
{
    unsigned x[3] = {}, y[3] = {};
    return parse(a, x) && parse(b, y) && x[0] == y[0] && x[1] == y[1] && x[2] == y[2];
}

bool version_newer(const std::wstring& a, const std::wstring& b)
{
    unsigned x[3] = {}, y[3] = {};
    if (!parse(a, x) || !parse(b, y))
        return false;
    for (int i = 0; i < 3; ++i)
        if (x[i] != y[i])
            return x[i] > y[i];
    return false;
}

// This folder's VanaCore in use (its VanaCore.exe running, or VanaCore.Core.dll in a game): the files the update replaces.
// Another install's game (a developer's build) doesn't count. Opened for writing (nothing's written): a program or DLL
// that's only loaded has no handle open on it, so reading it alone is never refused, and the installer's delete is
// (LuaCore.dll, error 5, in a PlayOnline left running).
bool vanacore_in_use(const std::wstring& dir)
{
    for (const wchar_t* f : {L"\\Tsunagi.exe", L"\\VanaCore.Core.dll", L"\\LuaCore.dll"}) {
        const HANDLE h = CreateFileW((dir + f).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
        else if (GetLastError() == ERROR_SHARING_VIOLATION)
            return true;
    }
    return false;
}

namespace update {

namespace {

// The installer into `data`, on a new connection when one drops or crawls: GitHub's now and then slows to almost nothing
// while the next one has it all in seconds. The last try takes whatever speed there is, for a line that's only slow.
bool download(const Job& job, const std::wstring& url, std::size_t size, std::string& data)
{
    for (int tries = 1; tries <= kTries && job.going(); ++tries) {
        if (tries > 1)
            log_line(job.dir, L"the installer's download stopped or crawled: try " + std::to_wstring(tries) + L" of " + std::to_wstring(kTries));
        job.progress(0);
        int shown = -1;
        ULONGLONG since = job.clock();
        std::size_t from = 0;
        const auto going = [&](std::size_t done, std::size_t total) {
            const int percent = total > 0 ? static_cast<int>(static_cast<std::uint64_t>(done) * 100 / total) : 0;
            if (percent != shown) {
                shown = percent;
                job.progress(static_cast<float>(percent) / 100.0f);
            }
            const ULONGLONG now = job.clock();
            if (now - since >= kCrawlTime) {
                if (tries < kTries && done - from < kCrawl && done < total)
                    return false;
                since = now;
                from = done;
            }
            return job.going();
        };
        if (job.get(url, L"application/octet-stream", size, data, going))
            return true;
    }
    return false;
}

} // namespace

void run(const Job& job)
{
    using Stage = Home::Update::Stage;
    const auto set = [&](Stage stage, const std::wstring& note = {}, const std::wstring& version = {}) {
        if (stage == Stage::kFailed) // (the player's line, in vanacore.log too)
            log_line(job.dir, note);
        job.stage(stage, note, version);
    };
    std::string body;
    if (!job.get(job.picked.empty() ? std::wstring(kLatest) : kTag + job.picked, L"application/vnd.github+json", kMostJson, body, nullptr))
        return set(Stage::kNone); // (offline, GitHub down, a version picked that isn't there any more: nothing said)
    const std::string tag_text = json_string(body, "tag_name", 0);
    const std::wstring tag = net::wide(tag_text);
    if (!parse_ok(tag))
        return set(Stage::kNone);
    // (the newest only when it's newer; a version picked whenever it isn't the one there)
    if (!job.fresh && (job.picked.empty() ? !version_newer(tag, job.installed) : same_version(tag, job.installed)))
        return set(Stage::kCurrent);
    const std::wstring url = asset_url(body, kSetup), signed_url = asset_url(body, kManifest);
    if (url.empty())
        return set(Stage::kNone); // (a release without its installer yet: next start)
    const std::wstring version = tag.substr(tag[0] == L'v' ? 1 : 0);
    const std::wstring name = L"Tsunagi " + version, is = name + (job.picked.empty() ? L" is out" : L" is picked");
    if (signed_url.empty()) // (a release from before they were signed, or one its maker couldn't sign)
        return set(Stage::kFailed, is + L": download its installer from GitHub");
    std::string text;
    if (!job.get(signed_url, L"application/octet-stream", kMostManifest, text, nullptr))
        return set(Stage::kFailed, L"Couldn't download " + name);
    Manifest manifest;
    if (!read_manifest(text, tag_text.substr(tag_text[0] == 'v' ? 1 : 0), manifest, job.key) || manifest.size > kMostSetup)
        return set(Stage::kFailed, name + L"'s installer isn't signed as it should be");
    if (vanacore_in_use(job.dir))
        return set(Stage::kFailed, is + L": close the game and open this again to " + (job.picked.empty() ? L"update" : L"change to it"));
    job.progress(0);
    set(Stage::kDownloading, {}, version);
    std::string data;
    if (!download(job, url, static_cast<std::size_t>(manifest.size), data))
        return job.going() ? set(Stage::kFailed, L"Couldn't download " + name) : set(Stage::kNone, name + L" is out: skipped for now");
    set(Stage::kInstalling); // (checked and saved first: the marquee for that too, not a bar short of full)
    if (!matches(data, manifest))
        return set(Stage::kFailed, name + L"'s installer isn't the one that was signed");
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring folder = std::wstring(temp) + L"Tsunagi", setup = folder + L"\\TsunagiInstaller-" + version + L".exe";
    CreateDirectoryW(folder.c_str(), nullptr);
    if (!net::write_file(setup, data))
        return set(Stage::kFailed, L"Couldn't save " + name + L"'s installer");
    data.clear();
    data.shrink_to_fit();
    // the saved file checked again, and held so that it's what runs
    const HANDLE held = open_checked(setup, manifest);
    if (held == INVALID_HANDLE_VALUE) {
        DeleteFileW(setup.c_str());
        return set(Stage::kFailed, name + L"'s installer changed after it was downloaded");
    }
    const long code = install(setup, job.dir);
    CloseHandle(held);
    DeleteFileW(setup.c_str());
    if (code != 0) {
        set(Stage::kFailed, L"Couldn't install " + name + L" (" + std::to_wstring(code) + L")");
        log_line(job.dir, L"the installer stopped with code " + std::to_wstring(code) + L": " + setup_code(code) + L". Its log: " + setup_log(setup));
        for (const std::wstring& line : setup_failure(setup_log(setup)))
            log_line(job.dir, L"  installer: " + line);
        return;
    }
    set(Stage::kDone);
}

} // namespace update

} // namespace vcapp
