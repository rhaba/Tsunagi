#pragma once
// Tsunagi's update from start to finish, without the window: what's newest on GitHub, its signed file (update_check.h), the
// installer downloaded, checked and run. home_update.cpp gives it the network and shows how it's going; tools\updatetest
// runs it against made-up releases.

#include <cstddef>
#include <functional>
#include <string>

#include "home.h"
#include "update_check.h"

namespace vcapp {

// both versions, and the same one
bool same_version(const std::wstring& a, const std::wstring& b);

namespace update {

using Going = std::function<bool(std::size_t, std::size_t)>;

struct Job {
    std::wstring dir, installed, picked; // Tsunagi's folder, the version in it, the version picked ("" the newest)
    bool fresh = false;                  // no Tsunagi there yet
    // `url` into `body`, no more than `most` bytes (net::Http::get)
    std::function<bool(const std::wstring& url, const wchar_t* accept, std::size_t most, std::string& body, const Going& going)> get;
    std::function<void(Home::Update::Stage stage, const std::wstring& note, const std::wstring& version)> stage;
    std::function<void(float share)> progress; // the download's
    std::function<bool()> going;               // false: stop the download
    std::function<ULONGLONG()> clock = [] { return GetTickCount64(); }; // ms, for a download that crawls (the test has its own)
    const char* key = kPublicKey;
};

// The whole of it, on the caller's thread; how it ended is the last `stage`
void run(const Job& job);

} // namespace update

} // namespace vcapp
