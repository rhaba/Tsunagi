"""rebrand.py: puts Tsunagi's name where VanaCore's is shown, in the code taken from VanaCore.

Tsunagi is a modified VanaCore, whose licence (LICENSING.md, 4) doesn't let a modified version go by its name. Run it again
after merging a newer VanaCore: it only changes what still says VanaCore, so a second run changes nothing.

  python tools/rebrand.py            changes the files, and lists them
  python tools/rebrand.py --check    changes nothing; exit 1 if there's something to change

Changed: what a player sees (the text in the code's strings, never its comments), and the names of the programs:
Tsunagi.exe, TsunagiApp.exe, TsunagiApp.dll and TsunagiInstaller.exe.
Kept, as other software goes by them: VanaCore.Core.dll and what it exports (plugins look for it), VanaCore.Dlss.exe,
vanacore.ini, addons\\vanacore, vanacore:// links, and the names of registry keys, saved logins and shared memory. An
addon's author stays as it is, as do the licences and notices.
"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
NAME = "Tsunagi"

# Not the name: a longer word (VanaCoreInstall), a file, project or kernel object (VanaCore.Core, VanaCore.sln), a login's key
BARE = re.compile(r"VanaCore(?!\w|\.[A-Z]|\.(?:sln|props|ico|ini|log)\b|/PlayOnline/)")
PROGRAMS = [
    (re.compile(r"VanaCoreApp(?= in |\.(?:exe|dll|Home|Splash)\b|/|-)"), NAME + "App"),
    (re.compile(r"VanaCoreInstaller"), NAME + "Installer"),
    (re.compile(r"VanaCore(?=\.(?:exe|AddonPackage)\b)"), NAME),
]

C_TOKENS = re.compile(r'//[^\n]*|/\*.*?\*/|R"(\w*)\(.*?\)\1"|\'(?:\\[^\n\']+|[^\'\\\n])\'|"(?:\\.|[^"\\\n])*"', re.S)
LUA_TOKENS = re.compile(r"--\[(=*)\[.*?\]\1\]|--[^\n]*|\[(=*)\[.*?\]\2\]|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)

CODE = ["src", "app", "addons/vanacore"]
NOT_CODE = ("/test/", "addons/vanacore/libs/ashita", "addons/vanacore/libs/windower", "addons/vanacore/libs/gamedata")
# whole files, comments too: what's shipped or shown as text, and what builds it
TEXT = ["src/core/VanaCore.Core.rc", "app/dll/VanaCoreApp.Dll.rc", "app/exe/VanaCoreApp.rc", "installer/vanacore.iss", "build-release.bat",
        ".github/workflows/app.yaml", ".github/workflows/installer.yaml", ".github/workflows/release.yaml",
        ".github/scripts/bundle_app.ps1", ".github/scripts/push_build.py", "vanacore.example.ini", "scripts/boot.txt",
        "docs/html/vanacore-addon-docs.html", "docs/one-time-password.md", "docs/reference.md", "app/README.md", "app/res/server_directory.json",
        "plugins/vanacore/README.md", "plugins/mods/README.md", "tools/polstart/polstart.ps1", "addons/vanacore/apiexplorer/README.md"]
TEXT_DIRS = ["docs/addons", "docs/plugins"]
# (file, what the line has): lines left alone
KEEP = [
    ("src/core/registry.cpp", 'is(parts[root - 2], L"VanaCore")'),  # HKCU\Software\VanaCore\Registry
]
CREDIT = re.compile(r"based on VanaCore|author\s*=|VanaCore by Vekien|CatsAndBoats/VanaCore")


def rename(text, paths=True):
    for pattern, name in PROGRAMS:
        text = pattern.sub(name, text)
    # (in code, \\VanaCore is a folder or a registry key; in a text file, the package's folder, renamed with the rest)
    return re.sub(r"(?<!\\\\)" + BARE.pattern, NAME, text) if paths else BARE.sub(NAME, text)


def kept(file, line):
    return CREDIT.search(line) or "#include" in line or any(file == f and what in line for f, what in KEEP)


def code(file, text):
    tokens = LUA_TOKENS if file.endswith(".lua") else C_TOKENS

    def one(match):
        token = match.group()
        if token.startswith(("//", "/*", "--")) or "VanaCore" not in token:
            return token
        start = text.rfind("\n", 0, match.start()) + 1
        end = text.find("\n", match.end())
        return token if kept(file, text[start:end if end >= 0 else None]) else rename(token)

    return tokens.sub(one, text)


def plain(file, text):
    return "".join(line if kept(file, line) else rename(line, False) for line in text.splitlines(keepends=True))


def files():
    listed = subprocess.check_output(["git", "-C", str(ROOT), "ls-files", "-z"], text=True, encoding="utf-8").split("\0")
    for f in listed:
        if f in TEXT or (f.endswith(".md") and any(f.startswith(d + "/") for d in TEXT_DIRS)):
            yield f, plain
        elif (f.endswith((".c", ".cpp", ".h", ".hpp", ".inc", ".lua")) and any(f.startswith(d + "/") for d in CODE)
              and not any(n in f for n in NOT_CODE)):
            yield f, code


def main():
    check, changed = "--check" in sys.argv[1:], []
    for f, how in files():
        path = ROOT / f
        raw = path.read_bytes()
        if b"VanaCore" not in raw:
            continue
        text = raw.decode("utf-8")
        new = how(f, text)
        if new != text:
            changed.append(f)
            if not check:
                path.write_bytes(new.encode("utf-8"))
    print("\n".join(changed))
    print(f"{len(changed)} files " + ("still to change" if check else "changed"))
    return 1 if check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
