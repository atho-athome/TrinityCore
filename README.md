# ForeverCore

Built on [TrinityCore](https://github.com/TrinityCore/TrinityCore). ForeverCore is our own core now, made for the WoW Forever client, the same way other cores use TrinityCore as their base.

### [Download the TrinityLauncher (ForeverCore-Launcher-1.0.0-portable.exe)](https://github.com/atho-athome/TrinityCore/releases/download/launcher-v1.0.0/ForeverCore-Launcher-1.0.0-portable.exe)

Prefer an installer? Take the [setup .exe](https://github.com/atho-athome/TrinityCore/releases/download/launcher-v1.0.0/ForeverCore-Launcher-1.0.0-setup.exe).

Built ForeverCore yourself, or joining a friend? Download the newest TrinityLauncher from the link above, put it in any
folder, start it, pick join and enter the server's address. Send the same link to friends who want to join.

A server for the **WoW Forever client (Classic 1.60.1, build 71309)**, based on TrinityCore. Older supported builds (71139 and the earlier ones in the `build_info` table) keep working.

- Blizzlike: it plays like Blizzard's realms. Fixes come from real game data or fix the server itself.
- No custom items, quests or rates. Every option starts at Blizzard's setting.
- Free to copy, change and share under the GPL-2.0.

**Want to play?** Download the Windows repack from the
[latest release](https://github.com/Karrz1/Karrz-playerbots-wow-forever/releases/latest) (the
`WoW-Forever-Bots-<version>.zip` file). You turn bots on or off when you start it.

## Build it with us

ForeverCore is made by the people who play on it. Every bug report, fix and packet capture makes it better for everyone,
so jump in:

- **Found a bug?** Open an [issue](https://github.com/Karrz1/ForeverCore/issues/new/choose). Say what happens, what
  should happen, and the ids of the quest, NPC, item or spell if you have them.
- **Have a fix?** Send a pull request against `forever` (or `forever-bots` for the bots). One fix per pull request,
  and say where the data comes from (sniff, Wowhead, Questie, a video). [CONTRIBUTING.md](CONTRIBUTING.md) has the
  few rules for SQL and C++.
- **Want to talk it over first, or need help?** Come say hi on our [Discord](https://discord.gg/eJt62dDh54).
- **Have packet captures or WDB caches from the official Forever realms?** Share them on Discord. They are the best
  source we have.

## Branches

- `forever`: the core (this branch).
- `forever-bots`: the same core plus the optional player bots. Bots stay off until you turn them on.

The repack is built from a tagged `forever-bots` commit.

## Switches

All in `worldserver.conf`. Leave them at 0 for the normal Blizzard game, or turn on what you want for your own server.
More on each one: [doc/OptionalServerOptions.md](doc/OptionalServerOptions.md) and the notes in `worldserver.conf.dist`.

| Switch | Normal | Turned on |
|---|---|---|
| `Instance.IgnoreAttunement` | 0 | No attunement quest or item needed for dungeons and raids |
| `Instance.AhnQirajGatesOpen` | 0 | The Ahn'Qiraj gates stand open |
| `Instance.MoltenCoreSkipRunes` | 0 | Molten Core runes count as done; Majordomo and Ragnaros are up from the start |
| `Instance.MoltenCoreRagnarosReady` | 0 | Ragnaros can be fought at once, no Majordomo talk |
| `Instance.MoltenCoreHoundsLinked` | 0 | Core Hound packs must die together, as in 1.12 |
| `Instance.BindOnEntry`, `Instance.PersistRaidTrash` | 0 | Raid lock when you walk in; killed trash stays dead until the reset |
| `Classic.ForeverCreatureHealth` | 0 | Creature health from sniffed Forever creatures instead of the vanilla numbers |
| `Classic.ForeverKillXp` | 0 | Kill XP for lower level mobs from the Forever sniff formula |
| `Classic.Shop.Enabled` | 0 | In-game store |
| `Forever.VanillaAoE` | 0 | Vanilla Consecration and Improved Blizzard |
| `Classic.AdventureGuide` | 0 | The Adventure Guide is shown |
| `Respawn.DynamicOpenWorld` | 0 | Open world respawns speed up when lots of players are around (thanks SIN) |
| `Instance.NefarianCapAdds` | 0 | Nefarian phase 1 calls at most 42 drakonids |

These follow Forever's own changes and are on by default:

| Switch | Default | What it does |
|---|---|---|
| `Classic.Respawn.Level1to10Pct` ... `Level31to60Pct` | 50, 70, 85, 100 | Faster respawns in low level zones. All 100 = off |
| `Classic.CreatureHealth.RaiseFromLevel`, `.RaiseAt60Pct`, `.Raids` | 20, 20, 0 | More health for higher level creatures, up to +20% at 60, not in raids |
| `Forever.DayCycle.Speed` | 1 | Day and night speed, 1 to 24. Players can use `.time day`, `.time night` and `.time auto` for themselves |

All `Rate.*` settings are 1, and the auction house bot is off.

## Run your own server

On Linux (Ubuntu/Debian, tested on 24.04) one script does everything: `trinity-cli`.

```
git clone -b forever https://github.com/atho-athome/TrinityCore.git ForeverCore
cd ForeverCore
./trinity-cli deps        # compiler, libraries, MySQL, screen (apt, asks for sudo)
./trinity-cli setup       # build, databases, configs, login certificate
```

`setup` takes a while (the first build is the long part: about 50 minutes on 2 cores). It ends with the
remaining steps:

```
./trinity-cli configure --tools && ./trinity-cli build    # the map extractors
./trinity-cli extract "/path/to/World of Warcraft"       # dbc, maps, vmaps from your client
./trinity-cli hosts                                      # 127.0.0.1 trinity.actual.battle.net
./trinity-cli account create you@example.com secret 3    # 3 = GM
./trinity-cli start
```

Players connect with the WoW Forever launcher (Servers > Add server). `./trinity-cli launcher` prints what they
enter there: address, portal name, public key, region group, and the root CA they have to trust. Every server needs its
**own portal name**, because a player's hosts file can point a name at one address only: give yours one with
`./trinity-cli -y config --portal myserver.actual.battle.net`, then `./trinity-cli -y cert`, `./trinity-cli hosts` and
`./trinity-cli restart`. Each server's root CA carries its own name, so players can trust the CAs of several servers.

Already have the client data on another PC? Copy `dbc`, `gt`, `maps`, `vmaps` and `cameras` into `server/data`
instead of extracting. `./trinity-cli doctor` shows what is still missing, with the command that fixes it.

### Everyday commands

| Command | What it does |
|---|---|
| `./trinity-cli start` / `stop` / `restart` | both servers (or add `world` / `bnet`), in the background |
| `./trinity-cli status` | what runs, and on which ports |
| `./trinity-cli units install`, `units use systemd` | run the servers as systemd user units instead of screen sessions (restart after a crash, output in the journal, no root); `units use screen` goes back |
| `./trinity-cli launcher` | what players enter in the launcher to join |
| `./trinity-cli console` | the worldserver console (leave with `Ctrl+A` then `D`; the server keeps running) |
| `./trinity-cli logs` / `logs bnet` / `logs db` | follow a log |
| `./trinity-cli update` | `git pull`, build, install. Database changes are applied on the next start |
| `./trinity-cli build worldserver` | compile only that target (no install) |
| `./trinity-cli db shell world` | MySQL prompt on a database |
| `./trinity-cli settings` | folders, build type, database login |
| `./trinity-cli help` | everything else |

Everything lives in the clone: the build in `build/`, the server in `server/` (`bin`, `etc`, `data`, `logs`,
`certs`), the settings in `.trinity-cli.conf`. Change a folder with an environment variable, e.g.
`INSTALL_DIR=/srv/forever ./trinity-cli setup`, and it is remembered. `--dry-run` before any command shows what it
would run.

### Letting other people play

```
./trinity-cli setup --public 203.0.113.7    # or later: ./trinity-cli -y config --public 203.0.113.7 && ./trinity-cli db realm
./trinity-cli hosts 203.0.113.7
```

Then open TCP 1119, 8081 and 8085 in the firewall (never 3306), and give every player
`server/certs/forever_root_ca.crt` to import as a trusted root certificate plus the hosts line
`203.0.113.7 trinity.actual.battle.net`. Never hand out `forever_root_ca.key`. Details:
[doc/ForeverSetup.md](doc/ForeverSetup.md#hosting-for-other-players), a full cloud server walkthrough:
[doc/LinuxServerSetup.md](doc/LinuxServerSetup.md).

### Docker

Prebuilt images and Linux binaries come from GitHub Actions: `ghcr.io/atho-athome/forevercore` and the
`forever-latest` release. `contrib/Docker/Forever` runs bnetserver, worldserver and MySQL with Docker Compose, nothing
to compile on the server: [doc/Docker.md](doc/Docker.md).

### Windows, macOS, or by hand

You need a C++20 compiler, CMake 3.24+, MySQL 8, Boost 1.78+ and OpenSSL 3 (TrinityCore's
[install guide](https://trinitycore.info/install)), then:

```
git clone -b forever https://github.com/atho-athome/TrinityCore.git ForeverCore
cmake -S ForeverCore -B build -DSERVERS=1 -DSCRIPTS=static -DTOOLS=1
cmake --build build --config RelWithDebInfo
```

[doc/ForeverSetup.md](doc/ForeverSetup.md) has the rest: the database release, the config lines the client needs,
map extraction and the login certificate.

## Bots

The bots are a module in `src/modules/PlayerbotV2`, on the `forever-bots` branch:

```
git clone -b forever-bots https://github.com/Karrz1/TrinityCore.git ForeverCore-bots
cmake -S ForeverCore-bots -B build -DSERVERS=1 -DSCRIPTS=static -DBUILD_PLAYERBOT_V2=1
cmake --build build --config RelWithDebInfo --target worldserver
```

Once that branch has `trinity-cli`: `./trinity-cli configure -DBUILD_PLAYERBOT_V2=1`, then `./trinity-cli setup`.

Turn them on in `playerbot.conf` (`Playerbot.Enable`, `Playerbot.World.Enable`). World PvP bots and the bot chat
program are off by default. Database setup for the bots: `src/modules/PlayerbotV2/INSTALL.md` on that branch.
Other modules go in `src/modules/` too, see [src/modules/README.md](src/modules/README.md).

## Thanks

- [TrinityCore](https://github.com/TrinityCore/TrinityCore) and everyone in [AUTHORS](AUTHORS).
- advocaite, who started the `forever` branch.
- [VMaNGOS](https://github.com/vmangos/core) for the vanilla world, [CMaNGOS classic-db](https://github.com/cmangos/classic-db)
  and [Questie](https://github.com/Questie/Questie) for quest, spawn and drop data.
- The AnoCore project, for Forever quest data and spawns.
- SIN, for the dynamic open world respawns.
- Everyone who sent fixes, bug reports and packet captures.

Not made or supported by the TrinityCore team or by Blizzard Entertainment, so please don't ask them about it. No game
files are included: you need your own client. GPL-2.0, see [COPYING](COPYING).
