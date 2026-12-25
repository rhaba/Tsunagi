#pragma once
// The server directory (Add a server > Directory): res\server_directory.json, built into VanaCoreApp.dll as the RCDATA
// resource SERVER_DIRECTORY. What it says about a server (its host) also fills in what another launcher's install doesn't:
// whether its launcher signs in on its website, and that sign-in's button.

#include <string>
#include <vector>

namespace vcapp::directory {

struct Listing {
    std::wstring name, host, version, link, icon; // icon: "res:NAME", or "" (initials)
    bool own = false;                             // its launcher installs its own client (else the retail install)
    std::wstring signin, button;                  // its website sign-in's origin ("" none), its button's label
    std::wstring settings;                        // its launcher's settings file (JSON; "" none known)
    std::string key;                              // the client's folder in it ("settings.gameDirectory")
    std::vector<std::wstring> folders;            // where else the client may be
    std::wstring renderer;                        // the [graphics] renderer its settings start with ("" the game's own)
};

// The listings, in the file's order (read the first time)
const std::vector<Listing>& list();
// The listing for the server at `host` (its login), else nullptr
const Listing* find(const std::wstring& host);
// The folders on this PC its launcher may have put its client in, likeliest first (the launcher's settings read now); each is
// there, but the game may not be in it
std::vector<std::wstring> installed(const Listing& listing);
// The Sign In button's label for the server at `host`: its listing's, else "Sign In"
std::wstring button(const std::wstring& host);

} // namespace vcapp::directory
