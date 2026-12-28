# Building Ever16

[Home](../README.md) · [Source credits](../CREDITS.md)

You don't need any of this to play. It's for the curious and the brave.

## Shared scaling core in 0.5

The four `.s1b` games use `games/s1b-core`. From there create `build/` and run `bash tools/launcher.sh`. The Quartus wrapper assumes a local Linux environment at `/opt/everboy-tools` (replace the path with your local installation). The Quartus 13.1 project is `fpga/mega-pro.qpf`. Copy `rtl/*.hex` to `fpga/` before a manual build. Compile each console program from its own folder using `mkdir -p build` and `bash tools/host.sh LIVE`.

The four new .bin files hold console code and precomputed layout and colour decisions. The paired JSON records the offsets to fill from the supplied chips. `src/scaling.js` rebuilds the tile graphics, sprite scenes, program, samples and checksum. `src/sets.js` lists the chip CRCs. Use `python converter/bundle.py "Ever16 converter.html"` from the repository to package the supplied tables. Regenerating the new tables from development recordings is separate from bundling this release.

## What's where

| Folder | Contents |
|---|---|
| `converter` | Makes the game files from your ROMs. `page.html` and `src` become the single web page |
| `converter/data` | What the converter adds: our console code, colour choices and lists of addresses. The first six use `make-data.py` |
| `games/*/host` | The code that runs beside the arcade program on the console, in C and 68000 assembly |
| `games/system16-core` | The FPGA design, launcher and simulation that Shinobi, Monster Lair and Tough Turf share |
| `games/*/launcher` | The small program the EverDrive starts first |
| `games/*/rtl`, `fpga` | The FPGA design and its Quartus project, for the Mega EverDrive Pro's EP4CE15 |
| `games/*/tools`, `sim`, `study` | Workshop scripts: colour fitting, simulation and measurements |

The workshop scripts are here as they were used, warts and all. Several need your own ROMs and hours of captures from MAME, and some expect files that others make first.

## No ROM data, on purpose

`converter/data` has no arcade artwork, sound, programs or colour tables. Where Riot City's and E-Swat's console code repeats a few arcade instructions, `host/crt.S` leaves a hole marked `ARCADE`, and the converter fills it from your ROMs. Shinobi has one for 24 colours in `host/game.c`. The arcade's colours are fetched the same way. For 0.4 the project was checked against those six ROM sets. All that turned up were number lists such as 1, 2, 3, ordinary words, and scraps of up to 15 bytes such as a loop that clears memory, which every 68000 programmer writes much the same way.

## The converter

```sh
python converter/bundle.py "Ever16 converter.html"
```

That uses Python only. The command line version, `node converter/convert.mjs`, needs Node 18 or later. Both check the finished files against these:

| File | Bytes | SHA-256 |
|---|---|---|
| `Riot City.rct` | 3,735,552 | `f5b7139d0a09fcf7e18c23daf324cdc757a231fa57d589cb38e551c3f7e8395f` |
| `E-Swat.esw` | 3,997,696 | `487f0cd1a0291eab373a70600ed783664b972ac452d38438f3386caf3ced92c4` |
| `Alien Syndrome.als` | 3,997,696 | `b9e17e90145dd0d5e5387dc1aa2a79281df6c329ede3577c9f31b389e7fb927a` |
| `Golden Axe.s1b` | 3,866,624 | `98893e3ffbbae4dc827702e6c695893933f5a82d8155793104e40a34aa4c0964` |
| `Altered Beast.s1b` | 3,473,408 | `0bdd0b7d6b404a78b68efe6eaa8eef5a4d2351b8aa987617f0bfe2d80dd1d327` |
| `Bay Route.s1b` | 2,424,832 | `6b1800f2fa2f0a1baace444f6b68ae6451af399f5a9179728bca4728a0f5bde7` |
| `Dynamite Dux.s1b` | 2,785,280 | `5affca7bf79302163a9cdf09b1b9adc0b577996b6ba8134e186e502e5b3386c6` |
| `Shinobi.s16` | 3,997,696 | `80ee8e0989ad47c589cb590118fd164c11e20dbead512b634e89c7821b56bda8` |
| `Monster Lair.s16` | 3,997,696 | `78bcb30ff2bca9abf91686ec6d2795366604be123bb56ee58a29e6231cb792be` |
| `Tough Turf.s16` | 3,997,696 | `5102483de260d7bef3844426ba04e000ef2330ea428a364569d924c53642bb5b` |

