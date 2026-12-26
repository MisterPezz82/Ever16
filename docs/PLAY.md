# Playing Ever16

Setting it up, explained slowly, because that's how I need it.

[Home](../README.md) · [Download](https://github.com/MisterPezz82/Ever16/releases/latest/download/Ever16.zip)

## First run

1. You need a Mega Drive or Genesis running at **60 Hz**, a **Mega EverDrive Pro** with OS 4.08 or later, and one or two controllers. PAL 50 Hz is untested.
2. Back up the card. Unzip the download and merge its `MEGA` folder into the root of the card. If your file manager wants to replace the whole folder, copy just `rct`, `esw`, `als` and `s16` into the existing `MEGA/edapp`.
3. Make the game files with **Ever16 converter.html**, as below, and copy them anywhere outside `MEGA`.

```text
SD card/
├── MEGA/
│   └── edapp/
│       ├── rct/        Riot City
│       │   ├── app.md
│       │   ├── config.txt
│       │   └── mapper.rbf
│       ├── esw/        E-Swat
│       │   ├── app.md
│       │   ├── config.txt
│       │   └── mapper.rbf
│       ├── als/        Alien Syndrome
│       │   ├── app.md
│       │   ├── config.txt
│       │   └── mapper.rbf
│       └── s16/        Shinobi, Monster Lair and Tough Turf
│           ├── app.md
│           ├── config.txt
│           └── mapper.rbf
└── Arcade/
    ├── Riot City.rct
    ├── E-Swat.esw
    ├── Alien Syndrome.als
    ├── Shinobi.s16
    ├── Monster Lair.s16
    └── Tough Turf.s16
```

4. Eject safely, insert the card with the power off and open the game from the EverDrive menu. Open the game, not `app.md`.

## The converter

Open **Ever16 converter.html** in a web browser and drop your MAME ZIP files onto it. It checks them, makes the game file and gives you a **Save** button. It's been tested in Chrome and Edge on Windows. Current Firefox and Safari should work, but I haven't tried them.

- It needs one of these MAME sets for each game you want. The key files are part of the set.

| Game | Set | Parent |
|---|---|---|
| Riot City | `riotcity` | |
| E-Swat | `eswat`, set 4, World, with `317-0130.key` | |
| Alien Syndrome | `aliensyn`, set 4, System 16B, unprotected | |
| Shinobi | `shinobi5`, set 5, System 16B, unprotected | `shinobi` |
| Monster Lair | `wb33`, set 3, World, with `317-0089.key` | `wb3` |
| Tough Turf | `tturfu`, set 1, US | `tturf` |

- If your collection is split, drop the parent's ZIP on as well. Merged sets are fine.
- Files are recognised by their contents, so their names don't matter.
- If a file is missing or from another version, it tells you which one.
- It only offers a file identical to the one I tested.

Prefer a command line? With Node 18 or later and the source from this page: `node converter/convert.mjs riotcity.zip eswat.zip aliensyn.zip shinobi5.zip wb33.zip wb3.zip tturfu.zip tturf.zip`

## Pad

All six games are for one or two players, on free play. In Shinobi you take turns, each with your own pad.

| Mega Drive | In the game |
|---|---|
| D-pad | Move |
| Start | Start, or join in. During your game: pause menu |
| C on the title screen or between games | Options |

| | A | B | C |
|---|---|---|---|
| Riot City, E-Swat | First button | Second button | |
| Alien Syndrome | Shoot | Shoot | |
| Shinobi | Ninja magic | Attack | Jump |
| Monster Lair | Jump | Shoot | Jump |
| Tough Turf | Punch | Kick | Jump |

- **Tough Turf:** A and B together duck. B and C together do a flying kick.
- **Monster Lair:** on the title, Start on pad 1 begins a game for one and Start on pad 2 a game for two. Nobody can join in later. The arcade's just as unfriendly.
- **Out of lives in Shinobi or Monster Lair?** Press Start during the countdown. No coin needed.
- **Out of energy in Tough Turf?** That's it, unless you turn on **CONTINUES** in the options. The arcade left the factory with none.

In the pause menu, up and down choose, and left, right or a button switches dithering. Monster Lair has its side bars there too. **Start** or **RESUME** goes back. There's no pause during story scenes, while choosing a character or between stages.

### If your shots go through the first alien boss

That's the arcade game, not a fault. I checked, having complained about it. Its body ignores every shot. Aim for the thin mouth just below the yellow lump while it's open. When the yellow head breaks loose, shoot that in its open mouth. Bombs fly over everything and only hurt where they land.

## Options

| Riot City | E-Swat |
|:--:|:--:|
| ![Riot City's options screen](screens/riot-options.png) | ![E-Swat's options screen](screens/eswat-options.png) |

| Alien Syndrome | Tough Turf |
|:--:|:--:|
| ![Alien Syndrome's options screen](screens/alien-options.png) | ![Tough Turf's options screen](screens/turf-options.png) |

Up and down choose, left and right change, and **Start** leaves. Apart from dithering and side bars, these are the arcade machine's own settings. They go back to normal each time you load the game.

- **Dithering** on is closest to the arcade's colours. Off gives plainer colours without the fine dots.
- **Riot City's bonus lives** come at 100,000, 1,000,000 and 2,000,000 on Normal. Easy starts at the same score and gives one more. Hard gives two, starting at 500,000. Hardest gives one, at 1,000,000.
- **Alien Syndrome** has difficulty, lives, time limit and demo sound, set to normal, 3, 150 and on.
- **Shinobi** has difficulty, lives, enemy bullets, mission text in English or Japanese, and demo sound, set to normal, 3, slow, English and on.
- **Monster Lair** has difficulty, lives, bonus life and demo sound, set to normal, 3, 50K 100K and on. **SIDE BARS** are off, which shows the scene right to the edges. On is the arcade's own picture.
- **Tough Turf** has difficulty, continues, starting energy, bonus energy and demo sound, set to normal, none, 6, 2 and on.
- In all of these but Riot City and E-Swat, leaving the screen starts the arcade program again.

## If it stops on a plain colour

| Colour | Meaning |
|---|---|
| White | The launcher, `app.md`, is damaged. Copy it again |
| Red | The FPGA isn't answering. Copy `app.md` and `mapper.rbf` again, together |
| Yellow | Not the right game file for this folder, or one from another version. Convert it again |
| Cyan | The sound part of the game file is damaged, or the program part in any game but Riot City and E-Swat. Copy or convert it again |
| Green | The game never took over. Please report it |
| Magenta | The launcher crashed, or the cartridge's memory wasn't ready. Try again, then report it |

If the menu doesn't recognise the file at all, check for OS 4.08 or later, and for an accidental `MEGA/MEGA` folder.

To uninstall, delete `MEGA/edapp/rct`, `MEGA/edapp/esw`, `MEGA/edapp/als`, `MEGA/edapp/s16` and the game files.
