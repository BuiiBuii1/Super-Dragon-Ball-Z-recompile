# Super Dragon Ball Z for PC

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**Super Dragon Ball Z** (PlayStation 2, 2006) as a native Windows and Linux program, with online play. It is a static recompilation: the game's own code is translated to C++ and built into a real PC program on your computer, so no PlayStation 2 BIOS is needed. The picture is drawn by a separate program made from the graphics part of [PCSX2](https://github.com/PCSX2/pcsx2).

This project contains **no game**. It builds the game on your own PC, from your own disc.

## What it can do

- **Online play with rollback:** fight a friend over the internet through Steam, or through a server of your own. Rollback ([GekkoNet](https://github.com/HeatXD/GekkoNet)) keeps the buttons quick when the connection is not perfect.
- **Everyone brings their own memory card:** online, player 1's card is in slot 1 and player 2's card is in slot 2, so you both fight with your own characters.
- **A launcher for everything:** it installs the game from your disc image, starts it, and has pages for online play, settings, controls and saves.
- **The original speed:** the game runs as fast as on the PlayStation 2, with no speed or frame rate patches.
- **A sharper picture:** different window sizes, borderless or full screen, in the original 4:3, in 8:7 or in true 16:9 that shows more at the sides, with clearer textures if you like.
- **DirectX 12, DirectX 11 or Vulkan**, chosen for you or by you (Linux: Vulkan).
- **Controllers and keyboard:** plug a controller in before you start the game.
- **Your saves:** two normal 8 MB PlayStation 2 memory card files. Back them up, bring a backup back, or import a card you already have (`.ps2`).
- **Works with [RecompLauncher](https://recomplauncher.com)**, but does not need it.

## You need

- Your own **US** disc of Super Dragon Ball Z (**SLUS-21442**) as an `.iso` file. Please do not ask for one or share one.
- Windows 10 or 11 (64-bit), a graphics card with DirectX 12 or Vulkan, a processor from about 2013 or newer (AVX2), and 4 GB of free space.
- Or a 64-bit Linux system from about 2022 or newer (Ubuntu 22.04, Debian 12, Fedora, Arch, SteamOS 3) with a desktop, Python 3 and a Vulkan driver, and the same processor and space.

## Installing

1. On Windows, download the zip from the [newest release](https://github.com/BuiiBuii1/Super-Dragon-Ball-Z-recompile/releases/latest) and unpack all of it into a short path, for example `C:\SDBZ`.
2. Open `SDBZLauncher.exe` and press **INSTALL**. Windows may warn about it, because it is not signed.
3. Choose your disc image. It takes about 5 to 30 minutes. If your virus scanner slows it down or stops it, allow the folder.
4. At the end the launcher makes its pictures from your own game, about 15 seconds. Then press **START**.

On Linux, download the `Linux-x64.AppImage` from the same page, allow it to run (in its properties, or `chmod +x`) and open it. It keeps the built game and your saves in `~/.local/share/super-dragon-ball-z-recomp`. The `Linux-x64.tar.gz` is the same as a plain folder: unpack it and open `SDBZLauncher`. The rest is the same, and it works with a controller too.

## Keys

| PlayStation 2 | Keyboard | PlayStation 2 | Keyboard |
| --- | --- | --- | --- |
| Cross | Z | L1 / R1 | Q / W |
| Circle | X | L2 / R2 | 1 / 2 |
| Square | A | Move | Arrow keys |
| Triangle | S | Start / Select | Enter / Backspace |

## With RecompLauncher

Nothing here needs it, but the download works with it: it asks for your disc image, builds the game and shows the settings on its page. To play online, set **Play Opens** to **Online play** there. Your memory cards, settings and logs are then in the `recompdata` folder.

## Playing online

1. Both of you install the game and play once offline, so that it makes your memory cards.
2. Open **ONLINE** in the launcher and choose **Steam** or **My own server**.
3. Type the same room code and press **Fight!**

- Each player uses their **own memory card**: player 1 (who opened the room) in slot 1, player 2 in slot 2. Only your own card is saved on your PC, and it is backed up before every match.
- The game saves by itself only when player 1 has Auto-Save on. Otherwise save in OPTIONS after the match.
- Both players need the **same download**: the game only connects equal versions. Version 0.5 plays with 0.5, on Windows and Linux, but not with 0.4 or older. The 16:9 view is used online only when both of you choose it; otherwise both see as much as in 4:3.
- *My own server*: one of you runs `build\server\sdbz-server.exe` (or **Run a server here** in the launcher) and opens UDP port 47743 in the router, or rents a small Linux machine and runs `server/deploy/install.sh` there.
- *Steam*: nothing else to download. Both of you open Steam, each with your own account, choose **Steam** on the ONLINE page and type the same room code. Steam shows you as playing Spacewar, its test game. Two PCs have connected and started a match this way. If the buttons feel slow and your friend is not far away, player 1 sets **Button delay** to **1 - quickest**.
- When you connect directly, the other player can see your internet address.

## Good to know

- Only the US version works (SLUS-21442), as an `.iso` file. Other regions and `.chd` files do not work yet.
- The Linux version is new. The installation, the picture, saves, and online matches against Linux and Windows are tested on Linux without a real graphics card. **Not tested yet:** speed, sound and controllers on a real Linux PC, a match through Steam, and the Steam Deck.
- This is a first version: online play has been tested thoroughly on one PC, and only briefly between two.

## If something goes wrong

Send the file `games\sdbz\last_run.log` (or `games\sdbz\install.log` when installing failed) and say what you were doing. Copy it before you start the game again.
**Never send `ps2run.exe`, the `generated` folder, the `launcher\art` folder or your disc image**: they contain the game or parts of it.

## The source

Everything the game is built with is in this repository, except what other projects publish themselves:

- `third_party/GekkoNet` and `third_party/pcsx2` are links to their own repositories: `git submodule update --init third_party/GekkoNet`. PCSX2 is only needed to build `pcsx2-gsrunner.exe` yourself: apply `patches/pcsx2-sdbz-all.patch`, then run `scripts/build_gsdx_backend_win.ps1`.
- The compiler (Zig 0.14.1), Python, SDL2, wgpu-native, zlib and Valve's `steam_api64.dll` are in the release: copy its folders `toolchain`, `steam` and `build` into the clone.

Then `launcher\build.cmd` makes `SDBZLauncher.exe`, and **INSTALL** in it builds the game from your disc. `scripts/make_kit.py <version>` makes the release. The Linux version is made in a container: see `scripts/linux/README.md`.

| Folder | What is in it |
| --- | --- |
| `recomp` | the translators: PlayStation 2 machine code to C++ (`eerecomp`, `vurecomp`) |
| `runtime`, `host`, `menu` | the console around it: graphics, sound, disc, memory card, rollback online play |
| `launcher` | the launcher for Windows, and in `launcher/linux` the one for Linux |
| `server` | the server for playing online without Steam |
| `scripts` | building and packaging |

This is a port of [NUN5-Recomp](https://github.com/gmmelo127/NUN5-Recomp) by Samir Nuri to this game. Its Android and web versions are not part of this one: find them there.

## Licences

Made from NUN5-Recomp by Samir Nuri (MIT), GekkoNet (BSD 2-Clause), SDL2 and zlib (zlib), wgpu-native (MIT/Apache-2.0), Zig (MIT) and Python (PSF).
`pcsx2-gsrunner.exe` is a separate program made from PCSX2 (**GPL-3.0**): its source is PCSX2 at the revision in `build\native-sdbz\gsdx\SOURCE.txt` plus `patches\pcsx2-sdbz-all.patch`.
`steam_api64.dll` belongs to Valve and is passed on unchanged, as the Steamworks SDK licence allows.
Not connected with Bandai Namco, Atari, Arika, Valve or the owners of Dragon Ball.
