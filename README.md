<p align="center">
  <img src="assets/banner.png" alt="Tsunagi" width="640">
</p>

<p align="center">
  <b>A launcher and client for FINAL FANTASY XI by Spongeh, based on <a href="https://github.com/CatsAndBoats/VanaCore">VanaCore</a>.</b>
</p>

**Removed to make it Phoenix-friendly:**

- **The AI (MCP) server**, which let AI tools read and write the game's memory, inject packets and run commands
- **Multi-account start**, which started several PlayOnline profiles one after another
- **Longer targeting**, which let you target characters as far away as they were drawn, even behind walls

**Phoenix XI staff:** [the review page](docs/phoenix-review.md) covers what was removed, what Tsunagi sends to the server, and
the features to say yes or no to. Phoenix XI hasn't approved Tsunagi yet.

## Watch how it works

[![Watch the Tsunagi video](https://i.ytimg.com/vi/d9uAtOrVJkQ/hqdefault.jpg)](https://youtu.be/d9uAtOrVJkQ)

## Download

> **Tsunagi is a modified version of VanaCore**, by [Vekien](https://github.com/vekien) and
> [Carver](https://github.com/CarverXI). It isn't VanaCore, and they neither make nor endorse it: please bring problems
> with Tsunagi here, not to them.

**[Download Tsunagi](https://github.com/rhaba/Tsunagi/releases/latest):** run `TsunagiInstaller.exe`, or unpack the zip
into a folder of its own. You need Phoenix XI's game installed first. Windows may warn you about the installer, as it has
no code signing certificate. From 1.0.2 on, an installed Tsunagi updates itself when you open it; a zip doesn't. To build it yourself, see [Building](#building).

## Made for Phoenix XI

VanaCore works with any server. Tsunagi is set up for [Phoenix XI](https://phoenix-xi.com), and leaves out the three VanaCore
features listed at the top, which could go against a server's rules on automation and fair play. START starts the one
profile you picked, and the game's own targeting distance always applies.

**Set up for Phoenix**

- **Ready on first start.** Tsunagi finds your Phoenix install, fills in the server's address and turns on the graphics
  overlays you already use. You add your account and press START. If Phoenix isn't installed, it shows you where to get it.
- **DirectX 12 from the start**, for the graphics effects and DLSS. A PC that can't run it is switched to DirectX 11. To
  change it, click the graphics button beside your account in the launcher. DLSS itself is off until you turn it on in
  game: `/vana`, then Graphics > DLSS / FSR (an NVIDIA RTX card).
- **Phoenix is the default server.** You can still add other servers, or play retail.
- **Your game files stay Phoenix's.** Tsunagi doesn't include or update them: keep using Phoenix's own launcher for updates.

**Added in the download**

- **[FarplaneUI](https://github.com/rhaba/farplaneui)**, Spongeh's interface.
- **The game's menus in FarplaneUI's themes**, a changed copy of [ChadcoreMenu](https://github.com/ChadBrowick/Chadcore-Menus)
  by ChadBrowick, based on [YunaUI](https://github.com/YunasXI/yunaui) by Yunas. New characters start on the game's own menus
  in the theme's colours; `/cmenu on` gives the new panels.
- **[BeastVoice](https://github.com/OpMoonRise2/BeastVoice)** by MoonRise: optional monster voices, off until you turn it on.
  Its sound pack is a separate download, and goes in `addons\ashita\beastvoice\sounds`.
- **A Get ZoneMusic button** on the launcher's Addons tab. [ZoneMusic](https://github.com/OpMoonRise2/ZoneMusic-), also by
  MoonRise, plays music by zone and battle. It isn't in the download: the button gets it from its author's GitHub, off until
  you turn it on. Its [sound pack](https://www.nexusmods.com/finalfantasy11/mods/34) is a separate download too, and goes in
  `addons\ashita\zonemusic\sounds`.

**Kept, and yours to turn off**

- The free camera, longer draw distance, faster cutscenes and packet flow (quicker zoning) are still here, as Phoenix
  allows addons that do the same. Server rules can change, and other servers have their own, so check them before you play.

Tsunagi is a fan project. It isn't made or endorsed by Phoenix XI.

## About

Tsunagi makes FINAL FANTASY XI look and run like a modern game: a new renderer, upscaling and frame generation, an
interface you can lay out your way, fixes to the base game, and a powerful addon API. Everything is set in game from
the **/vana** window.

Tsunagi is fully open source under the [GPL v3](LICENSE): free to use, study, change and share, as long as what you
share stays open source too.

## Core Features

- **Modern graphics:** Direct3D 12 or 11 in place of the game's Direct3D 8, with sun shadows, ambient occlusion,
  per-pixel lighting, reflections, fog, god rays, bloom and depth of field.
- **DLSS and FSR:** NVIDIA DLSS (with frame generation, and [DLSS 5](#dlss-5) with NVIDIA's own DLL) on RTX cards,
  and AMD FSR 3/4 with frame generation on any card.
- **HUD Manager:** edit the game's own interface like FFXIV's HUD layouts. Move, resize or hide any window or menu.
- **Addons and plugins:** Tsunagi's own addon API can place things in the 3D world, hook and add to the game's
  menus, and draw windows under the game's own.
- **Base game fixes:** smoother crowds and busy zones, fewer stutters, and a loading screen when you change zone that
  shows where you're going and how far along it is.

## Additional Features

- **Water:** Tsunagi's own water shader, with shore foam, waterfalls, the sea out to the horizon, and wet ground in
  the rain.
- **Mass Grass:** thick grass across the zones' ground.
- **A bigger world:** a longer draw distance and more zone detail.
- **Photo mode:** a free camera with time of day, weather, depth of field, and your character's animations with play,
  pause and a frame slider.
- **An interface that fits:** ultrawide and tall screens without stretching, and sharp text with real fonts.
- **Ashita and Windower support:** Ashita v4 addons and plugins (plugin SDK 4.16 and 4.30), Windower 4 addons and
  plugins, and some Windower 3 plugins.
- **For addon makers:** more than 30 events, packets, memory through LuaJIT's FFI, web requests and WebSockets,
  reload without a restart, and the in-game **API Explorer** with runnable snippets.
- **Debugging:** debug views for each rendering pass, a live frame-rate graph, performance recordings, detailed logs,
  and crash reports with full crash dumps.
- **Quality of life:** a stable borderless window, controller support, and many fixes to the game's menus.

## Requirements

- Windows 10 or 11, or Linux and the Steam Deck through Wine or Proton (Direct3D 12 there needs Microsoft's
  `d3dcompiler_47` in the prefix: `winetricks d3dcompiler_47`).
- A graphics card with Direct3D 12 (feature level 11_0, resource binding tier 2). DLSS needs an NVIDIA RTX card; FSR
  runs on any card.
- An installed FINAL FANTASY XI client: a private server's client, or retail through PlayOnline.

Tsunagi isn't made or endorsed by Square Enix, and doesn't own any of the game's files or data. The game's names,
text and data, including the item, spell and ability data generated from it for Tsunagi's addons, belong to Square
Enix.

## Credits

- **Tsunagi:** Spongeh ([rhaba](https://github.com/rhaba) on GitHub)
- **VanaCore, which Tsunagi is based on:** [Vekien](https://github.com/vekien) and [Carver](https://github.com/CarverXI)
- **GM icons:** Ramtough and Ark
- **Action, Ambient and Interface Sounds Volume:** Settra
- **Smooth timing above 60 FPS:** [SQLCommit](https://github.com/SQLCommit), whose [TrueFPS](https://github.com/SQLCommit/TrueFPS) (MIT) is its engine
- **Portfix (Mods):** [voetre](https://github.com/voetre), whose [portfix](https://github.com/voetre/portfix) (MIT) it is
- **Special thanks:**
  - [RubyMatrix](https://github.com/rubymatrix), whose [xi-on-anything](https://github.com/rubymatrix/xi-on-anything) is
    where VanaCore's Direct3D 12 renderer and effects began
  - [Masikis](https://github.com/masikis), for in-depth testing on retail and with Windower
  - [petreman](https://github.com/petreman), for in-depth bug reports, code review and performance testing
  - [JMelt173](https://github.com/JMelt173), for in-depth bug reports and feature requests
- **Shaped and beta tested by:** the players of CatsEyeXI (see [BETA Testers & Special Thanks](#beta-testers--special-thanks))
- **Contributors:** everyone whose issues and pull requests helped, in [CONTRIBUTORS.md](CONTRIBUTORS.md)

---

# Developers & Private Servers

## Running it

A release is a folder: `Tsunagi.exe`, `VanaCore.Core.dll`, `dlss\`, `addons\`, `fonts\`, `scripts\` and
`vanacore.example.ini`. Settings come from `vanacore.ini` beside `Tsunagi.exe` (copy it from `vanacore.example.ini`),
or from the file `--ini` names. Every key is optional: what the file leaves out is Tsunagi's default.

### From a launcher (how CatsEyeXI's launcher does it)

The launcher writes a settings file for each account, then starts Tsunagi with the login on the command line, so the
password is never stored in a file:

```
Tsunagi.exe --server play.example.com --user myname --password "my password" --ini vanacore.1a2b3c4d5e6f.ini
```

| Argument | What it does |
|----------|--------------|
| `--server <host>` | The login server. Overrides `[server] server=` |
| `--user <name>` | The account name (`--username` works too) |
| `--password <pass>` | The password (`--pass` works too). Tsunagi never logs or prints its command line |
| `--ini <file>` | The settings file to use instead of `vanacore.ini`, relative to `Tsunagi.exe`'s folder. Tsunagi won't start if it's missing, so make it first |
| `--lang <JP\|US\|EU>` | PlayOnline's region (`0`-`2` also work). Default `US` |

CatsEyeXI's launcher names each account's file `vanacore.<first 12 hex digits of the SHA-256 of the lowercased
username>.ini`, so logs and screenshots never show the username, and writes at least this into it before each start:

```ini
[client]
; where the game is installed
pol=C:\Games\MyServer\Game\PlayOnlineViewer
ffxi=C:\Games\MyServer\Game\FINAL FANTASY XI

[server]
; the version Tsunagi's login reports, and no other: only major.minor is checked. Left out, Tsunagi
; reports 2.1.1 and then whatever version the server asks for; 3.x has the lobby over TLS, 2.x plain
loginversion=2.1.2

[graphics]
renderer=d3d12

[ffxi]
; the game's own settings, so no PlayOnline registry setup is needed
mode=borderless
resolution.game=auto
resolution.ui=auto-75
```

`vanacore.example.ini` lists every setting with its default. `[ffxi]` covers the game's own options (window mode,
resolutions, textures, sound, gamepad), so a launcher can set them up without touching the registry.

### By hand

Put the login in `vanacore.ini` and run `Tsunagi.exe` on its own:

```ini
[server]
server=play.example.com
user=myname
password="my password"
```

```
Tsunagi.exe                         # logs in with vanacore.ini's [server] and starts the game
Tsunagi.exe --retail                # the retail game, through PlayOnline
Tsunagi.exe <executable> [args...]  # any other program, with Tsunagi loaded into it
```

`[client] bootloader=` starts a bootloader such as xiloader instead of Tsunagi's own login, passing it `[server]`'s
server, user and password.

In game, `/vana` opens Tsunagi's window. Logs and crash dumps go to `logs\` next to `Tsunagi.exe`.

## Making it yours

What a server's fork usually changes:

| What | Where |
|------|-------|
| The default login server | `src/launcher/settings.hpp` (`kDefaultServer`), and `[server] server=` in `vanacore.example.ini` |
| The server's name in messages (the console's welcome, a failed login) | `src/launcher/main.cpp` |
| Discord Rich Presence: your own Discord application's ID and art | `src/core/discord.cpp` (`kAppId`, `kArt`, `kArtText`) |
| Staff icons over GMs' names, by server address | `src/core/gmicons_staff.h` |
| Your server's own DAT overlay folder, served before any other | `src/core/pivot.cpp` (`kServer`) |
| The name and logo | `tools/rebrand.py` (the name), `assets/brand/` and `tools/make_brand.py` (the pictures). A fork may say it's based on VanaCore but must use its own name and logo ([LICENSING.md](LICENSING.md), term 4) |

The GPL asks one thing back: if you share your fork, share its source too.

## Making an addon or plugin package (.vcaddon)

A `.vcaddon` is one file a player double-clicks to install a Tsunagi addon, or an Ashita or Windower plugin. Tsunagi
shows what's in it and where it came from, and installs it only on a yes.

1. Put it in a folder named for it:

   | | The folder holds |
   |-|------------------|
   | **An addon** | `MyAddon\MyAddon.lua` and the files it uses. Its version, author and description come from the Lua's `addon.version`, `addon.author` and `addon.desc` |
   | **A plugin** | `MyPlugin\MyPlugin.dll` and the files it reads, with a `plugin.json` beside the DLL: `{"version": "1.0", "author": "You", "description": "What it does"}` |

2. Pack it (Python 3, nothing to install):

   ```
   python tools/vcaddon/pack.py MyAddon -o dist
   ```

   That writes `dist\MyAddon-<version>.vcaddon`, or says what's in the way.

3. Give players the file. They double-click it, drop it in `addons\install\`, or pick it with /vana > Addons >
   **Install from file**. A web page can link it too: `vanacore://install/https://example.com/MyAddon-1.0.vcaddon`.

Tsunagi tells an addon from a plugin by the package's manifest (`addon.json` or `plugin.json`) or the folder's main
file (`.lua` or `.dll`), and an Ashita plugin from a Windower one by the DLL itself. An addon installs to `addons\vanacore\<name>\`; a plugin's DLL to `plugins\ashita\` or
`plugins\windower\`, its other files to a folder of its name beside it. The format, the limits and what's refused are
in [tools/vcaddon/README.md](tools/vcaddon/README.md).

## Building

### You'll need

- **Visual Studio 2022 or 2026** with the **Desktop development with C++** workload (v143 toolset).
- **Git**, and an internet connection the first time (the build downloads NVIDIA's DLSS SDK and AMD's FSR DLLs).
- **Python 3**, only for `lint.bat` and the code generators in `tools/`.

### Steps

1. Clone the repository:

   ```
   git clone https://github.com/rhaba/Tsunagi.git
   cd Tsunagi
   ```

2. Build it, from a **Developer Command Prompt for Visual Studio** (or open `VanaCore.sln` and build **Release | x86**):

   ```
   msbuild VanaCore.sln /p:Configuration=Release /p:Platform=x86
   ```

   Everything is 32-bit, as FFXI is, except the DLSS helper, which builds as 64-bit on its own.

3. Find it in `build\Release\`, with Tsunagi's addons, scripts and fonts copied beside it. To run it from there, copy
   `vanacore.example.ini` to `build\Release\vanacore.ini` and set it up as in [Running it](#running-it).

4. For a folder to give to players, run `build-release.bat`. It builds Release and puts the player's folder together in
   `build\package\Tsunagi`, with the debug symbols apart in `build\package\symbols`.

### Good to know

- The first build downloads NVIDIA's DLSS SDK from [NVIDIA/DLSS](https://github.com/NVIDIA/DLSS) and checks every
  file's SHA-256 (`third_party\dlss\fetch-dlss.ps1`): its licence allows it only inside an application, so it isn't
  in the repository. AMD's FSR headers are in the repository; its signed DLLs are downloaded the same way
  (`third_party\fsr\fetch-fsr.ps1`).
- LuaJIT builds with it (`third_party\build-luajit.cmd`).
- The C runtime is linked statically, so players need no Visual C++ redistributable.

### Before sending changes

Run `lint.bat lizard filelen` (seconds) or the whole `lint.bat` (a few minutes the first time, seconds after). It fails for a function or file
grown past its allowance in `tools\lint\baseline.json`.

## Repository layout

| Path | What it is |
|------|------------|
| `src/launcher/` | `Tsunagi.exe`: logs in, starts the game's process with `VanaCore.Core.dll` loaded into it |
| `src/core/` | `VanaCore.Core.dll`: everything inside the game (hooks, settings, overlay, the Lua and plugin hosts, Ashita and Windower compatibility) |
| `src/gfx/` | Direct3D 8 on Direct3D 12 and 11 (ported from xi-on-anything), and its offscreen tests |
| `src/dlss/` | `VanaCore.Dlss.exe`, the helper that runs DLSS, FSR and frame generation |
| `src/shared/` | Headers both use (the version, what the launcher hands the core) |
| `addons/vanacore/` | Tsunagi's own Lua addons, the /vana window among them |
| `docs/` | The reference, and the addon and plugin docs (see [Documentation](#documentation)) |
| `tools/` | Code generators (the Ashita ABI and Lua bindings, game data, docs), lint, and test programs |
| `third_party/` | LuaJIT, Dear ImGui, AsmJit, LuaSocket, SQLite and lsqlite3, x87sse, the Ashita SDK's headers, FSR's headers, the DLSS fetch script |
| `fonts/`, `assets/`, `scripts/` | Fonts and images loaded into the game, and the default `boot.txt` |

## Documentation

- [docs/reference.md](docs/reference.md): everything Tsunagi does, with every `vanacore.ini` setting.
- [docs/addons/](docs/addons/README.md): writing addons, and the whole `vana` Lua API.
- [docs/plugins/](docs/plugins/README.md): what Ashita plugins can ask of Tsunagi.
- [tools/vcaddon/](tools/vcaddon/README.md): addon and plugin packages (`.vcaddon`), the format and `pack.py`.
- [docs/tech/d3d12-frame-order.html](docs/tech/d3d12-frame-order.html): one Direct3D 12 frame in order, and when the grass, glow, shadows and effects come in.
- [docs/water-test-round.md](docs/water-test-round.md): the places to look at in the game after a change to the water, and what each should look like.
- [vanacore.example.ini](vanacore.example.ini): every setting with its default.

## Contributing

Issues and pull requests are welcome, AI-assisted ones included. Read [CONTRIBUTING.md](CONTRIBUTING.md) first: it
says what a pull request needs before it can be merged.

## Third-party code

Tsunagi builds on:

- [xi-on-anything](https://github.com/rubymatrix/xi-on-anything): the Direct3D 12 renderer and effects
- [Ashita v4 SDK](https://github.com/AshitaXI/Ashita-v4beta)
- [LuaJIT](https://github.com/LuaJIT/LuaJIT)
- [Dear ImGui](https://github.com/ocornut/imgui)
- [AsmJit](https://github.com/asmjit/asmjit)
- [LuaSocket](https://github.com/lunarmodules/luasocket)
- [SQLite](https://www.sqlite.org) and [lsqlite3](http://lua.sqlite.org)

Their licences are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Inspired by [Windower Fenestra](https://github.com/Windower/Fenestra).

## DLSS 5

DLSS 5 isn't bundled or provided by Tsunagi, as NVIDIA hasn't released it yet. To use it, find NVIDIA's
`nvngx_dlssnr.dll` yourself and put it in Tsunagi's `dlss\` folder, beside `VanaCore.Dlss.exe`. The next time the
game starts, DLSS 5's switch in the /vana window's DLSS panel unlocks (it needs an NVIDIA RTX 50 card). Once
NVIDIA officially releases DLSS 5, Tsunagi will provide it.

## Licence

Tsunagi is free software under the GNU General Public License v3 or later
([LICENSE](LICENSE)), with additional permissions for linking NVIDIA's DLSS SDK and AMD's FSR SDK and for the game and
the plugins and addons Tsunagi loads, and terms for its name and logo. [LICENSING.md](LICENSING.md) has those, and
which licence covers which file.

FINAL FANTASY XI is a registered trademark of Square Enix Holdings Co., Ltd.

## Also check out

- **Looking for a native client for Mac, Linux, Windows and Steam Deck?** Check out
  [xi-on-anything](https://github.com/rubymatrix/xi-on-anything).

## BETA Testers & Special Thanks

Special thanks to [petreman](https://github.com/petreman) for in-depth early reporting and issues.

Thanks to the CatsEyeXI players who beta tested VanaCore:

Yunas, Tai (Bug Bounty), Crobat, Torkson, Carver, Araedi (Grass Detective), Stieg, Muziko, Mizer, SmartASCII, Nokk,
Fluff, Pie (GM), Mythicangel, Loudnoises, Elehex, Ramtough, Arkine, Azlora, Cadia, Crocodile, Daeloth, Guatalupe,
Kraunik, Lunexi, Nobody, Thethethethe, Vitali, Charta, Citrus, Odei, Onix, The Doctor, Hando_San, Tizer, Snuk, Arestia,
Rusbando, Benthere, Skeletonhater, MadMikeBLVD, Patronos, Caite, Masi, Settra,
Kuro_obi42, Wardrake, Crescelius, Lunez, Beefies, Cepatt, Byegawd.
