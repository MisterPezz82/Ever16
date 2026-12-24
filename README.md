![Ever16](docs/logo.png)

# Ever16

**Play Sega System 16 arcade games on a real Mega Drive or Genesis, through a Mega EverDrive Pro.** Three games so far: **Riot City**, **E-SWAT: Cyber Police** and, new in this one, **Alien Syndrome**. No 32X, and no arcade cabinet to get up the stairs.

**[Download Ever16 for SD card](https://github.com/MisterPezz82/Ever16/releases/latest/download/Ever16.zip)** · [Setup & controls](docs/PLAY.md) · [Pezz's diary](docs/DIARY.md) · [Gallery](docs/GALLERY.md) · [Build guide](docs/BUILD.md) · [Credits](CREDITS.md)

The arcade board has a 68000 processor. The Mega Drive has a 68000 processor. I put those two facts side by side, felt extremely clever, and assumed the rest was typing. The first version drew its backgrounds like a dropped jigsaw. For the third game I suggested putting a second 68000 in the cartridge, which is the hardware equivalent of hiring someone to do my job, and it worked. [The full confession is in the diary](docs/DIARY.md).

| Riot City 0.8 | E-Swat 0.3 |
|:--:|:--:|
| ![Two players fighting in the street, stage 1](docs/screens/riot-stage1.png) | ![An officer leaps from a fire escape above a police car](docs/screens/eswat-street.png) |
| ![A brawl in a casino bar](docs/screens/riot-casino.png) | ![Two armoured officers on a rooftop](docs/screens/eswat-rooftop.png) |

| Alien Syndrome 0.3 | |
|:--:|:--:|
| ![Two players among the aliens in round 2](docs/screens/alien-round2.png) | ![The last boss, a large pink gentleman with a face in his middle](docs/screens/alien-boss7.png) |

**No Mega EverDrive Pro?** Riot City has a shorter, scruffier twin that runs as an ordinary 4 MB Mega Drive ROM: [RiotCity-MD](https://github.com/MisterPezz82/RiotCity-MD). If this one's Schwarzenegger, that one's DeVito.

These are **simulation screenshots**, taken with the game running in an emulated Mega Drive on a PC. They aren't photos of my telly, which has suffered enough. [More of them here](docs/GALLERY.md).

## No games included. Bring your own

You need your own MAME ROM sets. I did wonder whether you could just rename them. You can't. The artwork has to be cut up for the console, two of the programs have to be adapted, E-Swat's has to be decrypted first, and I have been gently asked to stop having ideas. The download has a converter that does the lot.

1. Unzip **Ever16.zip** and copy its `MEGA` folder onto the root of your SD card, merging it with the one already there.
2. Open **Ever16 converter.html** in your web browser. There's nothing to install.
3. Drop `riotcity.zip`, `eswat.zip`, `aliensyn.zip` or any mixture onto the page. Leave them zipped.
4. Save the `Riot City.rct`, `E-Swat.esw` or `Alien Syndrome.als` it makes, and copy it anywhere on the SD card outside `MEGA`.
5. Open the game from the EverDrive menu.

Your ROMs never leave your computer. The page is one file, it blocks its own internet access, and it works with the cable pulled out. It makes exactly the file I've got, or it refuses to make one at all. I wish I had its standards.

| Game | MAME set | Makes |
|---|---|---|
| Riot City (Japan) | `riotcity` | `Riot City.rct` |
| E-Swat (set 4, World) | `eswat`, including `317-0130.key` | `E-Swat.esw` |
| Alien Syndrome (set 4, System 16B, unprotected) | `aliensyn` | `Alien Syndrome.als` |

Other versions won't work, and the page will tell you which files are missing, with the quiet patience of a librarian. Please don't ask me where to find ROMs.

You also need EverDrive OS 4.08 or later and a console running at **60 Hz**. PAL 50 Hz is untested.

## What's actually running?

This isn't a whole arcade board squeezed into the FPGA. The Mega Drive's own video chip draws the picture in all three games, and there are two ways of running the arcade program.

**Riot City and E-Swat** run it on **the Mega Drive's own 68000**. The FPGA in the EverDrive holds the arcade's video memory, recolours the artwork as it's copied, and plays the arcade's sound board: Z80, YM2151 and speech chip. So the Mega Drive does the actual work, and the expensive cartridge does the admin.

**Alien Syndrome** swaps the jobs round. There's **a second 68000 inside the FPGA**, Jorge Cwik's FX68K, running the arcade program untouched at the arcade's own 10 MHz. The Mega Drive's 68000 reads the pads and draws. If the drawing falls behind, a picture gets left out, but the game itself never slows down. This was my idea. I'd like that noted, as there won't be many.

The arcade could show thousands of colours. The Mega Drive gets 64 at a time and would like you to be grateful. Each scene has its own set, and some shades are mixed from fine dots. If it all looks a bit string vest on your telly, switch the dots off on the options screen or the pause menu.

## What actually ran on the telly?

| On my real Mega Drive and Mega EverDrive Pro | Result |
|---|---|
| Riot City 0.1 | It ran. The backgrounds were in there somewhere |
| Riot City 0.5 | Full-width picture, and it looked great |
| Riot City 0.7 | Ran, but one story picture had a strip missing from Paul's back |
| **Riot City 0.8, this one** | **Not reported yet.** It puts Paul back together in simulation |
| E-Swat 0.2 | "Seems to run great" |
| **E-Swat 0.3, this one** | The police car keeps its bumper, and the big ape fight is smooth. **The last boss hasn't been tried on a console**, partly because I'd have to get there |
| Alien Syndrome 0.1 | Round 1 "seems really good", and the bosses' flicker is hardly noticeable. The character select screen was missing some faces, and the title flickered as it came together |
| Alien Syndrome 0.2 | The title, the character select screen and the sound all seem right. When the "go to the exit" sign came up, it flickered and the game dropped frames until the round ended |
| **Alien Syndrome 0.3, this one** | "Runs fine." That's my entire report. The exit sign is sorted out in simulation, and I didn't think to mention it by name |

Everything else is simulation. Every stage of all three games has been run there with a pretend player mashing buttons, without a crash. It has no strategy, no fear and no idea what's going on, which makes it a fair model of me.

## Known rough edges

- The arcade's processor runs at 10 MHz and the Mega Drive's at 7.67, so busy fights in Riot City and E-Swat can drop pictures. In simulation, E-Swat's last boss with two armoured players ran at 93 to 100% speed and about 37 to 40 pictures a second.
- New enemy poses can turn up a frame or two late when a crowd arrives.
- E-Swat's fullest scenes can lose bits of scenery.
- Alien Syndrome's bosses in rounds 3 and 4 can need more sprites than the console has, so bits of them can go missing. Round 1's floor is a touch warmer than the arcade's. Think of it as a rug.
- Alien Syndrome's "go to the exit" sign flashes very fast. The arcade's does too, so I'm not allowed to fix it.
- Alien Syndrome's title stands still for a frame or two as each panel lands.
- Riot City's continue, game over, ranking and ending screens haven't been checked.
- Nothing is saved: no scores and no options. Your high score will have to live on in your heart.

[Report a problem](https://github.com/MisterPezz82/Ever16/issues) with your console model, region, EverDrive OS version, the game and where it went wrong. Please leave ROMs and game files out of reports.

## A word about the AI slop

Yes. Loads. The code, FPGA logic, converter, logo, tests and this page were made with AI, Anthropic's Claude, including the jokes about me, which it took to rather quickly. I supplied the idea, the console, the decisions and a man on a sofa squinting at a bumper. Please judge it by what it does on your telly, and have a look at the source.

The clever bits stand on other people's work: **the MAME developers, Krikzz, Jorge Cwik, Daniel Wallner, Sorgelig** and more. [Full acknowledgements and licences](CREDITS.md).

Unofficial hobby project by **Pezz 82**. No affiliation with or endorsement by Sega, Westone, Krikzz or anyone else named here. Ever16's own code is GPL-3.0-or-later. The games, their artwork and the screenshots belong to their owners and aren't covered by that licence.
