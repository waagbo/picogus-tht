# PicoGUS THT v2.1 – PicoGUS 2.0 in through hole, on a Waveshare Core2350B (RP2350B)

Board revision **v2.1**: the [PicoGUS 2.0](../hw-chipdown) circuit (chip-down RP2040, SMD) rebuilt for hand assembly
with through-hole parts. The RP2040, its flash, crystal and core regulator are replaced by a
**Waveshare Core2350B2** module (RP2350B, 16 MB flash, **8 MB PSRAM**) on four 2x8 sockets, and the module's PSRAM is
the GUS sample RAM, so v2.0's separate APS6404L is gone. Everything else is v2.0's circuit with the same GPIO map:
ISA bus logic, PCM5100A DAC, M62429 Waveblaster volume, MIDI out, USB-A host port and IRQ/DMA jumpers. The card is
the [THT v1.3.2](../hw-tht-v1.3/README.md) outline (102.0 × 99.95 mm), with v1.3.2's bracket-side connectors (USB-A,
line out, MIDI out) and bracket tab holes in v1.3.2's places, so the [v1.3.2 bracket](../hw-tht-v1.3/README.md#bracket) fits.
v2.0's passive line-out mix (four 1k resistors) is replaced by the **op-amp mixer of the THT v1.3 boards** (NE5532 on
ISA ±12 V, Waveblaster +6 dB), with film coupling capacitors and a DC-coupled DAC path.

