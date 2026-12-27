#pragma once
// Whether a Tsunagi installer from a release may be run without asking: only one its TsunagiUpdate.txt names, and only when
// that file is signed with Tsunagi's own key (tools\sign_release.ps1; its private half isn't on GitHub). Someone who got into
// the repository could put up a release, but not one this takes. No code signing certificate is needed.

#include <windows.h>

#include <cstdint>
#include <string>

namespace vcapp::update {

inline constexpr char kManifest[] = "TsunagiUpdate.txt"; // the release's signed file
inline constexpr char kSetup[] = "TsunagiInstaller.exe"; // the installer it names

struct Manifest {
    std::uint64_t size = 0;
    std::string sha256; // lowercase hex
};

// Tsunagi's public key: the point's X then Y, in hex
extern const char* const kPublicKey;

// `text` (TsunagiUpdate.txt) read for `version` ("1.0.2"): false unless it is exactly as sign_release.ps1 writes it, signed
// with `key`'s other half, and for that version (an older release's signed file put on a newer one is turned down).
bool read_manifest(const std::string& text, const std::string& version, Manifest& out, const char* key = kPublicKey);

// Whether `data` is the installer the manifest names
bool matches(const std::string& data, const Manifest& manifest);

// The file at `path` opened and compared with the manifest, and kept open so nothing can change it until the handle is
// closed: INVALID_HANDLE_VALUE when it isn't that installer. Windows can still run it.
HANDLE open_checked(const std::wstring& path, const Manifest& manifest);

} // namespace vcapp::update