What it does: undoes E-Swat's and Monster Lair's FD1094 encryption with the key from your set, moves the arcade's hardware addresses to where the cartridge has them, repacks tiles, cuts the arcade's big sprites into Mega Drive ones, then adds the console code, colour choices and sound data. Alien Syndrome's and Shinobi's programs go in unchanged. Monster Lair's has four places changed so that Start continues without a coin. Tough Turf's gets the 70 bytes in `games/tough-turf/tools/mcu.S`, which do the work of the board's 8751.

## Console code and FPGA

Use Linux or WSL with `gcc-m68k-linux-gnu` and Python 3. From a game's folder:

```sh
bash tools/host.sh LIVE
bash tools/launcher.sh
```

For Shinobi, Monster Lair and Tough Turf, run the second line in `games/system16-core` instead. To run their simulations, copy that folder's `rtl`, `fpga`, `launcher`, `sim` and `tools` into the game's folder, keeping the game's own files where both have one.

`build/app.md` is the launcher. It's a Mega Drive program, not a Markdown file. A rebuild gives the same bytes as the release with GCC from Ubuntu's packages, but another version may not.

The FPGA build uses Quartus II 13.1 with Cyclone IV E support. `tools/fit.sh` (Riot City) and `tools/quartus.sh` (all the others) expect the same isolated setup as [EverBoy](https://github.com/MisterPezz82/EverBoy/blob/main/docs/BUILD.md). With Quartus on your own path, copy `rtl/*.hex` (and `rtl/*.mem`, where there are any) into `fpga` and open `fpga/mega-pro.qpf`. The result goes on the card as `mapper.rbf`.

| | Riot City | E-Swat | Alien Syndrome | Shinobi, Monster Lair and Tough Turf |
|---|---|---|---|---|
| Logic elements, of 15,408 | 7,632 | 8,334 | 13,595 | 13,735 |
| Worst setup slack | 2.108 ns | 1.440 ns | 2.349 ns | 3.322 ns |

The extra 68000 is why the last two fill 88% and 89% of the chip. There isn't room for a third idea.

The external pins have no timing constraints, so those figures cover the inside of the chip only.

## How it was tested

- **On a console:** see the [table on the front page](../README.md#what-actually-ran-on-the-telly).
- **Stages:** all 18 of Riot City's for 1,800 frames each, and all 15 of E-Swat's for 14,000 frames each, played with random buttons in MAME's Mega Drive. No crash. For Alien Syndrome 0.3, 30 recordings of the arcade game in MAME, covering all seven rounds and their bosses, were played through the console code for 2,600 frames each. For Shinobi 0.2 it was 39 recordings and 251,636 frames in all, for Monster Lair 25 of 30,000 frames each, and for Tough Turf 16 of 19,900 frames each. Between them they cover every stage and boss. No crash and no missing artwork, apart from one sprite missing from one picture in Tough Turf 0.2.
- **FPGA:** the design ran in Verilator beside the emulated console, and every word it returned was compared with a reference: 1,679,759 reads for Riot City 0.8 and 5,132,581 for E-Swat 0.3, which includes one run of a private boss test version. None differed. Alien Syndrome ran the same way with both 68000s and the sound board: 0.2 from the title and through the options to the last boss, and 0.3 through round 1 with the exit sign up for 370 pictures. Some of those runs used private test versions. Every word was right. Shinobi, Monster Lair and Tough Turf went from the launcher into play the same way, and through their continue screens, with every word right. For Shinobi and Tough Turf that was 0.1. Their 0.2 went from the launcher into the first stage, 473,369 and 711,844 words, all right. Most of their stages have only been through the recordings. Alien Syndrome's letter fix was tested the same way, but the finished file itself only in the pieces it's made of.
- **Sound:** the board was compared with MAME's, not with a real arcade machine.
- **Monster Lair's decrypted program:** run in MAME beside the original encrypted board through all 14 rounds, 9,500 frames each. Every byte of the board's memory matched.
- **Converter:** all ten files came out identical to the tested ones, from the command line and from the web page in Chrome and Edge with the network off.
