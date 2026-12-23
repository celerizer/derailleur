# derailleur

A Mario Party randomizer *(working title)*.

> ### Visit [**our website**](https://www.doggylongface.com/derailleur/) for the download and lists of currently supported games, or the [**Discord**](https://discord.gg/UdYNx447R5) for setup help or to find net players.

**derailleur** allows a Mario Party board context to be played over the Internet while injecting custom mini-games from other games. Theoretically, it can support any emulated game across series or platform.

This program was created as a novel use of my [QRetro](https://github.com/classicslive/QRetro) emulation library, a libretro frontend (think RetroArch) that can load and manage multiple cores simulataneously. Like a derailleur on a bicycle, this functionality allows a master program to "shift gears" between different games at a point in the emulation cycle where it is safe to do so.

<img width="1363" height="1015" alt="image" src="https://github.com/user-attachments/assets/a0ce2dc4-aaf6-4d0a-a5a5-b7d84f4537dc" />

## Licensing / Credits

derailleur is built using open-source software and technology:

| Component | License | Purpose |
| --- | --- | --- |
| [classicslive-integration](https://github.com/classicslive/classicslive-integration) | MIT | Memory inspection tool |
| [libretro-common](https://github.com/libretro/libretro-common) | MIT | libretro API reference |
| [QRetro](https://github.com/classicslive/QRetro) | MIT | libretro API frontend |
| [Qt 6](https://www.qt.io/) | LGPL-3.0 | Audio/video/composition handling |
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Controller input backend |

The following emulator binaries are distributed with the program with no edits to source code (or edits committed upstream):

| Emulator | License |
| --- | --- |
| [Dolphin Emulator](https://github.com/libretro/dolphin) | GPL-2.0-or-later |
| [Flycast](https://github.com/flyinghead/flycast) | GPL-2.0 |
| [FCEUmm](https://github.com/libretro/libretro-fceumm) | GPL-2.0 |
| [Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX) | [Various](https://raw.githubusercontent.com/ekeeke/Genesis-Plus-GX/refs/heads/master/LICENSE.txt)
| [mGBA](https://github.com/libretro/mgba) | MPL-2.0 |
| [mupen64plus-libretro-nx](https://github.com/libretro/mupen64plus-libretro-nx) | GPL-2.0 |

The following assets are included:

| Asset | Author | License |
| --- | --- | --- |
| [Input Prompts](https://kenney.nl/assets/input-prompts) button glyphs | [Kenney](https://www.kenney.nl/) | CC0-1.0 |
| [Tuffy / Tuffy Bold](http://tulrich.com/fonts/) font | Thatcher Ulrich, Karoly Barta, Michael Everson | Public domain (or OFL-1.1) |

derailleur itself is distributed under the MIT license.
