// updatetest: Tsunagi App's update (app\dll\update_run.cpp, app\shared\update_check.cpp) run for real against made-up
// releases, in a folder of its own: no network, and no Tsunagi install touched. This program is its own installer: run with
// /DIR= it writes new files there, or fails with the code its copy ends in.
//
//   build.bat && updatetest.exe
//   updatetest.exe apply <folder> <version> <install>   the folder's real installer run over an installed Tsunagi, as an update
//                                        (release.yaml does it to the last release, on a machine of GitHub's)
//   updatetest.exe <folder> <version>    whether TsunagiUpdate.txt and TsunagiInstaller.exe there pass with the App's own key

#include "../../app/dll/update_run.h"

#include <bcrypt.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <vector>

#include "../../app/shared/net.h"

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")

// (home.cpp's: the test's App files say their version as text)
std::wstring vcapp::product_version(const std::wstring& path)
{
    std::ifstream in(path, std::ios::binary);
    const std::string s{std::istreambuf_iterator<char>(in), {}};
    return s.rfind("app ", 0) == 0 ? net::wide(s.substr(4)) : std::wstring();
}

namespace {

using namespace vcapp;
using Stage = Home::Update::Stage;

int failures = 0, checks = 0;

void check(bool ok, const char* what)
{
    ++checks;
    if (!ok)
        ++failures, std::printf("FAIL: %s\n", what);
}

std::string read(const std::wstring& path)
{
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

std::string hex(const unsigned char* p, std::size_t n)
{
    std::string s;
    char two[3];
    for (std::size_t i = 0; i < n; ++i)
        std::snprintf(two, sizeof two, "%02x", p[i]), s += two;
    return s;
}

// A key pair made for the test
struct Key {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_KEY_HANDLE pair = nullptr;
    std::string half;
    Key()
    {
        BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0);
        BCryptGenerateKeyPair(alg, &pair, 256, 0);
        BCryptFinalizeKeyPair(pair, 0);
        unsigned char blob[sizeof(BCRYPT_ECCKEY_BLOB) + 64] = {};
        ULONG size = 0;
        BCryptExportKey(pair, nullptr, BCRYPT_ECCPUBLIC_BLOB, blob, sizeof blob, &size, 0);
        half = hex(blob + sizeof(BCRYPT_ECCKEY_BLOB), 64);
    }
    std::string sign(const std::string& text) const
    {
        const std::string digest = net::sha256_hex(text);
        unsigned char d[32], sig[64];
        for (int i = 0; i < 32; ++i)
            d[i] = static_cast<unsigned char>(std::stoul(digest.substr(i * 2, 2), nullptr, 16));
        ULONG size = 0;
        BCryptSignHash(pair, nullptr, d, 32, sig, 64, &size, 0);
        return hex(sig, 64);
    }
};

std::string lines(const std::string& version, const std::string& setup)
{
    return "Tsunagi update\nversion " + version + "\nfile TsunagiInstaller.exe\nsize " + std::to_string(setup.size()) + "\nsha256 " +
           net::sha256_hex(setup) + "\n";
}

std::string manifest(const Key& key, const std::string& version, const std::string& setup)
{
    const std::string text = lines(version, setup);
    return text + "signature " + key.sign(text) + "\n";
}

struct Result {
    std::vector<Stage> stages;
    std::wstring note;
    bool setup_asked = false; // the installer's download begun
    int tries = 0;            // how many times
    Stage last() const { return stages.empty() ? Stage::kNone : stages.back(); }
};

struct Release {
    std::string tag = "v1.0.2", text, setup;
    bool has_text = true, drops = false; // (drops: the connection goes partway through the installer)
    bool stop = false;                   // SKIP pressed
    int bad_tries = 0;                   // the first tries at the installer that drop
    int slow_tries = 0;                  // the first tries that crawl: an eighth of it every 11 s
};

const std::wstring kLatest = L"https://api.github.com/repos/rhaba/Tsunagi/releases/latest";
std::wstring folder;

void put(const std::wstring& name, const std::string& data)
{
    net::write_file(folder + name, data);
}

Result go(const Release& r, const Key& key, const std::wstring& installed = L"1.0.1", const std::wstring& picked = {})
{
    put(L"\\Tsunagi.exe", "game 1"), put(L"\\TsunagiApp.exe", "app 0.1.0"), put(L"\\TsunagiApp.dll", "app 0.1.27");
    put(L"\\vanacore.ini", "the player's");
    const std::string at = "https://github.com/rhaba/Tsunagi/releases/download/" + r.tag + "/";
    std::string json = "{\"tag_name\":\"" + r.tag + "\",\"assets\":[{\"browser_download_url\":\"" + at + "TsunagiInstaller.exe\"}";
    if (r.has_text)
        json += ",{\"browser_download_url\":\"" + at + "TsunagiUpdate.txt\"}";
    json += "]}";
    Result out;
    ULONGLONG clock = 1000;
    update::Job job{folder, installed, picked, false};
    job.clock = [&] { return clock; };
    job.key = key.half.c_str();
    job.get = [&](const std::wstring& url, const wchar_t*, std::size_t most, std::string& body, const update::Going& going) {
        const bool release = url == (picked.empty() ? kLatest : L"https://api.github.com/repos/rhaba/Tsunagi/releases/tags/v" + picked);
        const bool setup = url == net::wide(at + "TsunagiInstaller.exe");
        if (!release && !setup && url != net::wide(at + "TsunagiUpdate.txt"))
            return false;
        body = release ? json : setup ? r.setup : r.text;
        out.setup_asked = out.setup_asked || setup;
        out.tries += setup ? 1 : 0;
        if (setup && out.tries <= r.slow_tries)
            for (std::size_t i = 1; i < 8; ++i) {
                clock += 11000;
                if (!going(body.size() * i / 8, body.size()))
                    return false;
            }
        if (setup && out.tries <= r.bad_tries)
            return false;
        if (body.size() > most || (setup && going && !going(body.size() / 2, body.size())))
            return false;
        return !(setup && r.drops) && (!going || going(body.size(), body.size()));
    };
    job.stage = [&](Stage s, const std::wstring& note, const std::wstring&) { out.stages.push_back(s), out.note = note; };
    job.progress = [](float) {};
    job.going = [&] { return !r.stop; };
    update::run(job);
    return out;
}

// nothing in the folder changed
bool untouched()
{
    return read(folder + L"\\Tsunagi.exe") == "game 1" && read(folder + L"\\TsunagiApp.exe") == "app 0.1.0" &&
           read(folder + L"\\TsunagiApp.dll") == "app 0.1.27" && read(folder + L"\\vanacore.ini") == "the player's";
}

// This program as the installer
int installer(const std::wstring& args)
{
    const std::size_t at = args.find(L"/DIR=") + 5;
    const std::wstring dir = args.substr(at, args.find(L'"', at) - at);
    wchar_t self[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    const std::string me = read(self);
    if (me.size() > 5 && me.compare(me.size() - 5, 5, "FAIL5") == 0)
        return 5;
    // (checked and held by the App: nobody can swap this file while it runs)
    const HANDLE h = CreateFileW(self, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    const bool renamed = MoveFileW(self, (std::wstring(self) + L".x").c_str()) != FALSE;
    net::write_file(dir + L"\\held.txt", h == INVALID_HANDLE_VALUE && !renamed ? "yes" : "no");
    net::write_file(dir + L"\\Tsunagi.exe", "game 2");
    net::write_file(dir + L"\\TsunagiApp.exe", "app 0.1.1");
    net::write_file(dir + L"\\TsunagiApp.dll", "app 0.1.28");
    return 0;
}

std::string narrow(const std::wstring& text)
{
    std::string s;
    for (const wchar_t c : text)
        s += static_cast<char>(c);
    return s;
}

int verify(const std::wstring& dir, const std::string& version)
{
    update::Manifest m;
    const bool text = update::read_manifest(read(dir + L"\\TsunagiUpdate.txt"), version, m);
    const HANDLE h = text ? update::open_checked(dir + L"\\TsunagiInstaller.exe", m) : INVALID_HANDLE_VALUE;
    std::printf("TsunagiUpdate.txt: %s\nTsunagiInstaller.exe: %s\n", text ? "good" : "BAD", h != INVALID_HANDLE_VALUE ? "good" : "BAD");
    return h != INVALID_HANDLE_VALUE ? 0 : 1;
}

// A real installer over a real install, signed with a key made here
int apply(const std::wstring& dir, const std::string& version, const std::wstring& install)
{
    const Key key;
    const std::string setup = read(dir + L"\\TsunagiInstaller.exe"), text = manifest(key, version, setup);
    const std::string at = "https://github.com/rhaba/Tsunagi/releases/download/v" + version + "/";
    const std::string json = "{\"tag_name\":\"v" + version + "\",\"assets\":[{\"browser_download_url\":\"" + at +
                             "TsunagiInstaller.exe\"},{\"browser_download_url\":\"" + at + "TsunagiUpdate.txt\"}]}";
    Stage last = Stage::kNone;
    update::Job job{install, L"0.0.1", {}, false};
    job.key = key.half.c_str();
    job.get = [&](const std::wstring& url, const wchar_t*, std::size_t, std::string& body, const update::Going&) {
        body = url == kLatest ? json : url == net::wide(at + "TsunagiUpdate.txt") ? text : setup;
        return true;
    };
    job.stage = [&](Stage s, const std::wstring& note, const std::wstring&) { last = s, std::printf("stage %d %ls\n", static_cast<int>(s), note.c_str()); };
    job.progress = [](float) {};
    job.going = [] { return true; };
    update::run(job);
    return last == Stage::kDone ? 0 : 1;
}

void manifests(const Key& key, const std::string& setup)
{
    const std::string good = manifest(key, "1.0.2", setup);
    update::Manifest m;
    const auto reads = [&](const std::string& text, const char* v = "1.0.2") { return update::read_manifest(text, v, m, key.half.c_str()); };
    check(reads(good) && m.size == setup.size() && update::matches(setup, m), "a signed manifest reads, and its installer matches");
    check(!update::matches(setup + "x", m) && !update::matches("", m), "another installer doesn't match");
    check(!update::matches("", update::Manifest{}), "an empty manifest matches nothing");
    check(!reads(good, "1.0.3"), "an older release's manifest isn't a newer one's");
    int taken = 0;
    for (std::size_t i = 0; i < good.size(); ++i) {
        std::string bad = good;
        bad[i] = static_cast<char>(bad[i] ^ 1);
        taken += reads(bad) ? 1 : 0;
        taken += reads(good.substr(0, i)) ? 1 : 0;
    }
    check(taken == 0, "no single changed letter, or a cut, is taken");
    check(!reads(good + "x") && !reads(good + "\n") && !reads("") && !reads("\n" + good), "nor anything added");
    check(!reads(lines("1.0.2", setup)) && !reads(lines("1.0.2", setup) + "signature \n"), "nor one that isn't signed");
    check(!reads(lines("1.0.2", setup) + "signature " + std::string(128, '0') + "\n"), "nor a signature of zeros");
    check(!update::read_manifest(good, "1.0.2", m), "another key's isn't Tsunagi's");
}

void updates(const Key& key, const std::string& self)
{
    const Release good{"v1.0.2", manifest(key, "1.0.2", self), self};
    Result r = go(good, key);
    check(r.stages == std::vector<Stage>{Stage::kDownloading, Stage::kInstalling, Stage::kDone}, "a signed release installs");
    check(read(folder + L"\\Tsunagi.exe") == "game 2" && read(folder + L"\\TsunagiApp.dll") == "app 0.1.28", "its files are in place");
    check(read(folder + L"\\vanacore.ini") == "the player's", "the player's own stay");
    check(read(folder + L"\\held.txt") == "yes", "the installer couldn't be changed or moved while it ran");
    check(go(good, key, L"1.0.2").last() == Stage::kCurrent && untouched(), "the same version: up to date");
    check(go(good, key, L"1.1.0").last() == Stage::kCurrent && untouched(), "an older release: never installed over a newer one");
    check(go(good, key, L"1.1.0", L"1.0.2").last() == Stage::kDone, "unless it's the version picked");

    Release bad = good;
    bad.setup[bad.setup.size() / 2] ^= 1;
    r = go(bad, key);
    check(r.last() == Stage::kFailed && untouched(), "a changed installer isn't run");
    bad = good, bad.setup += "more";
    check(go(bad, key).last() == Stage::kFailed && untouched(), "nor a longer one");
    bad = good, bad.text = manifest(Key(), "1.0.2", self);
    r = go(bad, key);
    check(r.last() == Stage::kFailed && !r.setup_asked && untouched(), "signed with another key: not even downloaded");
    bad = good, bad.text = manifest(key, "1.0.1", self);
    r = go(bad, key);
    check(r.last() == Stage::kFailed && !r.setup_asked && untouched(), "an old release's signed file on a new one: turned down");
    bad = good, bad.has_text = false;
    r = go(bad, key);
    check(r.last() == Stage::kFailed && !r.setup_asked && r.note.find(L"download its installer from GitHub") != std::wstring::npos && untouched(),
          "an unsigned release: the player is told");
    bad = good, bad.drops = true;
    r = go(bad, key);
    check(r.last() == Stage::kFailed && untouched(), "the connection dropped: nothing changed");
    check(r.tries == 3, "after three tries");
    bad = good, bad.bad_tries = 2;
    r = go(bad, key);
    check(r.last() == Stage::kDone && r.tries == 3, "two tries dropped: the third installs");
    bad = good, bad.slow_tries = 1;
    r = go(bad, key);
    check(r.last() == Stage::kDone && r.tries == 2, "a download that crawls is let go, and the next one installs");
    bad = good, bad.slow_tries = 3;
    r = go(bad, key);
    check(r.last() == Stage::kDone && r.tries == 3, "a line that's only slow still gets it, on the last try");
    check(go(good, key).tries == 1, "a good one is asked for once");
    bad = good, bad.stop = true;
    r = go(bad, key);
    check(r.tries == 0, "SKIP isn't tried again");
    check(r.last() == Stage::kNone && r.note.find(L"skipped") != std::wstring::npos && untouched(), "SKIP: nothing changed");
    const std::string fails = self + "FAIL5";
    r = go({"v1.0.2", manifest(key, "1.0.2", fails), fails}, key);
    check(r.last() == Stage::kFailed && r.note.find(L"(5)") != std::wstring::npos && untouched(), "a failed install: the App's files back");

    put(L"\\Tsunagi.exe", "game 1");
    const HANDLE game = CreateFileW((folder + L"\\LuaCore.dll").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    r = go(good, key);
    check(r.last() == Stage::kFailed && !r.setup_asked && r.note.find(L"close the game") != std::wstring::npos && untouched(), "the game running: it waits");
    CloseHandle(game);
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    const std::wstring args = GetCommandLineW();
    if (args.find(L"/DIR=") != std::wstring::npos)
        return installer(args);
    if (argc == 3)
        return verify(argv[1], narrow(argv[2]));
    if (argc == 5 && std::wstring(argv[1]) == L"apply")
        return apply(argv[2], narrow(argv[3]), argv[4]);
    wchar_t temp[MAX_PATH] = {}, self[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    folder = std::wstring(temp) + L"tsunagi-updatetest-" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(folder.c_str(), nullptr);
    const Key key;
    const std::string me = read(self);
    manifests(key, me);
    updates(key, me);
    std::printf("updatetest: %d checks, %d failed (%ls)\n", checks, failures, folder.c_str());
    return failures == 0 ? 0 : 1;
}
