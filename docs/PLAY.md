# Playing Ever16

Setting it up, explained slowly, because that's how I need it.

[Home](../README.md) · [Download](https://github.com/MisterPezz82/Ever16/releases/latest/download/Ever16.zip)

## First run

1. You need a Mega Drive or Genesis running at **60 Hz**, a **Mega EverDrive Pro** with OS 4.08 or later, and one or two controllers. PAL 50 Hz is untested.
2. Back up the card. Unzip the download and merge its `MEGA` folder into the root of the card. If your file manager wants to replace the whole folder, copy just `rct`, `esw` and `als` into the existing `MEGA/edapp`.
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
│       └── als/        Alien Syndrome
│           ├── app.md
│           ├── config.txt
│           └── mapper.rbf
└── Arcade/
    ├── Riot City.rct
    ├── E-Swat.esw
    └── Alien Syndrome.als
```

4. Eject safely, insert the card with the power off and open the game from the EverDrive menu. Open the game, not `app.md`.

## The converter

Open **Ever16 converter.html** in a web browser and drop your MAME ZIP files onto it. It checks them, makes the game file and gives you a **Save** button. It's been tested in Chrome and Edge on Windows. Current Firefox and Safari should work, but I haven't tried them.

- It needs MAME's `riotcity`, `eswat` or `aliensyn` set, one for each game you want. For E-Swat that's set 4, World, including its key file `317-0130.key`. For Alien Syndrome it's set 4, System 16B, unprotected.
- Files are recognised by their contents, so their names don't matter. Merged sets are fine.
- If a file is missing or from another version, it tells you which one.
- It only offers a file identical to the one I tested.

Prefer a command line? With Node 18 or later and the source from this page: `node converter/convert.mjs riotcity.zip eswat.zip aliensyn.zip`

## Pad

All three games are for one or two players, on free play.

| Mega Drive | In the game |
|---|---|
| D-pad | Move |
| A / B | The arcade's two buttons. In Alien Syndrome both of them shoot |
| Start | Start, or join in. During your game: pause menu |
| C on the title screen or between games | Options |

In the pause menu, up and down choose, and left, right or a button switches dithering. **Start** or **RESUME** goes back. There's no pause during story scenes, while choosing a character or between stages.

### If your shots go through the first alien boss

That's the arcade game, not a fault. I checked, having complained about it. Its body ignores every shot. Aim for the thin mouth just below the yellow lump while it's open. When the yellow head breaks loose, shoot that in its open mouth. Bombs fly over everything and only hurt where they land.

## Options

| Riot City | E-Swat |
|:--:|:--:|
| ![Riot City's options screen](screens/riot-options.png) | ![E-Swat's options screen](screens/eswat-options.png) |

![Alien Syndrome's options screen](screens/alien-options.png)

Up and down choose, left and right change, and **Start** leaves. Apart from dithering, these are the arcade machine's own settings. They go back to normal each time you load the game.

- **Dithering** on is closest to the arcade's colours. Off gives plainer colours without the fine dots.
- **Riot City's bonus lives** come at 100,000, 1,000,000 and 2,000,000 on Normal. Easy starts at the same score and gives one more. Hard gives two, starting at 500,000. Hardest gives one, at 1,000,000.
- **Alien Syndrome** has difficulty, lives, time limit and demo sound, set to normal, 3, 150 and on. Leaving the screen starts the arcade program again.

## If it stops on a plain colour

| Colour | Meaning |
|---|---|
| White | The launcher, `app.md`, is damaged. Copy it again |
| Red | The FPGA isn't answering. Copy `app.md` and `mapper.rbf` again, together |
| Yellow | Not the right game file for this folder, or one from another version. Convert it again |
| Cyan | The sound part of the game file is damaged, or the program part in Alien Syndrome. Copy or convert it again |
| Green | The game never took over. Please report it |
| Magenta | The launcher crashed, or the cartridge's memory wasn't ready. Try again, then report it |

If the menu doesn't recognise the file at all, check for OS 4.08 or later, and for an accidental `MEGA/MEGA` folder.

To uninstall, delete `MEGA/edapp/rct`, `MEGA/edapp/esw`, `MEGA/edapp/als` and the game files.
