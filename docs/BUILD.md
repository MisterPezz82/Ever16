# Building Ever16

[Home](../README.md) · [Source credits](../CREDITS.md)

You don't need any of this to play. It's for the curious and the brave.

## What's where

| Folder | Contents |
|---|---|
| `converter` | Makes the game files from your ROMs. `page.html` and `src` become the single web page |
| `converter/data` | What the converter adds: our console code, colour choices and lists of addresses. Built by `make-data.py` |
| `games/*/host` | The code that runs beside the arcade program on the console, in C and 68000 assembly |
| `games/*/launcher` | The small program the EverDrive starts first |
| `games/*/rtl`, `fpga` | The FPGA design and its Quartus project, for the Mega EverDrive Pro's EP4CE15 |
| `games/*/tools`, `sim`, `study` | Workshop scripts: colour fitting, simulation and measurements |

The workshop scripts are here as they were used, warts and all. Several need your own ROMs and hours of captures from MAME, and some expect files that others make first.

## No ROM data, on purpose

`converter/data` has no arcade artwork, sound, programs or colour tables. Where Riot City's and E-Swat's console code repeats a few arcade instructions, `host/crt.S` leaves a hole marked `ARCADE`, and the converter fills it from your ROMs. The arcade's colours are fetched the same way. Before release, every public file was searched for pieces of all three ROM sets. All that turned up were number lists such as 1, 2, 3 and ordinary words.

## The converter

```sh
python converter/bundle.py "Ever16 converter.html"
```

That uses Python only. The command line version, `node converter/convert.mjs`, needs Node 18 or later. Both check the finished files against these:

| File | Bytes | SHA-256 |
|---|---|---|
| `Riot City.rct` | 3,735,552 | `f5b7139d0a09fcf7e18c23daf324cdc757a231fa57d589cb38e551c3f7e8395f` |
| `E-Swat.esw` | 3,997,696 | `487f0cd1a0291eab373a70600ed783664b972ac452d38438f3386caf3ced92c4` |
| `Alien Syndrome.als` | 3,997,696 | `bda7a0d80566a7130462fed46fa6d63d327a146a5312ed898f108b051f4439c6` |

What it does: undoes E-Swat's FD1094 encryption with the key from your set, moves the arcade's hardware addresses to where the cartridge has them, repacks tiles, cuts the arcade's big sprites into Mega Drive ones, then adds the console code, colour choices and sound data. Alien Syndrome's program goes in unchanged.

## Console code and FPGA

Use Linux or WSL with `gcc-m68k-linux-gnu` and Python 3. From `games/riot-city`, `games/e-swat` or `games/alien-syndrome`:

```sh
bash tools/host.sh LIVE
bash tools/launcher.sh
```

`build/app.md` is the launcher. It's a Mega Drive program, not a Markdown file. A rebuild gives the same bytes as the release with GCC from Ubuntu's packages, but another version may not.

The FPGA build uses Quartus II 13.1 with Cyclone IV E support. `tools/fit.sh` (Riot City) and `tools/quartus.sh` (the other two) expect the same isolated setup as [EverBoy](https://github.com/MisterPezz82/EverBoy/blob/main/docs/BUILD.md). With Quartus on your own path, copy `rtl/*.hex` (and Alien Syndrome's `rtl/*.mem`) into `fpga` and open `fpga/mega-pro.qpf`. The result goes on the card as `mapper.rbf`.

| | Riot City | E-Swat | Alien Syndrome |
|---|---|---|---|
| Logic elements, of 15,408 | 7,632 | 8,334 | 13,595 |
| Worst setup slack | 2.108 ns | 1.440 ns | 2.349 ns |

The extra 68000 is why Alien Syndrome fills 88% of the chip. There isn't room for a third idea.

The external pins have no timing constraints, so those figures cover the inside of the chip only.

## How it was tested

- **On a console:** see the [table on the front page](../README.md#what-actually-ran-on-the-telly).
- **Stages:** all 18 of Riot City's for 1,800 frames each, and all 15 of E-Swat's for 14,000 frames each, played with random buttons in MAME's Mega Drive. No crash. For Alien Syndrome 0.3, 30 recordings of the arcade game in MAME, covering all seven rounds and their bosses, were played through the console code for 2,600 frames each. No crash and no missing artwork.
- **FPGA:** the design ran in Verilator beside the emulated console, and every word it returned was compared with a reference: 1,679,759 reads for Riot City 0.8 and 5,132,581 for E-Swat 0.3, which includes one run of a private boss test version. None differed. Alien Syndrome ran the same way with both 68000s and the sound board: 0.2 from the title and through the options to the last boss, and 0.3 through round 1 with the exit sign up for 370 pictures. Some of those runs used private test versions. Every word was right.
- **Sound:** the board was compared with MAME's, not with a real arcade machine.
- **Converter:** all three files came out identical to the tested ones, from the command line and from the web page in Chrome and Edge with the network off.
