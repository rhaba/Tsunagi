// VanaCore kept up to date where VanaCoreInstaller.exe put it (its unins000.dat beside the app; a zip's VanaCore is left
// alone), as the app opens, nothing to press: the glass bar says "Checking for updates" in place of the profile and START; a
// newer published release than the installed VanaCore.Core.dll has its VanaCoreInstaller.exe downloaded (a bar), checked
// (update_check.h: signed with Tsunagi's own key) and run silently over this folder (the player's settings, profiles and boot.txt kept,
// as any install over an install), then the profile and START come back with the new version in the head.
//
// No VanaCore.exe beside the app at all (the app on its own, a developer's build): the newest release installed into the
// app's folder the same way ("Getting VanaCore"), which is then the installer's and kept up to date as above.
//
// A version picked in Settings ([app] vanacore.version, "" Auto) is kept in place of the newest: its release's installer is run
// whenever the installed VanaCore isn't that version, older or newer, as the app opens and straight after the pick. Every
// release since 0.9.10 has one. The installer adds and overwrites, never deletes, so a newer version's own new files stay.
//
// The installer replaces VanaCoreApp.exe and .dll too, which this app has open: they're moved aside first (VanaCoreApp.exe.old,
// VanaCoreApp.dll.old: Windows lets a running file be renamed, not written), so it never has to close the app; the new ones
// run from the next start. An app newer than the installer carries keeps its own: they go back over the
// installer's. A release that isn't signed downloads nothing: the app says it's out, for the player to
// get. Nothing here stops the player: anything that fails gives the profile and START back, with a line. SKIP does too.
//
// The update itself is update_run.cpp's; what's here is the window's side of it.

#include "home.h"

#include <shellapi.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "net.h"
#include "update_run.h"
#include "version.h"
#include "../../src/core/folders_make.h" // (a fresh install's addon and plugin folders, as home.cpp makes them)

namespace vcapp {

namespace {

constexpr std::uint32_t kUpdateColour = 0xF3DE9C; // the bar's line: the head's light yellow

const wchar_t* agent()
{
    return L"TsunagiApp/" L"" VCAPP_DLL_VERSION_STR;
}

bool exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

} // namespace

// VanaCore's update when this folder is the installer's or has no VanaCore (else it's left alone), then the bundled addons'
void Home::check_update()
{
    // last update's moved-aside exe (the DLL's .old stays: VanaCoreApp.exe goes back to it when a new DLL won't load)
    DeleteFileW((dir_ + L"\\TsunagiApp.exe.old").c_str());
    start_updates(updates_vanacore());
}

bool Home::updates_vanacore() const
{
    return game_.empty() || (!vanacore_.empty() && exists(dir_ + L"\\unins000.dat"));
}

std::wstring Home::picked_version() const
{
    std::wstring v = ini_get(L"app", L"vanacore.version");
    v.erase(0, v.find_first_not_of(L" \tvV"));
    v.erase(v.find_last_not_of(L" \t") + 1);
    return _wcsicmp(v.c_str(), L"auto") == 0 ? std::wstring() : v;
}

// Auto (the newest named once it's known), then every VanaCore with an installer, newest first, the installed one marked
std::vector<Home::Choice> Home::vanacore_choices() const
{
    std::vector<std::wstring> versions;
    News::Stage stage;
    {
        std::lock_guard<std::mutex> lock(news_->mutex);
        versions = news_->versions;
        stage = news_->stage;
    }
    std::vector<Choice> out{{L"", versions.empty() ? L"Auto" : L"Auto (newest: v" + versions.front() + L")"}};
    if (versions.empty()) {
        out.push_back({L"", stage == News::kFailed ? L"Couldn't get the versions from GitHub" : L"Getting the versions\x2026", false, true});
    } else {
        out.push_back({L"", L"", true});
        for (const std::wstring& v : versions)
            out.push_back({v, L"v" + v + (same_version(v, vanacore_) ? L" (installed)" : L"")});
    }
    const std::wstring now = picked_version();
    if (!now.empty() && std::none_of(versions.begin(), versions.end(), [&](const std::wstring& v) { return _wcsicmp(v.c_str(), now.c_str()) == 0; }))
        out.push_back({now, L"v" + now});
    return out;
}

// A version picked (or Auto): written to the App's vanacore.ini, and installed now unless VanaCore's being updated already
// (then as the app next opens)
void Home::pick_version(const std::wstring& version)
{
    if (_wcsicmp(version.c_str(), picked_version().c_str()) == 0)
        return;
    ini_set(L"app", L"vanacore.version", version.empty() ? nullptr : &version);
    bool busy;
    {
        std::lock_guard<std::mutex> lock(update_->mutex);
        busy = update_->stage == Update::kChecking || update_->stage == Update::kDownloading || update_->stage == Update::kInstalling;
    }
    if (updates_vanacore() && !busy)
        start_updates(true, false);
}

// Both in the background, one after the other (`vanacore` false: the bundled addons only; `addons` false: VanaCore only)
void Home::start_updates(bool vanacore, bool addons)
{
    if (addons)
        bundled_->busy = true;
    const std::wstring picked = picked_version();
    if (vanacore) {
        std::lock_guard<std::mutex> lock(update_->mutex);
        update_->stage = Update::kChecking;
        update_->fresh = game_.empty();
        update_->note.clear();
        update_->skip = false;
        update_->applied = false;
        update_->picked = !picked.empty();
    }
    std::thread([vanacore, addons, picked, wanted = wanted_addons(), update = update_, bundled = bundled_, installed = vanacore_, dir = dir_, window = window_] {
        if (vanacore)
            update_vanacore(update, update->fresh, installed, picked, dir, window);
        if (addons)
            run_bundled(bundled, dir, wanted, window);
    }).detach();
}

// The whole update of Tsunagi (the updates' thread, update_run.cpp): to the newest, or to the version `picked` ("" Auto)
void Home::update_vanacore(const std::shared_ptr<Update>& state, bool fresh, const std::wstring& installed, const std::wstring& picked,
                           const std::wstring& dir, HWND window)
{
    net::Http http(agent());
    update::Job job{dir, installed, picked, fresh};
    job.get = [&http](const std::wstring& url, const wchar_t* accept, std::size_t most, std::string& body, const update::Going& going) {
        return http.get(url, accept, most, body, going);
    };
    job.stage = [&](Update::Stage stage, const std::wstring& note, const std::wstring& version) {
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            state->stage = stage;
            state->note = note;
            if (!version.empty())
                state->version = version;
        }
        PostMessageW(window, ui::kRedraw, 0, 0);
    };
    job.progress = [&](float share) {
        state->progress = share;
        PostMessageW(window, ui::kRedraw, 0, 0);
    };
    job.going = [&] { return IsWindow(window) != FALSE && !state->skip; }; // (the app closed, or SKIP: stop)
    update::run(job);
}

