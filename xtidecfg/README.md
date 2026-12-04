# XTIDECFG: writing the boot ROM of a PicoGUS v2.1

The PicoGUS v2.1 THT card can carry a boot ROM: a flash chip (U15, SST39SF010A) that the PC sees as a 32 KB
option ROM at C8000h, D0000h or D8000h. The chip is wired to the ISA bus only, so the PicoGUS firmware cannot
write it; a program on the PC has to. `XTIDECFG.COM`, the configuration and flashing program of the
[XTIDE Universal BIOS](https://www.xtideuniversalbios.org/) project, does that, and it writes any ROM image, not
only the XTIDE Universal BIOS.

It is included here unchanged, as the XTIDE Universal BIOS project publishes it. It is not part of PicoGUS and
has its own licence and authors: see [Origin and licence](#origin-and-licence).

**Not run on a PicoGUS yet.** What follows comes from reading XTIDECFG's source, the card's schematic and the
flash chip's data sheet.

## What you need

* A PicoGUS v2.1 THT with the boot ROM parts fitted (U15, U16, U17), and a firmware that has
  `pgusinit /bootrom`.
* A card that lets the PC write the chip: **v2.1.1 or later**, or a v2.1.0 card with the two wires of
  `hw-tht-v2.1/docs/v2.1.0-flash-write-mod.md`. On an unchanged v2.1.0 card the chip is read-only.
* The ROM image as a file of at most 32 KB (32768 bytes).

## Writing an image

1. Start DOS without a memory manager (no EMM386, QEMM or the like: press F5 at "Starting MS-DOS"). A memory
   manager can lay its own memory over the ROM's addresses, and the writes then never reach the chip.
2. Switch ROM shadowing off for the address in the PC's setup, if it has such a setting.
3. Switch the ROM on, at an address nothing else in the PC uses:

   ```
   pgusinit /bootrom d000 /save
   ```

   `c800`, `d000` and `d800` are possible. `/save` keeps it for the next start.
4. Start `XTIDECFG` and choose:
   * **Load BIOS from file**, and pick the image.
   * **Flash EEPROM**, and in that menu:
     * **EEPROM type**: `SST39SFx`
     * **EEPROM address**: the address of step 3, `D000` for `/bootrom d000`
     * **Generate checksum byte**: `Yes` for an option ROM (an image that starts with the bytes 55h AAh), `No`
       for anything else. With `Yes`, the last byte of the ROM is set so that its checksum is right; a ROM
       whose checksum was right already stays as it is.
     * **Start flashing**
5. "EEPROM was written successfully." ends it, after a few seconds at most. For an option ROM, XTIDECFG then
   restarts the PC ("Close dialog to reboot."), and the PC's BIOS finds the new ROM during start-up.

XTIDECFG first asks the chip for its type and writes nothing if the answer is not an SST39SF flash. It then
compares the chip with the image in 4 KB steps, erases and writes only the steps that differ, checks every byte
as it is written and the whole image once more at the end. An image shorter than 32 KB is filled up with
zeroes.

## If it does not work

* **"EEPROM of type not found."** The chip did not answer the identification command. The ROM is off (step 3),
  the address in XTIDECFG is another one than `pgusinit` set, a memory manager or ROM shadowing is in the way,
  or the card cannot write the chip (an unchanged v2.1.0).
* **"The selected EEPROM type requires the address to be 32 kiB aligned"**: `C800`, `D000` and `D800` are, so
  check the address for a typing error.
* **"Timeout when polling EEPROM." or "EEPROM did not return the same byte that was written."** The chip
  answered but a write failed. One cause is an image of more than 32 KB: XTIDECFG takes up to 64 KB for this
  chip type, but the PicoGUS shows only 32 KB of the chip, so the second half has nowhere to go. The first half
  is in the chip by then; write an image of at most 32 KB over it.
* **The PC no longer starts with the new ROM.** Hold BOOTSEL on the card's module while the PC starts: the
  firmware does not run, and the ROM stays off. When DOS is up, press RUN on the module, so the firmware starts
  and switches the ROM on, and write a good image. Or take the chip out of its socket.

## Origin and licence

| File | What it is | SHA-256 |
|---|---|---|
| `xtidecfg.com` | XTIDE Universal BIOS Configurator v2, revision 638 (2026-06-09), from <https://www.xtideuniversalbios.org/binaries/r638/xtidecfg.com> | `646a47f866b06d469b742ccac224a40f609387a0ea7f4d69194545b3d973fc84` |
| `license.txt` | its licence, the GNU General Public License version 2, as in the project's source | `189b1af95d661151e054cea10c91b3d754e4de4d3fecfb074c1fb29476f7167b` |
| `xtcfgsrc.zip` | the source it was built from: `trunk` of <https://www.xtideuniversalbios.org/svn/xtideuniversalbios> at revision 638, complete | `3a52b6a8fe04773fd19e8b01493fe597d14a0b3acdd32feb96540ca29622d449` |

XTIDE Universal BIOS and Associated Tools, Copyright (C) 2009-2010 by Tomi Tilli, 2011-2025 by XTIDE Universal
BIOS Team. It is free software under the GNU General Public License, version 2 or (at your option) any later
version, and comes with no warranty. The licence asks that whoever passes the program on also passes on its
source and the licence text, which is why both are here; keep the three files together when you give the
program to someone else.

The source matches the program: built from `xtcfgsrc.zip` with NASM 2.16.01, the result is byte for byte what
`upx -d` unpacks from `xtidecfg.com` (SHA-256 `ae962df0a2330310fa8d0151d6e1d0b708f7331a0d316ea89a591b6efc2b5bf1`).
To repeat that:

```sh
unzip xtcfgsrc.zip
cd xtideuniversalbios-r638/XTIDE_Universal_BIOS_Configurator_v2
make xt AS=nasm                  # Build/xtidecfg.com, not compressed
upx -d -o unpacked.com /path/to/xtidecfg.com
cmp Build/xtidecfg.com unpacked.com
```

To move to a newer revision, replace the three files, update `sha256sum.txt` and this table, and repeat the
comparison. The source archive is `svn export -r <revision>` of `trunk`, zipped.