An optional **Raspberry Pi Radio Module 2** (U14: the Pico W's Wi-Fi and Bluetooth radio) sits at the bracket end on
four of the module's free GPIOs, for the NE2000 (Wi-Fi) firmware: see [Radio module](#radio-module-optional).

**This branch (`hw2.1-tht-experimental`) adds an experimental boot ROM**: a 128 KB flash in a PLCC-32 socket (U15) and
a 74HCT138 address decoder (U16), with a 74HCT153 (U17) that takes its **base address from two GPIOs: the firmware
sets it** (`pgusinit /bootrom off|c800|d000|d800`). **It is on the same 102.0 × 99.95 mm card**: the logic column
moved up 12.9 mm, the socket sits in the bottom left corner with the decoder on the back between its pins, U17 on the
back between U7's pins, and that corner is routed with 0.15 mm tracks and clearances instead of 0.2 mm: see
[Boot ROM](#boot-rom-experimental). Without those parts the card works as the
plain v2.1.

The parts that only exist as SMD are soldered on the card: U1/U2 (SN74CB3T3257, TSSOP-16) and U10 (PCM5100A,
TSSOP-20) on THT v1.3.2's test-pad TSSOP footprints (hand-solder toes and a 0.7 mm test pad per pin), U13 (M62429L)
on v2.0's SOIC-8; the radio module is a castellated module on hand-solder lands. On this branch the boot ROM's
decoder U16 (74HCT138) is a TSSOP-16 too, **on the back of the card** between the pin rows of the flash socket, on
KiCad's standard TSSOP-16 lands (there is no room for test pads there): its DIP does not fit. So is its address
select U17 (74HCT153), between U7's pin rows on the back, with its 0805 decoupling capacitor C50 beside it. **Four resistors are
0805 SMD on the back**, where a through-hole one could only stand: R19/R20 (the USB-C's CC pull-downs, above J6)
and R33/R34 (the radio module's, between the Core2350B and the module). Everything else is through hole; see
[Parts with no through-hole version](#parts-with-no-through-hole-version).

**The board files are v2.1.1** (2026-11-27): the boot ROM flash can be written in the card, see
[Boot ROM](#boot-rom-experimental). Cards made from the **v2.1.0** files (commit d2338c3 and its label fixes up to
a8325fb) get the same with two cuts and two wires: [docs/v2.1.0-flash-write-mod.md](docs/v2.1.0-flash-write-mod.md).

> **Status: schematic done; board placed and routed (4 layers, DRC clean, matches the schematic), for review. Not
> built or tested. Firmware: ported and built (`core2350.uf2`, and `pg-ne2k-v21.uf2` for the radio module), not tested on hardware** (see
> [Firmware](#firmware) and [Layout status](#layout-status)). The boot ROM of this branch is in the schematic and
> on the board (same checks), with a firmware setting for its base address; nothing of it is tested. JLCPCB files: `hw-common/tools/jlcpcb.sh
> hw-tht-v2.1/PicoGUS-THT.kicad_pcb` with `ALLOW_DRC=courtyards_overlap` (the 13 accepted overlaps in the logic
> column); the Hardware workflow builds them on every change.

Files:

| File | What |
|---|---|
| `PicoGUS-THT.kicad_pro/.kicad_sch/.kicad_pcb/.kicad_dru` | KiCad **10** project. Root sheet: v2.0's ISA logic, power, USB, Waveblaster and module |
| `audio.kicad_sch` | PCM5100A DAC sheet (v2.0's, footprints only) |
| `mixer.kicad_sch` | Line-out mixer: NE5532 inverting summing amplifier (from THT v1.3), ±12 V filters, Waveblaster input pull-downs |
| `bootrom.kicad_sch` | Experimental boot ROM: flash in a PLCC-32 socket, 74HCT138 decoder, 74HCT153 base-address select (set by the firmware) |
| `PicoGUS-THT-schematic.pdf` | Schematic PDF |
| `docs/BOM-THT.csv` | BOM with a **THT status** column (THT / THT but a different part than v2.0 / no THT version exists / module), the v2.0 part each line replaces, manufacturer, MPN, DigiKey and LCSC numbers, a digikey.no link, alternatives and digikey.no prices; then the kit items (module sockets and headers, jumpers), the optional IC sockets and the v2.0 parts that are gone |
| `docs/BOM-THT-digikey.csv` (+ `-optional`: the IC sockets) | DigiKey cart/BOM uploads (see [Cost](#cost)). Customer Reference `PicoGUS-THT-2.1.x: <references>` on every line, so the bags of a mixed order say which board they are for; at most 48 characters (DigiKey prints "Character Limit Exceeded" instead of a longer one), so the 15 × 0.1 µF line reads `C2-7,14-16,20,…` |
| `docs/BOM-THT-sockets.csv` | Optional: every IC socketed, with socket and part heights against the Waveblaster daughterboard. The same parts are the optional socket lines of `docs/BOM-THT.csv`, ordered with the `-optional` upload files |
| `docs/BOM-THT-lcsc-order.csv`, `docs/BOM-THT-lcsc.csv` (+ `-optional`) | The whole card from LCSC (see [Cost](#cost)): `-order` has every BOM line with the LCSC part, order quantity (LCSC minimums), stock and price on the day and what to buy elsewhere; the others are the uploads for LCSC's BOM tool, same customer references as the DigiKey ones |
| `tools/digikey_upload.py` | Writes both DigiKey upload files from `docs/BOM-THT.csv` (`python3 tools/digikey_upload.py [cards]`; more than one card gives `-<n>x` files) |
| `tools/lcsc_bom.py` | Writes the three LCSC files from `docs/BOM-THT.csv` with LCSC's live stock and prices (`python3 tools/lcsc_bom.py [cards]`) |
| `tools/gen_core2350b.py` | Generates the Core2350B footprint and 3D model in `hw-common` and checks the pin map |
| `tools/gen_rm2.py` | Generates the Radio Module 2 footprint and 3D model in `hw-common` and its symbol (dimensions from the RM2 datasheet) |
| `tools/gen_plcc32_socket.py` | Generates a simple 3D model of the PLCC-32 socket with its chip (`hw-common/parts/PLCC-32_THT-Socket.wrl`), for the renders: KiCad's library has none for that footprint |
| `docs/renders/` | 3D renders of the routed card: red from the front and the back, green, purple, white and black from the front (ENIG; white silkscreen, black on white). Made with `hw-common/tools/render.sh` |
| `docs/v1.3.2-to-v2.1-parts.md`, `.pdf` | For parts already sorted by the v1.3.2 references: which v2.1 reference each bag goes to, what is short and what is left over. The PDF is the same list for printing (A4, three pages); `tools/v132_parts_map.py` writes both from the two BOMs |
| `docs/v2.1.0-flash-write-mod.md`, `docs/figures/v2.1.0-flash-write-mod.png`, `…-socket-soldered.png` | For cards made from the v2.1.0 files: the two cuts and two wires that make the boot ROM flash writable, and where the first cut goes when the socket is already soldered. `tools/fig_flash_write_mod.py` draws both pictures from the v2.1.0 board file |
| `docs/figures/routing.png` | The routed board: tracks per layer (In2.Cu carries part of the boot ROM's buses), vias and the AGND/AVDD islands |

The shared `PiGUS library` footprints are linked from `hw-common/`. **New in the shared library for v2.1:**
`Waveshare_Core2350B` (with a generated 3D model, `hw-common/parts/Waveshare_Core2350B.wrl`),
`RaspberryPi_RM2_HandSolder` (the Radio Module 2 with lands 1 mm past the module edge; 3D model
`hw-common/parts/RaspberryPi_RM2.wrl`),
`SolderJumper-2_P1.3mm_Open_RoundedPad1.0x1.5mm_NoSilk` and `..._Bridged_..._NoSilk` (KiCad's solder jumpers
without their silkscreen outline; the boot ROM's base-address jumpers used them until U17 replaced them),
`USB_C_Receptacle_GCT_USB4085`, `TSSOP-16_4.4x5mm_P0.65mm_HandSolder_TestPads` and
`TSSOP-20_4.4x6.5mm_P0.65mm_HandSolder_TestPads` (THT v1.3.2's: KiCad's TSSOP with the toes to ±3.9 mm and one
0.7 mm round test pad per pin in two staggered columns per side, at x ±4.45 / ±5.1 mm),
`USB_A_Molex_67643_Horizontal_ShieldPin5` (KiCad's Molex 67643 with the shield pads
numbered 5, as the `USB_A` symbol's shield pin) and `C_Film_P5.00mm_7.8x7.8mm_or_CP_D5.0mm_P2.00mm` (C39–C42).

## What changed compared to v2.0

The schematic is v2.0's (`hw-chipdown`), upgraded to KiCad 10 and edited. Its netlist was compared with v2.0's
connection by connection: apart from the changes in this table the two are identical (119 multi-pin nets each; the
radio module adds six to v2.1). Reference designators are v2.0's; new ones are D3, R19, R20, C46, the radio
module's U14, R33, R34 and C47, and the boot ROM's U15, U16, U17, R35, R36, C48, C49 and C50.

| v2.0 | v2.1 | Why |
|---|---|---|
| U12 RP2040 (QFN-56), U11 W25Q128 flash, Y1 12 MHz crystal, R12/R14/R15/R16, C24–C37 (the RP2040 sheet) | **U12 Waveshare Core2350B** module on four 2x8 sockets (or soldered on its headers) | No chip-down RP2040 by hand. The module has the RP2350B, 16 MB flash, crystal, its own 3.3 V LDO and the 27 Ω USB resistors |
| U9 AMS1117-3.3 (SOT-223) | **U9 MCP1826S-3302E/AB** (TO-220) | Through hole, and 250 mV dropout: VSYS is now one Schottky drop below +5V (see [Power](#power)) |
| Q1 AO3401A ideal-diode switch (+5V → VSYS), R17 | **D3 1N5819** | No good TO-92 P-MOSFET; a second Schottky as for USB (D2) |
| J6 micro-USB (SMD) | **J6 GCT USB4085** through-hole USB-C + **R19/R20** 5.1 kΩ CC pull-downs (0805 on the back), in v2.0's place on the bottom edge | Through hole; device only, never sources VBUS |
| – (no radio; the Pico-based boards take a Pico W) | **U14 Raspberry Pi Radio Module 2** (optional) + R33, R34 (0805 on the back), C47, on GPIO40/42/44/45 | Wi-Fi for the NE2000 firmware: see [Radio module](#radio-module-optional) |
| U6 74LVC2G06 (SOT-363), open-drain MIDI and I/O CH RDY drivers | **U6 74AHCT126** (DIP-14) on +5V + **C46** | No DIP open-drain inverter that runs on 3.3 V; the v1.3 THT boards' solution (OE = the old input, A tied low, so OE high pulls the line low). Spare gates tied low |
| U4/U5 74LVC00, U3 74AHC14, U7 SN74CB3T3245 (TSSOP) | 74AHC00 ×2, 74AHC14, **74AHC244** (DIP) | AHC: 3.3 V supply with 5 V tolerant inputs (as on v1.2/v1.3) |
| U1/U2 SN74CB3T3257, U10 PCM5100 (TSSOP) | same chips, **SMD on the card** (TSSOP-16/-20 on v1.3.2's hand-solder footprints with a test pad per pin) | No through-hole version exists |
| U8 APS6404L PSRAM (SOIC-8, GPIO0–3, PIO SPI) | **removed**: the Core2350B2's 8 MB PSRAM on the RP2350B's QMI (CS1 = GPIO47) | No through-hole PSRAM exists; the module's is memory mapped and faster. Needs the firmware port. GPIO0–3 are free |
| U13 M62429L (SOP-8) | same chip, **SMD on the card** (SOIC-8, v2.0's footprint) | The DIP-8 M62429P is not buyable |
| R6–R9 (1k passive mix), C43/C44 | **U11 NE5532 mixer** (sheet `mixer.kicad_sch`): R21–R32, C24–C29 | As THT v1.3: Waveblaster ×2 (+6 dB) and PCM ×1 summed, 100 Ω outputs, buffered line out |
| C39–C42 2.2 µF electrolytic (SMD) | **2.2 µF polyester film**, dual footprint (film on 5 mm, or a bipolar electrolytic on 2 mm) | Audio coupling: non-polar, low distortion |
| 0402/0603/0805/1206 R/C, CP_Elec_4x5.4, SOD-323, 0603 LED, 1206 PTC, 0805 beads, TL3305 switch, JST-SH debug | axial resistors and beads, radial MLCC discs and electrolytics, DO-41, 3 mm LED, radial PTC, 6 mm tactile switch, 1x3 header | Through hole |
| C11 47 µF (+3V3) | C11 10 µF | MCP1826S: at most 22 µF on its output |
| C38 100 µF ceramic | C38 100 µF electrolytic | Through hole |
| Card outline 102.87 × 96.74 mm, v2.0 bracket | **THT v1.3.2's outline** (102.0 × 99.95 mm) and bracket: J7 (MIDI out, top), J9 (line out) and J5 (USB-A, now v1.3.2's **Molex 67643**), H1/H2 and the ISA fingers at v1.3.2's positions | Reuses the v1.3.2 bracket; the 102 mm card is v1.3.2's cheaper JLCPCB size. The bracket's volume-pot hole is unused (v2.1's Waveblaster volume is digital) |
| (no ROM) | **Experimental boot ROM** on this branch: U15 SST39SF010A in a PLCC-32 socket, U16 74HCT138 (TSSOP-16, on the back inside the socket's outline), U17 74HCT153 (TSSOP-16, on the back between U7's pins), R35, R36, C48–C50, in the bottom left corner of the same 102 mm card | An option ROM the BIOS runs at start-up; see [Boot ROM](#boot-rom-experimental) |
| 4 layers: In1 GND + AGND, In2 +3V3 + AVDD | 4 layers: In1.Cu GND plane + AGND island, In2.Cu +3V3 plane + AVDD island, under the audio section | As v2.0 |
| `+3.3V` power symbols | `+3V3` | The RP2040 sheet joined the two names; without it they would have split |

Unchanged references: J1 (ISA), J3 (IRQ/DMA), J7 (MIDI out), J8 (Waveblaster), J9 (line out), H1/H2, and every
GPIO assignment except GPIO0–3 (PSRAM, now free; GPIO2 and GPIO3 pick the boot ROM's address on this branch); GPIO40, 42, 44 and
45, which an RP2040 does not have, go to the radio module. Board positions: see [Layout status](#layout-status).

## Parts with no through-hole version

These are the v2.0 parts that cannot be replaced by a through-hole part. Everything else on v2.0 has a DIP, TO-220,
axial or radial equivalent (`THT status` column of `docs/BOM-THT.csv`).

| v2.0 part | Package | Why there is no THT replacement | v2.1 |
|---|---|---|---|
| **RP2040** (+ W25Q128 flash, 12 MHz crystal) | QFN-56, SOIC-8, 3225 | No THT microcontroller of this class | **Waveshare Core2350B2 module** (RP2350B QFN-80 + 16 MB flash + crystal + 8 MB PSRAM) on four 2x8 headers |
| **APS6404L** 8 MB PSRAM | SOIC-8 | No THT PSRAM; the largest DIP SRAM (23LC1024) is 128 KB, a GUS needs 1 MB | **On the module**: the Core2350B2's PSRAM (firmware port needed) |
| **SN74CB3T3257** ×2 (5 V tolerant bus switches) | TSSOP-16 (no DIP/SOIC) | TI makes it in TSSOP/SSOP/TVSOP/VQFN only; the ISA interface needs it | Same chip, **SMD on the card** (TSSOP-16, 0.65 mm pitch) |
| **PCM5100A** DAC | TSSOP-20 only | The whole PCM510x family is TSSOP-20 | Same chip, **SMD on the card** (TSSOP-20, 0.65 mm pitch) |
| **M62429** volume control | SOP-8 (DIP-8 M62429P discontinued) | No DIP part in stock at DigiKey or LCSC; DIP clones (FM62429, U2429) only at hobby shops | Same chip, **SMD on the card** (SOIC-8, 1.27 mm pitch) |
| micro-USB receptacle | SMD | – | **GCT USB4085** through-hole USB-C: through hole, but 0.85 mm contact pitch (the hardest joint on the card) |

Not in this table because they have through-hole versions: **R19, R20, R33 and R34** are 0805 resistors on the back,
for lack of room to lay through-hole ones flat around the radio module and the USB-C connector (see [Layout
status](#layout-status)).

Replaced by a different through-hole part (circuit change): 74LVC2G06 → **74AHCT126** (U6), AO3401A → **1N5819**
(D3), AMS1117 → **MCP1826S** (U9), 74LVC00 → 74AHC00, SN74CB3T3245/74LVC244 → 74AHC244.

## Cost

digikey.no prices of 2026-10-30, for one board, in NOK; shipping not included. Per-line prices are in `docs/BOM-THT.csv`.

| | NOK excl. MVA | NOK incl. 25 % MVA |
|---|---|---|
| DigiKey order, `docs/BOM-THT-digikey.csv` (51 lines, with the boot ROM) | 624.17 + eight parts | 780.21 + eight parts |
| Optional IC sockets, `docs/BOM-THT-digikey-optional.csv` (U3–U7, U11) | 58.98 | 73.73 |
| Both | 683.15 + eight parts | 853.94 + eight parts |

* **The boot ROM's six lines** (U15, its socket, U16, U17, C48/C49, C50; R35 and R36 are two more 10 kΩ on the
  line of R1 and R5): 27.21 NOK for the flash (18.87, price of 2026-10-05), the disc capacitors and the resistors,
  **plus the PLCC-32 socket, the 74HCT138PW, the 74HCT153PW and C50, whose digikey.no prices were not looked up**
  (the socket was US$1.91 on digikey.com on 2026-11-12; the logic chips cost a few kroner each). **No DigiKey part
  number was found for the 74HCT153PW** (its DigiKey listing showed it out of stock in November 2026): its line in
  the DigiKey file carries only the manufacturer part number; LCSC has it as C547375. Without the boot ROM the order
  is the plain v2.1's: 45 lines, 596.96 NOK (746.20 with MVA) plus the four 0805 resistors.
* **The four 0805 resistors** (R19/R20 on one line, R33 and R34 on their own: Yageo RC0805FR, DigiKey
  311-5.10KCRCT-ND, 311-470CRCT-ND and 311-10.0KCRCT-ND): their digikey.no prices and stock were not looked up.
  The 470 Ω and 10 kΩ lines of the through-hole resistors are one part shorter each.

* **Not in the DigiKey order**: the Core2350B2 (waveshare.com, US$6.99), the M62429L (LCSC C52260216, minimum 5),
  the optional Radio Module 2 (RMC20452T, Farnell 4737257; its two resistors and capacitor are in the order) and the
  PCB.
* J5 is now v1.3.2's Molex 67643 (DK WM4993-ND, 16.58 NOK, price of 2026-10-31), so it is in the DigiKey order.
* **C39–C42** (2.2 µF film, 61 NOK) are on backorder at DigiKey until about April 2027: see the LCSC film part or the
  bipolar electrolytic in [Audio](#audio).

**LCSC instead** (lcsc.com prices and stock of 2026-11-12, US$, shipping not included; `docs/BOM-THT-lcsc-order.csv` has every
line):

| | US$ |
|---|---|
| LCSC order, `docs/BOM-THT-lcsc.csv` (42 lines, quantities raised to LCSC's minimums) | 52.22 + the 0805 resistors |
| Optional IC sockets, `docs/BOM-THT-lcsc-optional.csv` | 7.77 |

* **The 0805 resistors** are UNI-ROYAL's at LCSC: C27834 (5.1 kΩ, R19/R20), C17710 (470 Ω, R33) and C17414
  (10 kΩ, R34), 100 of each in the upload file; their stock, minimums and prices were not checked (2026-11-17).
  R19/R20 were a through-hole line of US$1.05 before.
* **Not at LCSC**: U3 SN74AHC14N, U6 SN74AHCT126N and U9 MCP1826S-3302E/AB (none in stock, and no LCSC part fits
  without a design change: the 74HC14 does not take 5 V inputs at 3.3 V, the 125 has the opposite enable, the
  LM2940 clones want a larger output capacitor with ESR): buy them at DigiKey (296-4550-5-ND, 296-4659-5-ND,
  MCP1826S-3302E/AB-ND, about 30 NOK). The Core2350B2 comes from Waveshare, the optional Radio Module 2 from
  Farnell (4737257). **The boot ROM's flash and socket are DigiKey parts too**: the flash is out of stock at LCSC
  (C645930) and no through-hole PLCC-32 socket was found there on 2026-11-12. The 74HCT138PW is an LCSC part
  (C131681) but had none in stock that day: DigiKey 1727-2050-1-ND. Its capacitors and resistor ride on LCSC
  lines the card has anyway.
* **Different parts from the BOM** (all in the `Note` column): U7 is TI's SN74LVC244AN (same pinout, 5 V-tolerant
  inputs at 3.3 V like the AHC244, stronger outputs), J7/J9 the XKB clones of the CUI jacks (as on THT v1.3.2),
  C21/C22 Dersonic C0G discs, R27/R28 and R31/R32 the taped Yageo MFR-25, and the generic headers, sockets,
  ferrites, film and electrolytic capacitors named in `docs/BOM-THT.csv`.
* U4/U5 (SN74AHC00N): 60 in stock at LCSC on the day, at US$1.46 each.

## Audio

* **DAC**: PCM5100A (U10) as v2.0, output RC filter R10/R11 470 Ω + **C0G** C21/C22 2.2 nF (polypropylene film
  WIMA FKP2 is the alternative). Charge pump and decoupling MLCCs per the TI datasheet (X7R).
* **Waveblaster volume**: M62429L (U13) on AVDD as v2.0, inputs pulled to AGND by 100k (R31/R32, as THT v1.3),
  **film** coupling capacitors in and out (C39–C42).
* **Mixer** (`mixer.kicad_sch`, THT v1.3's): U11 NE5532 inverting summing amplifier on ISA ±12 V through 10 Ω / 47 µF
  (R29/R30, C28/C29). Waveblaster through 10k (×2, +6 dB), PCM through 20k (×1), feedback 20k ‖ 47 pF C0G (pole about
  170 kHz), 100 Ω output resistors to the jack. The PCM5100A's output is ground centred, so the PCM path is DC coupled:
  no electrolytic anywhere in the PCM path. U11 can be socketed for an OPA2134PA.
* **Capacitor choices** (`Alternatives` column of the BOM): 2.2 µF film at 5 mm pitch is scarce: DigiKey had none in
  stock on 2026-10-29 (TDK B32529D0225J000 on backorder), LCSC has Faratronic C241J225J2SC000. The footprint also
  takes a 5 mm bipolar electrolytic (Rubycon 50NXA2R2MEFC5X11, in stock) on its inner holes. Nichicon's Muse ES/BP, FG
  and FW are discontinued in 5 mm cans, so AVDD bulk C38 is a Panasonic FR (EEU-FR1C101).

* **Ground and supply planes**: as on v2.0, AGND (In1.Cu) and AVDD (In2.Cu) are copper islands cut out of the GND and
  +3V3 planes under the audio section (x 140–209.6, y 47.5–81.7, see `docs/figures/routing.png`): the DAC's analog
  pin row and output filter, the volume control, the film capacitors, the mixer and the line-out jack. They meet GND
  and +3V3 only at FB3 and FB4, side by side across the island's lower left edge. The Waveblaster header, the MIDI
  jack and the DAC's digital row stay outside them. Digital tracks cross the islands only where they must: the volume
  control's clock and data (about 18 and 14 mm, to U13 on the island), MIDI (about 45 mm of UART_TX to the
  Waveblaster and the MIDI resistors, and 16 mm from R2 to J7: both are beyond the island), 13 mm of RI/OCHRDY and 4
  mm of DIN. The ±12 V supplies of the mixer and the +5 V of the USB-A port also run over them.

## Core2350B module

The Core2350B is 25.4 × 25.4 mm with 64 plated holes on a 2.54 mm grid: a 10×10 outer ring and an 8×8 inner
ring. Waveshare's schematic draws them as four 2x8 headers, P1–P4, arranged as a pinwheel, so **four standard 2x8
female headers** take the module (BOM lines `(U12 socket)` and `(U12 headers)`). The footprint numbers the pads
16·(header − 1) + pin. Seen from the top, pin 1 of each header is a GND corner; the module's chamfered corner
(pad 1, P1.1) is at the top left:

```
  G   0  VB  3E RUN UDP UDM  BS  47   G      VB  VBUS (module LDO input)      3E  3V3_EN (100k up to VBUS)
  2   1 3V3   G  AV  SC   G  SD  46  45      3V3 module LDO output            AV  ADC_VREF
  4   3                          43  44      UDP/UDM  USB D+/D- (27R inside)  SC/SD  SWCLK/SWDIO
  6   5                          41  42      BS  BOOTSEL                      G   GND
  8   7                          39  40      numbers: GPIO
 10   9                          37  38
 12  11                          35  36      P1 = left two columns (GPIO0-14)
 14  13                          33  34      P2 = top two rows (USB, SWD, RUN, BOOTSEL, power, GPIO45-47)
 15  16  18  20  22  24  26  28  31  32      P3 = bottom two rows (GPIO15-29)
  G  17  19  21  23  25  27  29  30   G      P4 = right two columns (GPIO30-44)
```

Source: Waveshare's [Core2350B schematic](https://files.waveshare.com/wiki/Core2350B0/Core2350B.pdf) (P1–P4) and
[pinout drawing](https://www.waveshare.com/wiki/Core2350B0); `tools/gen_core2350b.py` checks that every GPIO
appears once and that the cells form the two rings. On the module: the user LED is on **GPIO39**, and on the
Core2350B1/B2 the PSRAM chip select (QMI CS1) is **GPIO47** (through a 0 Ω link to the edge pin).

* **U12 is placed at 0°**: GPIO0–14 (P1) face the logic on the left, GPIO15–29 (P3) face the ISA fingers,
  USB/SWD/RUN/BOOTSEL/power (P2) face up and GPIO30–44 (P4) face the bracket, where the radio module takes GPIO40,
  42 and 44, and GPIO45 from the end of P2.
* **Variants**: Core2350B0 (no PSRAM, $4.99), B1 (2 MB, $5.99), **B2 (8 MB, $6.99, recommended)**; the `-Kit`
  versions add Waveshare's USB-C FPC adapter. Not sold by DigiKey: buy from waveshare.com (SKU 31690 for the B2) or a
  Waveshare reseller.
* **Heights**: on 8.5 mm female headers the module's top is at about 12 mm. It sits right of the Waveblaster
  daughterboard area, so that is fine. Soldered straight into the card on its male headers, the module sits at about
  3.5 mm.

## GPIO map (= v2.0, plus the radio module)

| GPIO | Net | GPIO | Net |
|---|---|---|---|
| 0, 1 | free (v2.0: U8 PSRAM; the GUS RAM is the module's PSRAM now) | 16 | DIN (I2S to U10) |
| 2, 3 | ROM_SEL0, ROM_SEL1: boot ROM base address (both high = off; R35/R36 pull them up; this branch only) | 17 | BCK |
| | | 18 | LRCK |
| | | 19 | ~RDACK |
| 4 | ~RIOW | 20 | RTC |
| 5 | ~RIOR | 21 | RIRQ |
| 6–13 | AD0–AD7 (U1/U2 bus switches) | 22 | RDRQ |
| 14 | RA8 | 23 | LED (D1) |
| 15 | RA9 | 24, 25 | RV_DATA, RV_CLK (U13 M62429) |
| 26 | RI/OCHRDY (U6) | 27 | ADS (U1/U2 select, U3) |
| 28 | UART_TX (MIDI, J4, Waveblaster) | 29 | GND (board ID, as v2.0) |
| 30–38, 41, 43, 46 | not connected | 40 | WL_ON (radio module on; also its BT_ON) |
| 39 | not connected (LED on the module) | 42 | WL_CS (radio chip select) |
| 44 | WL_D (radio data in and out, host wake) | 45 | WL_CLK (radio clock) |
| 47 | module PSRAM CS (QMI CS1), on the module | | |

## Power

* **VSYS** = +5V (ISA) through **D3** or USB VBUS (J6) through **D2**, both 1N5819 (as the Pico's VSYS). This
  replaces v2.0's AO3401A ideal diode: VSYS is about 0.3–0.4 V below +5V.
* **U9 MCP1826S-3302E/AB** (TO-220, 1 A, 250 mV dropout, **lying down, tab down**: `TO-220-3_Horizontal_TabDown`,
  so it stays well under the Waveblaster daughterboard) makes the card's +3V3 from VSYS: logic, bus switches,
  DAC (AVDD through FB4) and M62429. With an AMS1117-class regulator (about 1.1 V dropout) a low ISA +5V would
  not leave enough headroom after the diode. Its pinout is VIN–GND–VOUT, tab GND (**not** the 1117 pinout, so an
  LD1117V33 does not fit). C11/C13 (10 µF) + C10 (1 µF) on its output: Microchip asks for at least 1 µF and at most
  22 µF. C12 (10 µF, input) is about 10 mm from the VIN pin, joined by a 0.4 mm track.
  **Insulate U9 from the board**: two signal tracks (ROM_SEL1 and I/O CH RDY) run on the front under its metal back,
  which is GND, with only the solder mask between. Put polyimide tape or a TO-220 insulating pad under it, or solder
  it a millimetre clear of the board, and do not bolt the tab down: a screw can press the tab through the mask. A
  short would hold ROM_SEL1 or I/O CH RDY low; I/O CH RDY low stops the PC. U9 needs no heat sink: it dissipates
  an estimated 0.1 W at most without the radio module and about 0.5 W at worst with it.
* **Radio module**: U14's VIN and VDDIO are on the card's +3V3 (U9), with C47 (10 µF) next to it. It draws up to
  about 270 mA while transmitting (RM2 datasheet), which U9 (1 A) has to spare: about 0.4 W more in the TO-220 at
  worst.
* **The module powers itself**: VSYS goes to the module's **VBUS** pin, and its own LDO (ME6217C33, 800 mA, 3V3_EN
  pulled up on the module) makes the module's 3.3 V. The module's **3V3 pin is not connected**: the ME6217 must not
  see VOUT above VIN + 0.3 V, so it cannot be back-fed from U9. Both rails are 3.3 V ± 2 %; the RP2350's GPIO0–39 are
  5 V tolerant while it is powered and 3.3 V failsafe when it is not.
* The module's own FPC USB port (the `-Kit` adapter) also works for programming: its VBUS powers the module, and
  through the module's VBUS pin also VSYS and U9 (D2/D3 keep it off the ISA +5V and J6).
* **Reset (RUN)**: as on v2.0, ISA RESET DRV reaches the module's RUN pin through U5 (pin 8), so a PC reset also
  resets the RP2350, and RUN goes back into U5 (pin 5) so that a reset also clears BUSOE. U5 pin 8 now drives RUN
  **through R4 (1 kΩ in series)** instead of v2.0's pull-up, so the **RUN button SW2** (6 × 6 mm, next to BOOTSEL SW1)
  can pull RUN to GND without shorting the gate output (3.3 mA while pressed). C45 (0.1 µF) on RUN filters it. To
  enter the bootloader: hold BOOTSEL, press and release RUN, release BOOTSEL.

## USB

As on v2.0, the RP2350's one USB port goes to both **J5** (USB-A host: joystick, mouse, keyboard, storage, hub; VBUS
from +5V through F1) and **J6** (USB-C, for programming: BOOTSEL + drag-and-drop, and powering the card from USB
alone). Use one at a time. J6 has 5.1 kΩ Rd on CC1/CC2 (R19/R20, 0805s on the back above it), so any USB-C charger or host
supplies 5 V; it never sources VBUS.

J6 is where v2.0 has its program connector: on the bottom edge right of the ISA connector, facing down (see
[Mechanical](#mechanical)). Its D+/D− join J5's pins after about 6 cm, most of it on the back under the radio module:
no problem for full-speed USB, which is all the RP2350 does. Its VBUS runs the same way to D2, above the two buttons.

**J6 is a GCT USB4085-GF-A**, the through-hole USB-C 2.0 receptacle: 16 contacts on a 0.85 mm pitch in two rows (0.4
mm holes, 0.15 mm between pads), plus four shell legs. It is the hardest part to solder on the card: use a fine tip,
thin solder and flux, and check for bridges with a magnifier. The footprint has a 0.13 mm local pad clearance and
`PicoGUS-THT.kicad_dru` allows 0.13 mm / 0.4 mm hole-to-hole between J6's own pads (the board minimum clearance is
0.13 mm only for that; every netclass keeps 0.2 mm). The contacts' holes are 0.45 mm apart (GCT's land pattern):
check that the PCB fab accepts it.

## Radio module (optional)

**U14 is a Raspberry Pi Radio Module 2** (RM2, RMC20452T): the Pico W's Infineon CYW43439 (2.4 GHz Wi-Fi 4 and
Bluetooth 5.2) with its antenna, as a 16.5 × 14.5 mm castellated module. It gives this card what a Pico W gives the
Pico-based PicoGUS boards: the NE2000 network card over Wi-Fi. It is optional: without U14, R33, R34 and C47 the card
is as before.

| RM2 pin | Net | GPIO | On a Pico W |
|---|---|---|---|
| 12 WL_ON and 13 BT_ON | WL_ON | 40 | GPIO23 |
| 9 CS | WL_CS | 42 | GPIO25 |
| 5 DATA_IN; 6 DATA_OUT through R33 (470 Ω); 10 IRQ (host wake) through R34 (10 kΩ) | WL_D | 44 | GPIO24 |
| 3 SCLK | WL_CLK | 45 | GPIO29 |
| 14 VDDIO and 16 VIN | +3V3, C47 (10 µF) | | 3V3 |
| 1, 4, 7, 11, 15, 21 | GND | | |

* **Wired as on the Pico W** (one shared data line), on four of the Core2350B's free pins. The RM2's own GPIO0–2
  (on a Pico W: LED, regulator mode, VBUS sense) are not connected. Clock and data are both above GPIO32 because the
  SDK's CYW43 driver runs them from one PIO block, which on the RP2350B reaches GPIO0–31 or GPIO16–47. GPIO40–47 are
  the RP2350B's ADC pins, 3.3 V only, which is what the module needs.
* **Where**: at the bracket end below the USB-A port, where the USB-C was: module centre (210.04, 109.30), turned
  so that its antenna end is on the card edge. The last 5 mm before the edge (x 213.29 to the edge, between J5 and
  H2) carry no copper on any of the four layers (rule area `rm2-rf-keepout`), and the front copper is kept clear under
  the module. +5V passes on the front between the Core2350B and the module's lands; RV_DATA, RV_CLK and the USB-C's
  VBUS and data pair pass under the module on the back, with the GND plane between them and the module.
* **The antenna is boxed in, and on a card of this size that cannot be helped.** Raspberry Pi asks for a 35.5 × 18.5 mm
  area around the antenna end without metal. Here the steel bracket is 3.4 mm in front of it, J5's shell about 4.5 mm
  above and the bracket tab at H2 about 4.3 mm below; then comes the PC's case. **Use a plastic (3D-printed) bracket**
  if the radio is to be used, and expect less range than a Pico W on the bench. The module has no connector for an
  external antenna.
* **Soldering**: the lands reach 1.0 mm past the module's edge (0.5 mm in the datasheet's reflow pattern), so an
  iron gets at them. Tack two opposite corners, check that the module sits square in its corner marks, then solder
  the 21 castellations. Pin 1 is at the dot, top right, next to the antenna end.
* **Firmware**: `sw/boards/picogus21.h` gives the SDK's CYW43 driver the four pins, and the NE2000 firmware builds
  for the card (`pg-ne2k-v21.uf2`). Not tested on hardware. The other firmware modes do not use the radio.
* **R33 and R34 are 0805 SMD resistors on the back**, side by side in the strip between the Core2350B's right pin
  column and the module's left lands, where the shared data line WL_D already arrives on the back: their upper
  pads take WL_D, R33's lower pad goes through a via over the top of pin 7 into pin 6 (DATA_OUT), R34's through a
  via down the strip into pin 10 (IRQ). A through-hole resistor fits there only standing. They sit on KiCad's
  standard 0805 lands (the strip is too narrow for the hand-solder ones) next to the Core2350B socket strips' pins:
  **solder them before the socket strips**.

## Boot ROM (experimental)

**On branch `hw2.1-tht-experimental` only; not built or tested.** An option ROM on the ISA memory bus, which the BIOS
finds and runs during POST: the [NE2000 card's boot ROM](../hw-ne2k/README.md#boot-rom-bootromkicad_sch) cut down to
three chips and two GPIOs. Schematic sheet `bootrom.kicad_sch`.

* **U15 SST39SF010A** (128 KB, 5 V flash, PLCC-32) in a **through-hole PLCC-32 socket**. SA0–SA14 go straight to the
  flash and its A15 and A16 are tied low, so the PC sees the **first 32 KB** of the chip. Its data pins are on
  SD0–SD7 directly.
* **U16 74HCT138** (TSSOP-16, on +5 V) decodes the address: SA19 on its active-high enable, SA17 on an active-low
  one, SA18, SA16 and SA15 on the select inputs. Its outputs 5, 6 and 7 are then low in C8000–CFFFF, D0000–D7FFF
  and D8000–DFFFF. The third enable is tied low: U16 is always on.
* **U17 74HCT153** (dual 4-to-1 multiplexer, TSSOP-16, on +5 V; half b is used, half a is switched off) **sets the
  base address** (2026-11-19; until then three solder jumpers did). It passes one of U16's three outputs, or +5 V,
  to `~ROM_CS`, the flash's CE#, as **ROM_SEL1 (GPIO3) and ROM_SEL0 (GPIO2)** select:

  | GPIO3 | GPIO2 | Boot ROM |
  |---|---|---|
  | high | high | **off** (+5 V on CE#): R35 and R36 (10 kΩ to +3V3) hold both pins high until the firmware drives them |
  | high | low | D0000–D7FFF |
  | low | high | C8000–CFFFF |
  | low | low | D8000–DFFFF |

  C0000 (the VGA BIOS) cannot be selected. A firmware that only drives GPIO2 low, as the one for the jumper board
  did, gets D0000, the jumper board's default. The flash's **OE# is `~SMEMR`**, so it only drives the data lines
  during a memory read inside its window.
* **The firmware sets the base** from a saved setting: `pgusinit /bootrom off|c800|d000|d800` (add `/save` to keep
  it; off by default, or D0000 in a firmware built with `-DBOOTROM_ENABLE=ON`). It drives the two pins within a
  fraction of a second of reset, and the BIOS looks for option ROMs only after its memory test; a change takes
  effect at once, for the BIOS to find at the next reboot (see [Firmware](#firmware)).
* **Why a 74HCT138 and not the 74HCT688 comparator of the first version**: the DIP-20 does not fit on the 102 mm
  card (see below), and the 74HCT688 is not made in TSSOP (only the HC version, whose inputs want 3.5 V: too high
  for TTL-level ISA lines and a 3.3 V GPIO). The 74HCT138 is a common part in U1/U2's package. What it costs:
  three base addresses instead of six. U17 is an HCT part for the same reason: its select inputs are 3.3 V GPIOs.
* **Writable in the card from v2.1.1.** WE# is on ISA's memory write strobe SMEMW (edge connector pin B11), so a
  DOS program can write the flash through the 32 KB window while the ROM is switched on: XTIDECFG of the XTIDE
  Universal BIOS project (r620 or later, EEPROM type "SST39SFx flash") and Lo-tech's FLASH utility do that for
  this chip in such a window (read in their sources, not run on this card). The SST39SF010A needs only 5 V, takes
  a write only after a three-byte unlock sequence at 5555h and 2AAAh, and those addresses use A0-A14 only, so
  they lie inside the window with A15/A16 tied low (datasheet DS20005022). Ordinary memory writes into the window
  do nothing. Switch ROM shadowing off for the window in the PC's setup. A programmer still works: the flash is in
  a socket (the image at offset 0, with the usual option ROM header and checksum). If a written image stops the PC
  during its start-up: pull the chip, or hold BOOTSEL while the PC starts, so the module waits in its USB loader
  and R35/R36 keep the ROM switched off; RUN, pressed once DOS is up, starts the firmware, which switches the ROM
  on again so it can be written anew. On v2.1.0 WE# is tied to +5 V: see
  [docs/v2.1.0-flash-write-mod.md](docs/v2.1.0-flash-write-mod.md). **None of this is tested on a card.** The
  NE2000 card's write jumper, its four 32 KB banks and its full base address on GPIOs are left out; that is where
  the chips and GPIOs were saved.
* **No bus buffer** (the NE2000 card has a 74AHCT245): the flash drives the ISA data lines itself, as the boot
  EPROM of an NE2000 clone does. Its data sheet only promises its output levels at 100 µA, so on a full bus with
  pull-ups the levels are not guaranteed. This is the main thing to check on a built card.
* **Longer bus stubs.** The socket is at the far end from the data fingers, so SD0–SD7 grow from 35–107 mm to
  59–137 mm of track; SA0–SA7 stay about as long as they were (49–68 mm; SA5 77 mm), SA8–SA14 are 29–66 mm,
  SA15–SA19 43–62 mm and SMEMR 63 mm. That is ordinary for an ISA card.
* **It fits on the 102 mm card, at a price** (the first version of this branch had it on an 18 mm longer card,
  with a DIP decoder and 0.2 mm rules everywhere; that board is in the branch's history, commit 22df124):
  * The logic column (U3–U7 with their capacitors and R1, R5, R18) moved **12.86 mm up**; C46 went to the top
    left corner, and R31/R32 lie right of J8, their upper pads in line with its top pin row.
  * The socket is in the bottom left corner, above the fingers of SA0–SA7, **with its body in line with the DIP
    bodies of the logic column** (KiCad draws a DIP's outline 0.66 mm shorter at each end than the package is, so
    the outlines on the board differ where the parts do not). **J3 moved 5.54 mm to the right** (one pin pitch
    to clear the socket, then 3 mm more so that there is room between the two): pin 1 is at (141.57, 124.91),
    3 mm of board lies between their courtyards. C48 and C49 sit between U7 and the socket, R35 lies below U9 and
    R36 above it.
  * **U16 is a TSSOP on the back, inside the socket's outline.** A through-hole PLCC-32 socket has no pins in
    its middle: between its inner pin rows 6.2 × 8.7 mm of board is free. A TSSOP-16 (4.95 × 7.2 mm over its
    lands) fits there, with 0.6 mm to the socket's pads at its ends and 0.76 mm along its pin rows. Its six
    inputs come in between the socket's right-hand pins, three 0.15 mm tracks per gap; its three outputs go up
    through three gaps of the socket's top rows towards U17. **Solder U16 before the socket**: afterwards the
    socket's solder joints stand round it. A TSSOP-20 is too long for that field, and a
    DIP-16 or DIP-20 between the socket and the bus switches would be a wall across the 16 bus lines that run there.
    The previous commit of this branch (f51e07e) has U16 on the front instead, between the socket and U1, on U1/U2's
    test-pad footprint.
  * **U17 is a TSSOP on the back between U7's pin rows** (2026-11-19), the same trick one chip up: the 6.0 mm
    between the rows of a DIP-20 take a TSSOP-16 turned with its pin rows across them (5.0 mm), 0.54 mm from U7's
    pads at each end. Three tracks that crossed that field on the back moved: RTC now runs on the back in the
    0.5 mm between U7's top pads and U17's (from U7 pin 18 straight to its via), DRQ on In2.Cu and ADS round it.
    Under U17's body: the +5 V strap from VCC (pin 16) to Ea (pin 1, half a off) and two ground vias for the unused
    inputs; round its left side the +5 V loop to I3b (the "off" input), fed through In2.Cu from the +5 V track on
    the card's left edge. C50 (0805) stands beside it. **Solder U17 and C50 before U7** (or U7's socket). The
    three decoder outputs come up from the socket with two or three vias each (they cross A9, which runs across
    on the back below U7) into U17's left-hand pins; `~ROM_CS` leaves pin 9 straight down between U7's pads to one
    via. No via sits in an SMD pad. GPIO3 reaches U17 through R36 above U9, mostly on In2.Cu (61 mm in all). The
    grid router laid those, at 0.15 mm: 171 mm and 13 vias for the eight nets it routed or re-routed.
  * **That corner is too dense for 0.2 mm tracks and clearances.** The rule area `bootrom` (x 116.0–174.6, y from
    79.0 down) allows **0.15 mm** there; the rest of the card keeps 0.2 mm (`PicoGUS-THT.kicad_dru`). 0.15 mm is
    within JLCPCB's standard 4-layer capability (0.09 mm). About 1.8 m of track is 0.15 mm wide.
  * Most of that corner was **autorouted** (see [Layout status](#layout-status)).
* **Without the boot ROM** leave out U15, its socket, U16, U17, R35, R36 and C48–C50: nothing else on the card
  depends on them (GPIO2 and GPIO3 are then unused).

## Firmware

**The firmware for v2.1 is on this branch, built but not tested on hardware**: `core2350.uf2` (the multi-mode
bundle, like `picogus.uf2`) and single-mode `pg-*-v21.uf2` images. Build them with

```
sw/scripts/build_variants.sh -p picogus21 all
```

or `cmake -DPICO_PLATFORM=rp2350 -DPICO_BOARD=picogus21`. Details are in [sw/docs/rp2350.md](../sw/docs/rp2350.md#picogus-v21-tht-core2350b2-rp2350b):

* This is the `sw/v4.2.0-rp2350` software line (the RP2350 port for the Pico 2 with this board's header,
  `sw/boards/picogus21.h`: RP2350B, 16 MB flash, PSRAM CS on GPIO47), merged into this branch; the radio module
  pins, the boot ROM's address setting and the Sound Blaster + NE2000 build are this branch's additions to it.
* **Board type at compile time**: v2.0 is recognised by GPIO29 on the ADC, which the RP2350B cannot do (its ADC is
  GPIO40–47), so the v2.1 build is a PicoGUS 2.0 by definition: LED on GPIO23, M62429 on GPIO24/25, same ISA, I2S
  and MIDI pins.
* **GUS sample RAM in the module's PSRAM** (QMI window 1, memory mapped). The GUS code's `psram_*` calls become memory
  accesses; at boot the PSRAM is identified, reset, switched to QPI and set up for quad reads/writes at 92.5 MHz
  (370 MHz / 4), with the read sample delay calibrated on a test pattern. The set-up runs again after every flash erase and
  program (it is registered with the SDK's flash functions), and a settings save holds core 1 (which plays from the
  PSRAM) while the flash is written.
* Use `core2350.uf2` and the `-v21` files on this board: the bootloader and `pgusinit /flash` accept any RP2350 image and cannot tell
  a Pico 2 image from a v2.1 one.
* A Core2350B0 (no PSRAM) runs every mode except GUS, which stops at the PSRAM check.
* **With the radio module fitted**: `pg-ne2k-v21.uf2` (NE2000 over Wi-Fi; `build_variants.sh -p picogus21 ne2k`),
  see [Radio module](#radio-module-optional).
* **Boot ROM** (this branch): `PICOGUS_BOOTROM_SEL0_PIN` and `PICOGUS_BOOTROM_SEL1_PIN` (GPIO2, GPIO3) in
  `sw/boards/picogus21.h`. The base address is a saved setting (`BootROM.base`, settings version 7) that
  `pgusinit /bootrom off|c800|d000|d800` sets through the control register `CMD_BOOTROM` (0x0e); `pgusinit`
  shows it on a v2.1 card. `main()` drives both pins at start-up, before the BIOS looks for option ROMs, and a
  write to the register switches them at once, both pins in one register write. The CMake option
  `-DBOOTROM_ENABLE=ON` makes D0000 the default instead of off. See [Boot ROM](#boot-rom-experimental).

## Mechanical

* **Outline**: THT v1.3.2's (101.90 × 99.85 mm at the line centres, 102.0 × 99.95 mm over the lines), without its
  Pico micro-USB relief slots. The [boot ROM](#boot-rom-experimental) of this branch is inside that outline. **A
  full-size Waveblaster daughterboard reaches over its corner** (down to y 121.9, about 11 mm above the card): most
  of U15 is under it, and its socket height was not checked against it.
* **Bracket end as on THT v1.3.2's final layout (commit 258c8f8)**, top to bottom: J7 MIDI OUT at (217.00, 49.00),
  J9 LINE OUT at (217.00, 75.50) and J5 USB-A (Molex 67643) at (208.64, 92.50), with the bracket tab holes H1/H2 at
  x 214.70 and the ISA fingers in v1.3.2's places, so the [v1.3.2 bracket](../hw-tht-v1.3/README.md#bracket) fits
  (its drawing is on User.Drawings). Its WT VOL hole between the two jacks stays unused: v2.1's Waveblaster volume is
  digital, and U13 with its output capacitors sits behind that hole, where v1.3.2 has RV1.
* **J6 (USB-C) on the bottom edge, in the place of v2.0's program connector**: right of the ISA connector, facing
  down, centred at x 205.29 (v2.0: 205.49; v2.1's ISA connector is 0.2 mm further left, so the distance to it is the
  same). The footprint's PCB-edge line is on the board edge, so the connector's front is 2.5 mm below the edge. As on
  v2.0 it is for programming and powering the card on the bench: in a slot the motherboard is in its way. In the
  PC, update the firmware with `pgusinit`.
* **U14 (radio module)** at the bracket end between J5 and H2, 2.6 mm tall, its antenna end flush with the card edge;
  see [Radio module](#radio-module-optional) for what the bracket does to it.
* **J8 (Waveblaster)** with pin 1 where v1.3.2 has it, (158.89, 39.63), and like v1.3.2 without daughterboard
  standoff holes (`Wavetable_NoMountingHoles`; v2.0 had two, 6.35 mm right of pin 1): the daughterboard is held by
  its header. **J3 (IRQ/DMA)** at v1.3.2's position, pin 1 (136.03, 124.91); on this branch 5.54 mm to the right
  of it, clear of the boot ROM socket.
* **Under the Waveblaster daughterboard** (a full-size board's outline ends at x 170.32 and y 121.9; its underside
  is about 11 mm above the card): the logic DIPs, the SMD chips (U1, U2, U10), the DAC block, FB3/FB4, R31/R32, the
  disc capacitors, U9 lying down and D3. C38 (AVDD bulk, 5 × 11 mm) was under it and has moved out (see [Layout
  status](#layout-status)). **C39** (2.2 µF film, about 11 mm tall) was 3 mm inside the outline; C39 and C40 moved
  2.19 mm right together, as far as the copper logo then allowed (C40's outer pad keeps the audio net class's 0.35 mm
  from the "P"). C39's 7.2 mm film body now ends at x 170.09, 0.23 mm short of the outline (its 7.8 mm footprint envelope
  0.5 mm): a full-size daughterboard sitting low could just touch its top corner. Small daughterboards (DreamBlaster
  S2, X2) are nowhere near it.

## Layout status

**Placed and routed (2026-11-07; radio module added and USB-C moved 2026-11-11; boot ROM on this branch 2026-11-12; its socket lined up with the DIPs and R31, R32, R35 laid flat 2026-11-14; J3 3 mm to the right and R31/R32 in line with J8's top row 2026-11-16; R19, R20, R33, R34 as 0805s on the back 2026-11-17; the boot ROM's address set by the firmware through U17 2026-11-19), for review.** The placement and the silkscreen labels are the user's (the DAC
block turned and moved under the daughterboard; regulator, module, USB-C parts and headers moved), with the changes
listed below. **DRC with schematic parity: 0 unconnected items, no clearance, hole or parity errors.** What is left:
the 13 accepted courtyard overlaps of the logic column (U3–U7 on v1.3.2's 12.05 mm pitch with their decoupling discs
and R1/R5/R18 between them; on this branch also C48 and C49 against U7, and U17 between U7's pins) and 16 warnings for connector silkscreen past the card edge (J5, J7 and J9 hang over
the bracket edge as on v1.3.2, J6 over the bottom edge).

![The routed board with the boot ROM in the bottom left corner: F.Cu red, B.Cu blue, In2.Cu green, AGND/AVDD islands shaded](docs/figures/routing.png)

* **Stack-up**: F.Cu and B.Cu signals; **In1.Cu GND** with the **AGND island**, **In2.Cu +3V3** with the **AVDD
  island** (see [Audio](#audio)); FB3 (GND–AGND) and FB4 (+3V3–AVDD) are the only ties. 0.2 mm signal tracks (0.15 mm
  in the boot ROM corner of this branch), 0.4 mm
  for +5V, VSYS, the USB VBUS nets and ±12 V; the plane nets reach their planes through short stubs and vias. 0.6/0.3
  mm vias. About 2.97 m of track on F.Cu, 3.04 m on B.Cu, 0.79 m on In2.Cu and 223 vias (plain v2.1: 2.5 m on each
  outer layer, 0.05 m and 152). In1.Cu carries no signal.
* **On the plain v2.1, In2.Cu carries eight short signal hops** (52 mm in all, the longest 12 mm: D5, ADS, D4, D7,
  GPIO23, D2, AD3, AD1) where the band above the ISA fingers is full on both outer layers. They cut slots in the
  +3V3 plane, not in GND. The boot ROM of this branch uses In2.Cu much more: see the next point.
* **Boot ROM corner (this branch, 2026-11-12).** Making room meant cutting and re-joining a lot: the 17 nets that
  left the logic column to the right each got a 12.9 mm jog, and everything between the column, U1/U2 and the
  fingers was laid again. How it was done:
  * **By hand**: SA0–SA7 from their fingers straight up into the socket on F.Cu, without vias (the socket is turned
    so that they arrive in pin order); SA10–SA14 through a via beside each finger, then on **In2.Cu** under J3 and
    under the socket, round its bottom left corner and into its left-hand pins (SA12 straight up into its pin);
    U16 on the back inside the socket: its six inputs through the gaps between the socket's right-hand pins, its
    three outputs each up through its own gap of the top rows (to the solder jumpers that U17 replaced on
    2026-11-19), +5 V from C49 and a ground via under the chip; the +12 V track past R1; R31/R32; the Waveblaster
    header's AGND pins back into the analog island; a via for the ground finger B31.
  * **Autorouted** (Freerouting): first the 13 nets with open links outside the corner, at 0.2 mm; then the corner
    at 0.15 mm, with In2.Cu opened for signals inside x 116.6–172.0, y 101.9–128.2. It left seven links open.
    Those, and `~ROM_EN` (now ROM_SEL0; the autorouter had taken it through the analog section), were closed with a grid
    router (0.05 mm grid, same rules), all but `~SMEMR`: that one was laid by hand, between the vias of SA3 and
    SA4 east of the socket after moving both a little.
  * **Moved as a block afterwards**: to bring the socket in line with the DIPs it went 0.75 mm to the right with
    U16 and every track and via inside its pad field. The lanes that cross the field's edge horizontally just got
    shorter or longer; the eight address lines from the fingers, the fan-out on its right (with the four vias of
    SA3, SA4, `~SMEMR` and `~IOR`, which now sit in two columns), A8 and IRQ past its top right corner and the
    jumper wiring were laid again by hand. No autorouter run was needed for that.
  * **J3 3 mm to the right** (2026-11-16) put its pins where tracks ran between them and its right end into the
    band of diagonals that run from U1/U2 to the fingers of SA16–SA19, AEN, IOW and SMEMR. Its jumper links were
    laid again by hand (the IRQ lanes under it 3 mm longer, each DMA line climbing diagonally from its finger to
    its pin, the IRQ bar fed through a via where pin 2 was). The tracks it displaced (SA5, SA15–SA18, AEN, ADS,
    `~IOW`, `~SMEMR`, IRQ2, DRQ and DACK) were cut back to two boxes round it and joined again with the grid
    router. Freerouting stalled at seven open links on that task; the grid router closed all of them once
    `~SMEMR` and `~IOW` went first. The cost: eight more vias, about 30 mm more on In2.Cu, SA5 17 mm longer.
  * **In2.Cu now carries 0.79 m of signal track** (34 nets, the longest ~SMEMW with 54 mm, SD7 and SA5 with 49 mm each and
    SA10–SA14 with 22–47 mm each), nearly all of it in that corner. The +3V3 plane is cut into strips there. **One
    strip of 15 mm² under U1 is cut off from the rest of the plane**; the only thing on it is U1's supply pin,
    which a 0.2 mm track on the back joins to its capacitor C2. The GND plane has no track in it.
  * **What is not pretty**: ADS changes layer eleven times (eight on the plain v2.1), SD4 and SD6 six times each
    (four and two), IOCHRDY four times (none), SA5, SA17 and DRQ three times each, and the autorouted corner has
    none of the order of the rest of the board. It passes DRC; it was not reviewed line by line.
* **Routing rules**: no copper between the gold fingers (rule areas between them; tracks leave each finger straight
  up) and no vias over the fingers (rule area from y 128.3); digital tracks kept off the analog islands where possible
  (see [Audio](#audio) for what crosses). **Two signal tracks run on F.Cu under U9**, whose metal back (GND) lies
  on the board with only the solder mask between them: ROM_SEL1 crosses under it for about 14 mm (since U17 was added
  on 2026-11-19; this README said until 2026-11-27 that nothing ran there) and I/O CH RDY passes under one corner of
  its tab for under 2 mm. No via is under it. **Insulate U9 from the board**: see [Power](#power).
* **TSSOP escape**: U1, U2 and U10 are routed through their 0.7 mm test pads, with vias in most test pads, so their
  pins reach both outer layers without fanning out past the toes.
* **Changes to the user's placement**: R4 in series on RUN and the RUN button SW2 next to BOOTSEL SW1 (J10's 1×2
  header is gone; see [Power](#power)); U9 lying down, tab down; the version (`v2.1.1` now) at (212.84, 40.39) with the copper logo
  (see below); H1/H2 without silkscreen; on the back, the title, copyright, licence, project URL and thanks in one
  framed group behind U1/U2. **C38 moved out from under the Waveblaster daughterboard** (its 5 × 11 mm can was
  taller than the daughterboard's 11 mm clearance) to (184.75, 77.0), between the mixer and RUN, still on the
  AVDD/AGND islands: its pads go straight into the In2 AVDD and In1 AGND islands, so it needs no tracks. For the
  audio this is the same capacitor: it is the AVDD reservoir behind FB4, and at audio frequencies the island planes
  join it to the DAC with milliohms, while C17 (10 µF) and C15/C16 (0.1 µF) stay at U10's pins for the local
  decoupling. C38 is now in the `Mixer + line out` group; the C29 label moved above C29, as C28's is. **C39 and C40
  moved 2.19 mm right together** (to x 171.19 / 179.69, pad 1), to get C39 out from under the daughterboard; their
  four track ends were stretched onto the moved pads. **The PicoGUS logo and the version text then moved 1.02 mm right as
  one group**, so they sit centred between C40 and the board edge: 0.77 mm from C40's silkscreen outline to the "P"
  and from the end of the version text to the edge (letters x 186.92–212.69, the version at (212.84, 40.58)).
* **Radio module in, USB-C moved (2026-11-11)**: U14 took the USB-C's place at the bracket end. J6 went to v2.0's
  place on the bottom edge, with R19/R20 standing above it. D2 moved to the strip above SW1/SW2 (and into the
  `Core2350B + power` group). R33/R34 stood in a row above the module, C47 above them (since 2026-11-17 they and
  R19/R20 are 0805s on the back: see [Radio module](#radio-module-optional)). What crossed that corner was
  rerouted by hand: **+5V** from the ISA finger to F1 (the feed of everything on +5V) now runs on the front between
  the Core2350B's pin column and the module's lands and changes to the back at (198.6, 120.2); **RV_DATA, RV_CLK,
  the USB-C's VBUS and its data pair** run on the back under the module; the radio's four signals leave the
  Core2350B on the back, under the +5V track, and reach the module through vias next to its lands. The ISA D3
  line now stays on the front all the way (two vias less), and the old VSYS run to D2's former place is gone (VSYS reaches D2 from C12). Labels: `RUN` (now
  0.9 mm, like `BOOTSEL`) and `BOOTSEL` moved sideways to clear D2; `USB-C FLASH` (1.0 mm) stands left of J6;
  `USB HOST` moved 1.7 mm right; `WIFI` is new. The references of H1, H2, J2 and J4 are hidden; those of J6 and F1
  are inside their own outlines.
* **`THT` under the version on the front, added on 2026-12-04**, silkscreen only, asked for by polpo: the front
  reads `v2.1.1` and below it, centred, `THT` (same Jost weight and size, baseline 1.75 mm lower). The version
  moved up 0.19 mm for it, so that the middle of the gap between the two lines is level with the bottom edge of
  the logo's S (y = 41.18). **Boards made from the files before that (commit 8a82406 and earlier, v2.1.0 among
  them) have the version alone, with its baseline near the bottom of the logo.**
* **The line between `IRQ` and `DMA` at J3 moved on 2026-12-04**, silkscreen only: it is between the IRQ 7 and the
  DMA 1 jumper positions, at x = 153.00. Before that it was one position to the left (x = 150.46), between IRQ 5
  and IRQ 7, so IRQ 7 looked like a DMA jumper. **Boards made from the files before that day (commit 6c1c585 and
  earlier, v2.1.0 among them) have the line in the old place**; the labels above the pins were always right.
* **Labels moved on 2026-11-27**, silkscreen only: C23, C16, R31 and R32 are inside their parts like the other
  capacitors and resistors, U13 is between its pad columns and U16 on its chip on the back; C41 and C42 are inside
  their outlines beside the pad row; D1 is upright, above and right of the LED; H1 and J2 have no label (`SWD` names
  J2); D3's cathode mark K is left of its pad. Before that the labels of C16, C41, C42, D1, U13 and J2 and the K
  were partly printed on a pad and cut off there, and C23's lay on J9's outline. **Boards made from the files before
  that day (commit d2338c3 and earlier) have the old labels.** U14's reference is left of the module's lands. C38's
  reference is horizontal, left of the capacitor (2026-11-17; it stood on end before). On the back: R33/R34 on end
  below their resistors, R19/R20 below theirs.
* **PicoGUS logo in copper, as on v1.3.2**: the eight solder-mask openings (the letters) with copper letters 0.15 mm
  larger under them, and a rule area that keeps tracks and vias off them. The version, `v2.1.1`, stands right of it (Jost 1.2 mm), with `THT` below it.
* **Silkscreen labels** (Jost, embedded in the board file as on v1.3.2): `WAVEBLASTER`, `MIXER`, `DAC`, `WT VOL`,
  `MIDI OUT`, `LINE OUT`, `USB HOST`, `WIFI`, `USB-C FLASH`, `RUN`, `BOOTSEL`, `UART`, `SWD`, and `IRQ`/`DMA` over J3.
  On this branch, in KiCad's stroke font: `BOOT ROM` below the socket and, on the back, `U16` on its chip between
  the socket's pin rows and `U17` on its chip between U7's pins (the jumper labels `BOOT ROM SEGMENT`, `CLOSE ONE`, `C800`,
  `D000` and `D800` went with the jumpers on 2026-11-19); `R36` stands on its body, as U9 and C20 leave no room
  beside it. With KiCad's silkscreen checks switched on (they are off in the project) no reference or other text
  is on a pad or on another part's outline any more. What the checks still list is part outlines, not text: the
  outlines of C4-C7 where they cross the pins of the chips they sit between (40), U12's corner mark on its pin 1,
  and the divider line at J3 (twice).
* **Attribution block on the back**, in a frame, as three paragraphs with a blank line between them: name and
  copyright, licence and link, thanks. Its link is `https://github.com/waagbo/picogus-tht` (2026-11-24; before
  that upstream's `github.com/polpo/picogus`). The frame is 26.6 × 13.4 mm and sits between the through-hole pads
  round it: C2 and C3 above, J3 below (2.3 and 2.8 mm away), D3 and R13 on one side and the flash socket's pins on
  the other (4.7 and 3.8 mm). It is 0.6 mm off the exact middle, where 9 via holes fall in letters instead of 13
  (the vias are tented, but their holes take the ink).
* **Groups, as on v1.3.2**, so a block moves as one: `74AHCT126 (U6)`, `74AHC00 (U4)`, `74AHC00 (U5)`,
  `74AHC14 (U3)` (with the column resistors), `74AHC244 (U7)`, `ISA bus switches (U1, U2)`,
  `Waveblaster header (J8)`, `DAC (U10)`, `Mixer + line out (U11, J9)`, `WT volume (U13)`, `MIDI out (J7)`,
  `USB host (J5)`, `USB-C (J6)`, `WiFi radio (U14)`, `Core2350B + power (U12)`, `IRQ/DMA jumpers (J3)`, `PicoGUS logo`,
  `Copyright and attribution (back)`, the bracket drawing and, on this branch, `Boot ROM (U15, U16, U17)` (with R35, R36 and C48–C50).
* **R21–R30 (mixer) are on 10.16 mm pitch** like every other lying resistor on the card, and so are R31, R32
  (side by side right of J8, their upper pads in line with its top pin row; -12 V and UART_TX pass between their
  lower pads) and, on this branch,
  R35 (below U9) and R36 (above it). **R19, R20, R33 and R34 are 0805s on the back** (2026-11-17): around the radio module and the
  USB-C connector there is no room to lay four through-hole resistors flat (between the module and J6 the strip is
  13.1 × 3.2 mm, room for one), and no part on the card stands any more.