// The update's line and bar in the glass bar while it runs (true: the footer's account and START hidden); after it, a line
// under them only when it failed (done: the head's UP TO DATE pill), at the glass's `bottom`, `mid` moved up to make room
bool Home::draw_update(float x, float w, float bottom, float& mid)
{
    const float cx = x + w / 2; // (the glass bar's middle: right of the server rail)
    std::wstring line;
    Update::Stage stage;
    {
        std::lock_guard<std::mutex> lock(update_->mutex);
        stage = update_->stage;
        line = stage == Update::kChecking      ? (update_->fresh ? L"Getting Tsunagi\x2026" : L"Checking for updates\x2026")
               : stage == Update::kDownloading ? L"Downloading Tsunagi " + update_->version + L"\x2026"
               : stage == Update::kInstalling  ? L"Installing Tsunagi " + update_->version + L"\x2026"
                                               : update_->note;
    }
    bool busy = stage == Update::kChecking || stage == Update::kDownloading || stage == Update::kInstalling;
    bool failed = stage == Update::kFailed;
    float share = stage == Update::kDownloading ? update_->progress.load() : stage == Update::kInstalling ? kShareBusy : -1.0f;
    if (!busy) { // (VanaCore's done: the bundled addons)
        bool addon_failed = false;
        busy = bundled_->busy;
        const std::wstring addons = bundled_line(share, addon_failed);
        if (busy || (line.empty() && addon_failed))
            line = addons, failed = addon_failed;
    }
    if (busy) {
        constexpr float bw = 300;
        const bool bar = share >= 0; // (the download's share; a marquee while it installs)
        canvas_.text_centred(line, ui::Font::Body, cx, bar ? mid - 10 : mid, ui::rgb(ui::pal::white));
        if (share >= kShareBusy) {
            canvas_.marquee(cx - bw / 2, mid + 10, bw);
            SetTimer(window_, kMarqueeTimer, kMarqueeFrame, nullptr); // (drawn again then: home.cpp's WM_TIMER)
        } else if (bar) {
            canvas_.bar(cx - bw / 2, mid + 10, bw, share);
            if (stage == Update::kDownloading) // (over a hundred MB: a slow line needn't wait for it to play)
                draw_skip(cx + bw / 2 + 24, mid + 10);
        }
        return true;
    }
    if (!line.empty()) {
        mid -= 8;
        canvas_.text_centred(line, ui::Font::Small, cx, bottom - 11, ui::rgb(failed ? ui::pal::rose : kUpdateColour));
    }
    return false;
}

// SKIP beside the download's bar: START comes back, and the update is there again the next time the App opens
void Home::draw_skip(float x, float mid)
{
    const std::wstring text = L"SKIP";
    const D2D1_RECT_F r = D2D1::RectF(x, mid - 13, x + canvas_.text_width(text, ui::Font::Label) + 28, mid + 13);
    canvas_.outline(r.left, r.top, r.right - r.left, r.bottom - r.top, 13, ui::rgb(ui::pal::white, hover_ == kUpdateSkip ? 0.7f : 0.35f));
    canvas_.text_centred(text, ui::Font::Label, (r.left + r.right) / 2, mid, ui::rgb(ui::pal::white));
    hits_.add(kUpdateSkip, r);
    tip(kUpdateSkip, L"Play now. It's downloaded the next time you open Tsunagi");
}

bool Home::up_to_date() const
{
    std::lock_guard<std::mutex> lock(update_->mutex);
    return update_->stage == Update::kCurrent || update_->stage == Update::kDone;
}

bool Home::updating() const
{
    if (bundled_->busy)
        return true;
    std::lock_guard<std::mutex> lock(update_->mutex);
    return update_->stage == Update::kChecking || update_->stage == Update::kDownloading || update_->stage == Update::kInstalling;
}

// After an update: the head's version read again from the new VanaCore.Core.dll; after a fresh install, START's VanaCore.exe
// and the addon and plugin folders too
void Home::updated()
{
    bool fresh = false;
    {
        std::lock_guard<std::mutex> lock(update_->mutex);
        if (update_->stage != Update::kDone || update_->applied)
            return;
        update_->applied = true;
        fresh = update_->fresh;
    }
    reload_version();
    if (fresh && exists(dir_ + L"\\Tsunagi.exe")) {
        game_ = dir_ + L"\\Tsunagi.exe";
        vanacore::folders::make(dir_, [](const std::wstring&) {});
        vanacore::folders::make_pivot(dir_, ini_);
    }
}

} // namespace vcapp
