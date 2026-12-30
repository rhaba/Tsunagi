# Tsunagi: a review page for Phoenix XI staff

Tsunagi is a launcher and client for FINAL FANTASY XI by Spongeh, set up for Phoenix XI. It's a modified version of
[VanaCore](https://github.com/CatsAndBoats/VanaCore). This page is for Phoenix staff deciding whether players may use it.
It describes version 1.0.6.

**Phoenix XI hasn't approved Tsunagi.** That's what this page asks for.

## What was removed for Phoenix

These are in VanaCore. They're deleted from Tsunagi's code, not only switched off:

| Removed | What it did |
|---------|-------------|
| **The AI (MCP) server** | Let AI tools on the player's PC read and write the game's memory, inject packets and run commands |
| **Multi-account start** | Started several PlayOnline profiles one after another |
| **Longer targeting** | Let a player target characters as far away as they were drawn, even behind walls |

FarplaneUI also had an option that cancelled the player's own Utsusemi shadows by itself during an Ichi cast. It's deleted too.

You can check this in [the commit that removed them](https://github.com/rhaba/Tsunagi/commit/2eed08780b232609d7178fa7ec41fd0c6dc7226b).
It also turned packet flow off, which was [turned back on later](https://github.com/rhaba/Tsunagi/commit/54d02a989cbdf55503339f3df1aaad02d99f8c51);
see [question 1](#what-we-need-you-to-decide).

## See it first

[![Watch the Tsunagi video](https://i.ytimg.com/vi/d9uAtOrVJkQ/hqdefault.jpg)](https://youtu.be/d9uAtOrVJkQ)

[Tsunagi - A modified VanaCore Launcher for Phoenix](https://youtu.be/d9uAtOrVJkQ) (YouTube)

## What it doesn't do

- **It doesn't play for you.** Nothing included attacks, casts, moves, follows, heals, fishes or crafts by itself.
- **It doesn't check monsters for you.** Nameplates show a monster's exact level only after the player uses `/check` or widescan.
- **It doesn't craft.** The craft guide is a reference. The code that could send a synthesis isn't compiled in.
- **It doesn't include or change Phoenix's game files.** Players still install and update through Phoenix's own launcher.

## What we need you to decide

Each of these can be turned off or taken out. Please answer yes or no to each. Spongeh understands that Phoenix already allows
addons that do 1, 2, 5, 6, 7 and 11; please confirm or correct that.

| # | Feature | Starts as | What it does |
|---|---------|-----------|--------------|
| 1 | **Packet flow** | On | Shortens the game's own wait before it sends to the server, once the server has answered. Zoning is much faster |
| 2 | **Longer draw distance** | On | Draws scenery to 1,250 yalms and characters to 5 times the game's distance. Targeting distance is unchanged |
| 3 | **Minimap dots** | On | Shows nearby monsters and NPCs that the game has loaded as dots on the minimap |
| 4 | **Monster nameplates** | On | Shows level range, and whether a monster will attack or link, as far as the game shows its name (50 yalms at most; 30 before 1.0.6). Walls hide them |
| 5 | **Free camera** | Off until used | Moves the camera away from the character, for screenshots and video (`/freecam`) |
| 6 | **Faster cutscenes** | Off | Plays cutscenes up to 10 times faster. It returns to normal speed at a question |
| 7 | **Wireframe view** | Off until used | Draws the world as lines (`/fillmode`) |
| 8 | **Gear swap profiles** | Off | For players who add LuAshitacast, Ashita's gear swap addon, which isn't in the download. FarplaneUI can install [Rag's profiles](https://github.com/yzyii/luashitacast) for it, which change gear by themselves as the player acts. They can also cancel old shadows, Stoneskin or Sneak during a recast, but **that part is off, and turning it on means editing a file** |
| 9 | **Auto Login** | Off | Picks a character at the title screen, up to entering the game |
| 10 | **Ready check summary** | Off | After a ready check the player started, tells the party who wasn't ready |
| 11 | **Command scripts** | Player's own | A text file of commands with `/wait`, as Ashita has |
| 12 | **VanaStore** | On | An in-game list of addons to download, by VanaCore's authors. The launcher installs it and keeps it up to date from [their GitHub](https://github.com/CatsAndBoats/cexi-addons), so **it can change without a new Tsunagi release**. Other addons from there are the player's choice |
| 13 | **Skill-up Finder** | Off until used | Lists the zones and monsters that can still raise a skill, and marks where they spawn on the zone's map (`/fpui skillup`). The levels, skill caps and places come from Phoenix's public server data, not from the running game. It targets nothing and sends nothing |

Two more things to know:

- **Players can add Ashita and Windower addons**, as they can with Ashita or Windower. Those addons can send packets and
  commands, and Tsunagi doesn't check them against Phoenix's approved list. Your addon rules would apply as they do now.
- **Tsunagi doesn't stop a player running more than one copy of the game.** Your rules on that would apply as they do now.

## What it sends to the server

The interface and menus replace some of the game's windows, so they send the same kinds of request those windows do.

**When the player clicks or confirms:** equip, use, move, sort or drop an item; trade with an NPC; buy from a bazaar; sell to
a shop; use the delivery box; lot or pass on treasure; cancel a status effect; answer an NPC's menu; `/check`; and chat.
Sorting or moving several items sends one request at a time, a quarter of a second apart.

**Without a click of its own,** all only to show information in a window the player has open:

- the shop's price for the item the cursor rests on
- the player's currencies and Records of Eminence
- the player's own accuracy and attack totals (`/checkparam`), if they turn on stats in the Equipment window

**Also without a click:** the ready check summary above, if turned on, and what the gear swap profiles do, if installed: gear
changes, and requests for the player's nation and conquest results.

There's an optional teleport list for Home Points and Survival Guides. It's off at first, and answers the NPC as the
game does when the player picks a place.

## Accounts and privacy

- The password goes only to the login server the player set (`play.phoenix-xi.com` at first).
- A saved password is encrypted for that Windows user, so the file doesn't work on another PC or account.
- Tsunagi doesn't check the login server's certificate unless the player turns that on (`keycheck=1`).
- **Phoenix's website:** while the World Info panel is open, it asks `api.phoenix-xi.com` for the day's guild point items, once a day.
- **GitHub:** the launcher looks there for Tsunagi's releases and news, installs a newer Tsunagi signed with its maker's key, and looks for updates to VanaStore and the addons from it.
- **Discord:** the player's Discord profile can show their character, job and level, through the Discord app on their PC.
  It can be turned off.
- **Support files:** if the player packages them to report a problem, they include what Windows recorded about crashes and power
  losses in the last week. They stay on the player's PC until the player sends them to someone.

## What's in the download

| Part | By | Source |
|------|----|--------|
| Tsunagi, based on VanaCore 0.9.108 | Spongeh; VanaCore by Vekien and Carver | [rhaba/Tsunagi](https://github.com/rhaba/Tsunagi) |
| FarplaneUI | Spongeh | [rhaba/farplaneui](https://github.com/rhaba/farplaneui). The public copy is older than the one in the download; ask Spongeh for the exact source |
| Game menus (ChadcoreMenu, changed) | ChadBrowick, based on YunaUI by Yunas | In the download, readable: `addons\vanacore\chadcoremenu` |
| BeastVoice, off at first | MoonRise | In the download, readable: `addons\ashita\beastvoice` |

Not in the download: VanaStore, which the launcher fetches when it opens, and ZoneMusic by MoonRise, which a button in the
launcher gets from its author's GitHub.

The files have no code signing certificate, so Windows may warn about the installer. Each release lists its files' SHA-256 checksums.

## Try it yourself

1. Install Phoenix XI, then get Tsunagi from Spongeh or its [releases page](https://github.com/rhaba/Tsunagi/releases).
2. Add a test account and press START.
3. In game, `/vana` opens the client's settings, `/fpui` the interface's, and `/cmenu` lists the menus' commands.

| To check | Look in |
|----------|---------|
| Packet flow, cutscene speed, draw distance | `/vana` |
| Minimap dots, nameplates, gear swap profiles | `/fpui` |
| What loads at start | `scripts\boot.txt` |
| What happened at login and in game | `logs\vanacore.log` |

## Your answer

Copy this and send it to Spongeh:

```
Tsunagi 1.0.6
Decision: approved / approved with changes / not approved

1  Packet flow:            yes / no
2  Longer draw distance:   yes / no
3  Minimap dots:           yes / no
4  Monster nameplates:     yes / no
5  Free camera:            yes / no
6  Faster cutscenes:       yes / no
7  Wireframe view:         yes / no
8  Gear swap profiles:     yes / no
9  Auto Login:             yes / no
10 Ready check summary:    yes / no
11 Command scripts:        yes / no
12 VanaStore:              yes / no
13 Skill-up Finder:        yes / no

Anything else to change:
May Tsunagi say Phoenix XI allows it:   yes / no
```
