![Ever16](docs/logo.png)

# Ever16

**Play Sega System 16 games on your Mega Drive or Genesis.** These hybrid ports use the console’s own 68000 and video display processor (VDP) alongside the FPGA in the Mega EverDrive Pro. You need a 60 Hz console, OS 4.08 or newer and your own MAME sets. Remove the 32X.

**Ever16 0.5 adds Golden Axe, Altered Beast, Bay Route and Dynamite Dux.** All ten games are supported by one download. If you have 0.4, keep your six converted games and merge the new `MEGA` folder to add the shared `s1b` core.

**[Open the online converter](https://misterpezz82.github.io/Ever16/)** · **[Download Ever16 for SD card](https://github.com/MisterPezz82/Ever16/releases/latest/download/Ever16.zip)** · [Setup & controls](docs/PLAY.md) · [Pezz's diary](docs/DIARY.md) · [Gallery](docs/GALLERY.md) · [Build guide](docs/BUILD.md) · [Credits](CREDITS.md)

The arcade board has a 68000 processor. The Mega Drive has a 68000 processor. I put those two facts side by side, felt extremely clever, and assumed the rest was typing. The first version drew its backgrounds like a dropped jigsaw. For the third game I suggested putting a second 68000 in the cartridge, which is the hardware equivalent of hiring someone to do my job, and it worked. So the next three all use the same trick, and my job is now mostly pointing. [The full confession is in the diary](docs/DIARY.md).

*Simulation screenshots from development builds. The Mega Drive video output is simulated here, so colours may look different on your TV.*

| Golden Axe | Altered Beast |
|:--:|:--:|
| ![Golden Axe gameplay 1](docs/screens/axe-1.png) | ![Altered Beast gameplay 1](docs/screens/beast-1.png) |
| ![Golden Axe gameplay 2](docs/screens/axe-2.png) | ![Altered Beast gameplay 2](docs/screens/beast-2.png) |

| Bay Route | Dynamite Dux |
|:--:|:--:|
| ![Bay Route gameplay 1](docs/screens/bay-1.png) | ![Dynamite Dux gameplay 1](docs/screens/dux-1.png) |
| ![Bay Route gameplay 2](docs/screens/bay-2.png) | ![Dynamite Dux gameplay 2](docs/screens/dux-2.png) |

| Riot City 0.8 | E-Swat 0.3 |
|:--:|:--:|
| ![Two players fighting in the street, stage 1](docs/screens/riot-stage1.png) | ![An officer leaps from a fire escape above a police car](docs/screens/eswat-street.png) |
| ![A brawl in a casino bar](docs/screens/riot-casino.png) | ![Two armoured officers on a rooftop](docs/screens/eswat-rooftop.png) |

| Shinobi 0.2 | Wonder Boy III: Monster Lair 0.1 |
|:--:|:--:|
| ![A ninja surrounded by divers in a harbour at night](docs/screens/shinobi-harbour.png) | ![Two players against a boss in a fedora and sunglasses](docs/screens/lair-boss6.png) |

| Tough Turf 0.2 | Alien Syndrome 0.3 |
|:--:|:--:|
| ![A man standing on a great many barrels](docs/screens/turf-stage2.png) | ![The last boss, a large pink gentleman with a face in his middle](docs/screens/alien-boss7.png) |

**No Mega EverDrive Pro?** Riot City has a shorter, scruffier twin that runs as an ordinary 4 MB Mega Drive ROM: [RiotCity-MD](https://github.com/MisterPezz82/RiotCity-MD). If this one's Schwarzenegger, that one's DeVito.

These are **simulation screenshots**, taken with the game running in an emulated Mega Drive on a PC. They aren't photos of my telly, which has suffered enough. [More of them here](docs/GALLERY.md).

## No games included. Bring your own

You need your own MAME ROM sets. I did wonder whether you could just rename them. You can't. The artwork has to be cut up for the console, some of the programs have to be adapted, two have to be decrypted first, and I have been gently asked to stop having ideas. The download has a converter that does the lot.

1. Unzip **Ever16.zip** and copy its `MEGA` folder onto the root of your SD card, merging it with the one already there.
2. [Open the online converter](https://misterpezz82.github.io/Ever16/) or open **Ever16 converter.html** from the ZIP to work offline.
3. Drop your ROM sets onto the page, one game or all ten. Leave them zipped.
4. Save the files it makes, and copy them anywhere on the SD card outside `MEGA`.
5. Open the game from the EverDrive menu.

Both versions process your ROMs locally in your browser. The online page works after you disconnect, as long as you keep it open. You still need the download for the MEGA folder on a new card. It makes exactly the file I've got, or it refuses to make one at all. I wish I had its standards.

| Game | Version | MAME set | Parent for split sets | File |
|---|---|---|---|---|
| Golden Axe | 0.3 | `goldnaxe3d` | `goldnaxe` | `Golden Axe.s1b` |
| Altered Beast | 0.2 | `altbeast5d` | `altbeast` | `Altered Beast.s1b` |
| Bay Route | 0.1 | `bayrouted` | `bayroute` | `Bay Route.s1b` |
| Dynamite Dux | 0.1 | `dduxd` | `ddux` | `Dynamite Dux.s1b` |
| Shinobi | 0.2 | `shinobi5` | `shinobi` | `Shinobi.s16` |
| Wonder Boy III: Monster Lair | 0.1 | `wb33` | `wb3` | `Monster Lair.s16` |
| Tough Turf | 0.2 | `tturfu` | `tturf` | `Tough Turf.s16` |
| Alien Syndrome | 0.3 | `aliensyn` | — | `Alien Syndrome.als` |
| Riot City | 0.8 | `riotcity` | — | `Riot City.rct` |
| E-Swat | 0.3 | `eswat` | — | `E-Swat.esw` |

Keep the key files in the ZIPs. Monster Lair needs `317-0089.key` and E-Swat needs `317-0130.key`.

**Save directly to your card.** In desktop Chrome or Edge, enter a folder name (default Sega System 16) and select **Choose location**. Pick the parent folder outside MEGA and confirm. Leave the name blank to use an existing folder directly. Drop in your ZIPs, then save the converted games together. Existing files are skipped and new files are verified after writing. You can also download each game manually.

**Optional SD check.** Back up your card, open either converter and choose **Check SD folder**. Select your games folder. The page compares files and subfolders against this pack offline, even if you renamed a game. It can update recognised Shinobi and Tough Turf 0.1 files directly. For earlier Alien Syndrome builds, drop in your `aliensyn.zip` first. Chrome and Edge can replace each recognised old file after you confirm. Other browsers offer a download. Unknown or modified files stay untouched. This checks game files only. Merge `MEGA` separately.

## What's actually running?

This isn't a whole arcade board squeezed into the FPGA. The Mega Drive's own video chip draws the picture in all ten games, and there are two ways of running the arcade program.

**Riot City and E-Swat** run it on **the Mega Drive's own 68000**. The FPGA in the EverDrive holds the arcade's video memory, recolours the artwork as it's copied, and plays the arcade's sound board: Z80, YM2151 and speech chip. So the Mega Drive does the actual work, and the expensive cartridge does the admin.

**The other eight** swap the jobs round. There's **a second 68000 inside the FPGA**, Jorge Cwik's FX68K, running the arcade program at the arcade's own 10 MHz. The Mega Drive's 68000 reads the pads and draws. If the drawing falls behind, a picture gets left out, but the game itself never slows down. This was my idea. I'd like that noted, as there won't be many.

**Shinobi, Monster Lair and Tough Turf** go one better and share a single FPGA design, so three games need only one folder on the card. Shinobi's program and Alien Syndrome's go in untouched. Monster Lair's is decrypted, and Start continues without a coin. Tough Turf's gets 70 bytes of ours, to stand in for a protection chip whose main job was reading the joystick.

The arcade could show thousands of colours. The Mega Drive gets 64 at a time and would like you to be grateful. Each scene has its own set, and some shades are mixed from fine dots. If it all looks a bit string vest on your telly, switch the dots off on the options screen or the pause menu.

## What actually ran on the telly?

| On my real Mega Drive and Mega EverDrive Pro | Result |
|---|---|
| Riot City 0.1 | It ran. The backgrounds were in there somewhere |
| Riot City 0.5 | Full-width picture, and it looked great |
| Riot City 0.7 | Ran, but one story picture had a strip missing from Paul's back |
| **Riot City 0.8, this one** | Tested and working. Paul has his whole back again |
| E-Swat 0.2 | "Seems to run great" |
| **E-Swat 0.3, this one** | The police car keeps its bumper, and the big ape fight is smooth. The last boss works too, and I'm as surprised as you are that I've seen him |
| Alien Syndrome 0.1 | Round 1 "seems really good", and the bosses' flicker is hardly noticeable. The character select screen was missing some faces, and the title flickered as it came together |
| Alien Syndrome 0.2 | The title, the character select screen and the sound all seem right. When the "go to the exit" sign came up, it flickered and the game dropped frames until the round ended |
| Alien Syndrome 0.3 | Tested and working, exit sign included |
| **Alien Syndrome 0.3 with a letter fix, this one** | Working. For a moment, the ranking could show the wrong letters. It doesn't now. The rest is the 0.3 above |
| Shinobi 0.1 | "Overall it works fine." The changes between scenes looked a bit glitchy |
| **Shinobi 0.2, this one** | In simulation, the changes between scenes match the arcade's, only slower |
| Monster Lair 0.1, first go | A blue screen. Just the blue screen |
| **Monster Lair 0.1, this one** | "Perfect." I don't know what came over me |
| Tough Turf 0.1 | Seemed to work, apart from a lorry with no road |
| **Tough Turf 0.2, this one** | In simulation, the lorry has a road |

I’ve tried the four new games on hardware. Expect a few bugs. The Mega Drive’s VDP still draws every frame, and in **Golden Axe** a few sprites flicker when things get busy. Some letters between levels also lose their inner detail and look solid. If you spot a problem, please tell me the game, stage, console model and what was happening. A photo or short clip helps.

## Known rough edges

- Shinobi's changes between scenes take about half as long again as the arcade's, with a short pause before each one. In a few stages, someone standing behind a bush or a wall hops in front of it while the picture dissolves.
- At the very ends of a Tough Turf stage, the last eight dots are a mirror image of the eight next to them. The arcade kept that strip covered, so nobody had drawn it.
- Shinobi's third boss can need more sprites than the console has. If you use the clone magic there, some of his statues vanish for a second or two.
- Monster Lair shows the strips at the sides that the arcade hid behind black bars, so things can pop up there, and the picture shifts a little at the end of each platform part. If that bothers you, **SIDE BARS** in the options brings the bars back.
- In Monster Lair a second player has to be there from the start. The arcade's the same.
- Tough Turf's biggest crowds can lose bits of people for a moment, and some greys and browns are a little off.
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

Unofficial hobby project by **Pezz 82**. No affiliation with or endorsement by Sega, Westone, Sunsoft, Krikzz or anyone else named here. Ever16's own code is GPL-3.0-or-later. The games, their artwork and the screenshots belong to their owners and aren't covered by that licence.
