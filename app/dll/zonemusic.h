#pragma once
// ZoneMusic, by MoonRise: an Ashita addon that has no licence to pass it on, so Tsunagi doesn't come with it. The Addons
// tab's Get ZoneMusic downloads it from its author's own repository instead (home_addons.cpp), as it was at the release
// below: each file is held to its SHA-256 here, and nothing is written unless all of them are right.

#include <string>

namespace vcapp::zonemusic {

inline constexpr wchar_t kVersion[] = L"2.0.7";
inline constexpr wchar_t kPage[] = L"github.com/OpMoonRise2/ZoneMusic-";

// It's in addons\ashita of Tsunagi's folder `dir`
bool installed(const std::wstring& dir);

// Downloaded into addons\ashita\zonemusic, and its helper into plugins\ashita (one there already is left): "" or why not.
// Slow: on a thread of its own.
std::wstring get(const std::wstring& dir);

} // namespace vcapp::zonemusic
