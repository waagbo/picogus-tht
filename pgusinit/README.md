# PicoGUSinit

PicoGUSinit (also called pgusinit, after the program's .exe file) detects and
initializes a PicoGUS card. In GUS emulation mode, it should be used instead of
ULTRINIT.

For more info on PicoGUS, see https://picog.us/.

The board must be loaded with firmware before using it for the first time. See
https://github.com/polpo/picogus/wiki/Building-your-PicoGUS#programming-the-pico
for programming instructions if your card didn't come programmed. The `/flash
x` option to pgusinit can be used to upgrade firmware on a running PicoGUS.
Firmware files that comes with release:

* `picogus.uf2` - All modes are now in a single firmware. To switch between
  modes, use the `/mode x` option in pgusinit.
* `picogusw.uf2` - All modes, for PicoGUS Femto and PicoGUS v1.x boards
  with a Pico W installed. Adds a web page for status, volume, settings, mode
  switching, mt32-pi control and firmware updates over WiFi. Set up WiFi with
  `/wifissid` and `/wifipass`, then `/wifistatus` shows the address of the page.
  `pg2350w.uf2` is the same for a Pico 2 W.
* `pg-ne2k.uf2` - Special firmware for NE2000/WiFi. Only works on PicoGUS
  Femto and PicoGUS v1.x boards with a Pico W installed.
* `pgus2350.uf2` and `ne2k2350.uf2` - the same two firmwares for PicoGUS Femto
  and PicoGUS v1.x boards with an RP2350-based Raspberry Pi Pico 2 (Pico 2 W
  for NE2000) installed instead of a Pico (Pico W).
* `core2350.uf2` - the all-modes firmware for the PicoGUS v2.1 THT board
  (RP2350B on a Core2350B module).
* `pg-ne2k-v21.uf2` - the NE2000/WiFi firmware for a PicoGUS v2.1 THT board
  with the optional Radio Module 2 fitted.

Firmware for the RP2040 (Pico) and for the RP2350 (Pico 2) is not
interchangeable. pgusinit shows which one a card has on its `Hardware:` line
and `/flash` refuses a file made for the other one. `/flash` tells chips
apart, not boards: it would accept a Pico 2 file on a PicoGUS v2.1 card (or a
v2.1 file on a Pico 2 card), which then does not work, so pick the file for
the board.

pgusinit must be run with firmware it is compatible with. If run with an
incompatible firmware, pgusinit will complain about a protocol mismatch. One
exception to this is that pgusinit can be used to upgrade an older version of
firmware to a more recent version. For example, firmware v1.2.0, which is
normally incompatibile with pgusinit v3.0.0, can be upgraded to firmware
v2.0.0 with pgusinit v3.0.0.

## Using

Simply run `PGUSINIT.EXE` to detect and initialize your card with default
settings. Options may be given for other settings:

### Global options

* `/?` - shows help for PicoGUSinit. Detects the current card mode and only
  shows options valid for that mode.
* `/??` - shows help for PicoGUSinit for all modes.
* `/flash picogus.uf2` - uploads firmware in the file named picogus.uf2 to the
  PicoGUS. Used to upgrade firmware version.
* `/wtvol x` - sets wavetable header volume to x percent (PicoGUS 2.0 boards
  only).  Available in all modes in case you want to use the wavetable header
  as an aux input (for example for an internal CD-ROM drive).
* `/mainvol x` - sets main volume level for all outputs.
* `/mode x` - changes the card to mode specified by x. Options:
    - `gus`: Gravis Ultrasound
    - `sb`: Sound Blaster 2.0 & AdLib. Supports CD-rom emulation.
    - `mpu`: MPU-401 with intelligent mode and IRQ support
    - `psg`: Tandy 3-voice and CMS/Game Blaster. Supports USB serial mouse
      emulation.
    - `adlib`: AdLib only. Supports USB serial mouse emulation.
    - `usb`: Only emulates game port joystick and serial mouse via USB. Can be
      used if you don't want to emulate any sound cards. Supports CD-ROM
      emulation.
* `/save` - saves current settings to the card. Saved settings persist across
  reboots, meaning pgusinit does not need to be run. The card mode is also
  saved.
* `/defaults` - restores all card settings to defaults.
* `/joy 1|0` - enable USB joystick support with 1, disable with 0.
* `/bootrom x` - PicoGUS v2.1 THT with the experimental boot ROM (branch
  hw2.1-tht-experimental) only: the boot ROM's base address, `off`, `c800`,
  `d000` or `d800`. Default: off. The BIOS finds it at its new address at the
  next reboot; add `/save` to keep it.

### WiFi options (Pico W boards)

Used by the web page of `picogusw.uf2` and `pg2350w.uf2`, and by the NE2000
firmware. Save them with `/save`.

* `/wifissid abc` - set the WiFi network name to abc.
* `/wifipass xyz` - set the WiFi WPA/WPA2 password to xyz.
* `/wifinopass` - unset the password to connect to an open network.
* `/wifistatus` - show the WiFi status, including the address of the web page.

### GUS options

GUS emulation requires the ULTRASND variable to be set, in the format:

`set ULTRASND=240,1,1,5,5` where 240 is the PicoGUS's port, 1 is the DMA, and
5 is the IRQ. pgusinit will check that the port set on the PicoGUS matches the
port specified in ULTRASND.

* `/gusenv` - sets the base I/O port from ULTRASND variable.
* `/gusport x` - sets the base I/O port of the GUS to x. Defaults to 240.
* `/gusbuf n` - sets the audio buffer size to n samples. Defaults to 4 with a
  minimum of 1 and maximum of 256. Some programs require a different value to
  run properly. Going lower than 4 is not advisable.
* `/gusdma n` - sets the DMA interval to n microseconds. Games that use
  streaming audio over DMA work better with higher values. Doom, for example,
  runs well with a value of 10-12. Note that increasing this will slow sample
  loading. Set to 0 to use the GUS's default DMA interval handling, where the
  DMA interval is set by the program using it.
* `/gus44k 1|0` - setting to 1 enables fixed 44.1kHz output. Normally the GF1
  varies its output sample rate from 44.1kHz at 14 voices to 19.2kHz at 32
  voices. Using this option enables 44.1kHz output for all numbers of voices,
  similar to the Interwave. This will result in stuttering in most games that
  use streaming DMA for sound effects like Doom, hence it is EXPERIMENTAL.
* `/gusvol x` - sets the volume of the GUS output to x percent.

See the Compatibility List wiki for notes on programs that require special
settings for the above options:
https://github.com/polpo/picogus/wiki/Compatibility-list

### Sound Blaster/AdLib options

Sound Blaster emulation requires the BLASTER variable to be set, in the format:

`set BLASTER=A220 I5 D1 H1 T6`, where 220 is the PicoGUS's SB emulation port,
5 is the IRQ, 1 is the DMA, 6 is the emulated SB type (see `/sbtype` option)

* `/sbenv` - sets SB base port, IRQ, DMA and type from BLASTER variable.
* `/sbport x` - sets the base port of the Sound Blaster. Defaults to 220.
* `/sbirq x` - sets the IRQ of the Sound Blaster. Must match jumper settings.
* `/sbdma x` - sets the DMA of the Sound Blaster. Must match jumper settings.
* `/sbtype x` - sets the Sound Blaster type: Allowed values are:
  1 - SB 1.x,          2 - SB Pro 1 (dual OPL2), 3 - SB 2.0
  4 - SB Pro 2 (OPL3), 6 - SB 16
* `/oplport x` - sets the base port of the OPL/AdLib. Defaults to 388.
* `/oplwait` - wait on OPL2 data write. Can fix speed-sensitive early AdLib
  games on fast systems (example: 688 Attack Sub).
* `/sbvol  x` - sets the volume of the SB PCM output to x percent.
* `/oplvol x` - sets the volume of the OPL2 output to x percent.
* `/sbfixtc 1|0 ` - fix SB time constant for 11/22/44 kHz sample rate. Can fix
  PCM audio slightly pitched up or down in pre-SB16 games and applications.
  Note than certain programs are already aware of SB time constant inaccuracy
  and will sound wrong if this option is enabled. Default = 0 (disabled)
* `/sblockmixer n` - lock writes to SB mixer settings. Choices:
  0 - write lock disabled (default)
  1 - lock all but Voice Volume registers (for panning effects e.g. in Wolf3D)
  2 - lock all registers

### MPU-401 options

* `/mpuport x` - sets the base port of the MPU-401. Defaults to 330.
* `/mpudelay` - set to 1 to enable sysex delay to prevent buffer overflows on
  older MPU-401 revisions.
* `/mpufake` - set to 1 to fake all-notes-off for the Roland RA-50.

### Tandy options

* `/tandyport x` - sets the base port of the Tandy 3-voice. Defaults to 2c0.
* `/psgvol x` - sets the volume of the PSG output to x percent.

### CMS options

* `/cmsport x` - sets the base port of the CMS. Defaults to 220.
* `/psgvol x` - sets the volume of the PSG output to x percent.

### Serial mouse settings

Since a COM port requires an IRQ, serial mouse emulation is possible in modes
that do not require an IRQ: AdLib, CMS, Tandy, and USB.

* `/mousecom n` - mouse COM port. Default: 0, Choices: 0 (disable), 1, 2, 3, 4
* `/mouseproto n` - set mouse protocol. Default: 0 (Microsoft). Choices:
     0 - Microsoft Mouse 2-button,      1 - Logitech 3-button
     2 - IntelliMouse 3-button + wheel, 3 - Mouse Systems 3-button
* `/mouserate n` - set report rate in Hz. Default: 60, Min: 20, Max: 200.
  Increase for smoother cursor movement, decrease for lower CPU load
* `/mousesen n` - set mouse sensitivity (256 - 100%, 128 - 50%, 512 - 200%)

### CD-ROM emulation options

CD images (`.iso`, or `.cue` with its `.bin` next to it) are read from the root
of the USB drive and, if it exists, from a folder named `CDROM` (any letter
case). `/cdlist` shows the root images first, numbered as before, followed by
the folder's images as `CDROM/NAME.EXT`. Auto-advance cycles through the whole
list.

* `/cdport x` - set base port of CD interface. Default: 250, 0 to disable
* `/cdlist` - list CD images in the root and CDROM folder of the USB drive
* `/cdload n` - load image n in the list given by /cdlist. 0 to unload image
* `/cdloadname x` - load CD image by name. Names with spaces can be quoted.
  A bare name (`NAME.CUE`) is looked for in the root first, then in the CDROM
  folder; `CDROM\NAME.CUE` or `CDROM/NAME.CUE` names the folder's image
  directly. Do not start the name with a forward slash, pgusinit reads that as
  an option. At most 127 characters are sent; use `/cdload n` for longer names
  (or names too long for the DOS command line)
* `/cdauto 1|0` - auto-advance loaded image when same USB drive is reinserted
* `/cdvol x` - sets the volume of the CD audio output to x percent.

### PGDFS options

* `/dfsport x` - set the PGDFS data port (hex). Default: 1D4, 0 to disable
  PGDFS. The port must be even (the data window is two consecutive ports,
  1D4-1D5 by default), between 100 and 3FE, and clear of the PicoGUS control
  ports 1D0-1D3; the card keeps its old value otherwise. The PGDFS driver
  reads this setting from the card once, at install, so after changing the
  port (or `/defaults`) unload and reload the driver: `PGDFS /U`, then
  `PGDFS E:`. Keep the window clear of the ports of the emulated devices
  active in your mode (220h Sound Blaster, 250h CD-ROM, 330h MPU-401, 388h
  AdLib, ...); pgusinit warns when it overlaps one. Use `/save` to keep the
  setting across reboots.

### PGBOOT options (experimental)

These configure the PGBOOT option ROM, which boots floppy and hard disk
images stored on the USB drive (see `sw/bootdisk/PROTOCOL.md`). They need
firmware with PGBOOT support; with older firmware pgusinit says so and changes nothing.

* `/fdimage x` - floppy image presented as drive A:, a path on the USB drive
  (`\DISKS\DOS622.IMG`; use backslashes, a leading `/` reads as the next
  option). `-` removes it. The card switches to the new image at once, so a
  running system sees a media change, as if the disk had been swapped. Raw
  images of the standard sizes (160K to 2.88M, DMF) or with a DOS boot
  sector, and fixed VHD files, are accepted.
* `/hdimage x` - hard disk image presented as drive C: (the physical hard
  disks move up by one), `-` removes it. A raw image or a fixed VHD. The
  change takes effect at the next boot: a running system keeps the disk it
  booted with.
* `/bdopts n` - option bits, add them up: 1 floppy image read-only, 2 hard
  disk image read-only, 4 disable the ROM (it installs nothing), 8 boot the
  hard disk image even when a floppy image is configured. Default: 0.

All three are stored with the other settings: use `/save` to keep them
across power cycles. pgusinit shows the configured images and options in its
status output (`PGBOOT floppy image: ...`) when the firmware supports PGBOOT.
The images live on the USB drive that PGDFS serves, and the ROM reaches them
through PGDFS, so PGDFS must be enabled (`/dfsport`, not 0). While an image
is in use, PGDFS refuses to delete, rename or write that file.

## PGDFS (USB drive as a DOS drive letter)

Firmware with PGDFS support serves the FAT-formatted USB drive plugged into
the PicoGUS to DOS as a network drive letter. pgusinit shows the state of
PGDFS on a `PGDFS data port 1D4, USB drive: ...` line in its normal status
output (data port, then the drive's label, file system and size, or `none
inserted`), or `PGDFS disabled (pgusinit /dfsport 1D4 to enable)` when the
data port has been set to 0, when the firmware supports it. The DOS driver
itself is a separate TSR, `PGDFS.EXE`, which comes with its own test tool
`DFSDIAG.EXE`; see `pgdfs/README.md` for usage and requirements.

## Compiling

PicoGUSinit can be compiled with OpenWatcom 1.9 or 2.0. Run `wmake` to compile.
