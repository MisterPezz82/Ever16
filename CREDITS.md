# Credit where it's due

If I ever claim that I sat down one evening and reverse-engineered an arcade board, please send me back to this page.

## The arcade

- **Sega and Westone** made Riot City, and **Sega** made E-SWAT: Cyber Police, Alien Syndrome and Shinobi. **Sega and Westone** also made Wonder Boy III: Monster Lair, and **Sunsoft and Sega** made Tough Turf. The games are theirs. None of them is included here.
- **The [MAME](https://github.com/mamedev/mame) developers** worked out how all this hardware behaves. Nearly everything here was learned from MAME, or checked against it.
- **Nicola Salmoria, Andreas Naive and Charles MacDonald** wrote MAME's FD1094 code. The converter's version is a translation of theirs into JavaScript, and it's the only reason E-Swat and Monster Lair can be decrypted at all.
- **Juergen Buchmueller, Mike Balfour, Howie Cohen, Olivier Galibert and Aaron Giles** wrote MAME's uPD7759 speech chip. Ours follows theirs closely.
- **Aaron Giles** wrote [ymfm](https://github.com/aaronsgiles/ymfm), the YM2151 that MAME uses. Our sound chip was written for this project, then fitted and checked against MAME's sound.

## The cartridge

- **Krikzz**, creator of the EverDrive, for the hardware, the [mapper example](https://github.com/krikzz/mega-ed-pub) our board connections come from, and EDAPP, which lets the menu open a game with somebody else's peculiar add-on.
- **Jorge Cwik** for [FX68K](https://github.com/ijor/fx68k), the 68000 that runs Alien Syndrome, Shinobi, Monster Lair and Tough Turf inside the FPGA. It copies the real chip cycle by cycle, which is more attention to detail than I've ever given anything.
- **Daniel Wallner**, **Sorgelig** and the T80 contributors for the Z80 processor that runs the sound board.
- Thanks to the people behind **GHDL, Verilator, GCC, binutils, Python, NumPy, Pillow** and [Raetro's FPGA tool environment](https://github.com/raetro/sdk-docker-fpga).

## The bit with my name on it

**MisterPezz82 / Pezz 82** chose the games, made the decisions, tested on a real console and reported the failures. **Anthropic's Claude** wrote the console code, FPGA logic, converter, logo, tests and documentation. The upstream developers didn't sign off on this experiment. Please bring Ever16 bugs here, not to them.

## Sources and terms

| Part | Files | Terms |
|---|---|---|
| Ever16's own code | Everything not listed below | [GPL-3.0-or-later](licences/GPL-3.0.txt) |
| FD1094 decryption | `converter/src/fd1094.js`, from MAME | [BSD-3-Clause](licences/BSD-3-Clause.txt) |
| Speech chip | `games/*/rtl/upd7759.sv`, `upd_step.hex`, after MAME | BSD-3-Clause for MAME's part, GPL-3.0-or-later for ours |
| YM2151 | `games/*/rtl/opm*`, checked against ymfm | GPL-3.0-or-later. ymfm's BSD-3-Clause notice is included too |
| Board interface | `games/*/rtl/top.sv`, `dac.sv`, `games/*/fpga/mega-pro.qsf`, from Krikzz's example | MIT for his part, GPL-3.0-or-later for ours |
| 68000 | `fx68k`, `microrom.mem` and `nanorom.mem` in the `rtl` folders of `games/alien-syndrome` and `games/system16-core`, copyright (c) 2018 by Jorge Cwik | GPL-3.0-or-later |
| Z80 | `games/*/rtl/t80` | T80's own permissive licence, in each file |

The full notices are in [NOTICES.txt](NOTICES.txt) and in the download. The EverDrive OS and Quartus are not included.

The screenshots show Sega's, Westone's and Sunsoft's games. They belong to their owners and are excluded from the software licence. Product names are used to say what works with what.

**Think something here is yours and should be credited differently, or shouldn't be here?** Please [open an issue](https://github.com/MisterPezz82/Ever16/issues) and I'll sort it out.

## Ever16 0.5

The shared s1b core continues to use FX68K and T80. See [core licences](games/s1b-core/LICENSES.txt). Claude Code and OpenAI Codex assisted with development, conversion and testing. Gameplay captures in the gallery come from simulation.
