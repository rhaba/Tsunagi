#pragma once
// The two files' versions, each its own: the DLL's goes up with every update, the exe's only when it has to change.
// Read by the .rc files (their version resource, which signing and Explorer show) and by the code.

#define VCAPP_EXE_VERSION_NUM 0, 1, 0, 0
#define VCAPP_EXE_VERSION_STR "0.1.0"
#define VCAPP_DLL_VERSION_NUM 0, 1, 27, 0
#define VCAPP_DLL_VERSION_STR "0.1.27"

// Where Tsunagi's releases are (.github/workflows/release.yaml), the App in them: the update checks ask it. Tsunagi's own,
// never VanaCore's: the App installs whatever is newest there over itself.
#define VCAPP_GITHUB_REPO L"rhaba/Tsunagi"
