/*
 *  Copyright (C) 2026  PicoGUS contributors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

// Self test of the web server: a test tone on the audio output, test notes on
// the MIDI port and a check of the pins that go to the card's audio chips, to
// check a card without a DOS program.
//
//  * The tone replaces what the mode plays, at the last step before the I2S
//    state machine (web_tone_apply() in the mode's audio interrupt), so it does
//    not depend on the volume settings or on anything the PC has set up.
//    Left is 440 Hz and right is 880 Hz, so swapped channels are heard.
//  * The notes go through MIDI_Inject(), like everything the web page sends to
//    the MIDI port, timed from web_task().
//  * The pin check drives each pin high and low and reads it back, through the
//    pad's output overrides, so the mode's PIO programs keep the pins and run
//    on. It finds a pin held at a level and two pins joined, the faults of a
//    solder bridge. An open joint looks no different from a good one here: the
//    chips' inputs take no current. That is for the pins that stay on the card.
//    The pins of the ISA side are only looked at, as driving them would reach
//    the PC: an input is seen to change, to stay at a level or to follow its
//    own pull resistor (nothing drives it: an open joint), and an output is
//    compared with the level this firmware drives.

#include <string.h>

#include "pico/stdlib.h"
#if PICO_ON_DEVICE
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/structs/io_bank0.h"
#include "hardware/structs/pads_bank0.h"
#endif

#ifdef SOUND_MPU
#include "mpu401/export.h"
#endif

#include "web.h"
#include "web_internal.h"

// ---- test tone ----------------------------------------------------------------

#define TONE_HZ 440u                // left; right is twice that
#define TONE_MAX_MS 10000u

// One period of a sine at -12 dB of full scale, and its first value again
static const int16_t sine[65] = {
    0, 803, 1598, 2378, 3135, 3862, 4551, 5197, 5793, 6333, 6811, 7225, 7568,
    7839, 8035, 8153, 8192, 8153, 8035, 7839, 7568, 7225, 6811, 6333, 5793, 5197,
    4551, 3862, 3135, 2378, 1598, 803, 0, -803, -1598, -2378, -3135, -3862, -4551,
    -5197, -5793, -6333, -6811, -7225, -7568, -7839, -8035, -8153, -8192, -8153, -8035, -7839,
    -7568, -7225, -6811, -6333, -5793, -5197, -4551, -3862, -3135, -2378, -1598, -803, 0,
};

volatile uint32_t web_tone_left;

static struct {
    uint32_t rate;              // sample rate of the mode's audio output, 0 = it has none
    volatile uint32_t step;     // phase step of the left tone per sample
    uint32_t phase;
    uint8_t channels;           // bit 0 left, bit 1 right
    volatile uint32_t sent;     // samples of tone given to the I2S state machine, ever
} tone;

static uint32_t tone_step(uint32_t rate) {
    return (uint32_t)(((uint64_t)TONE_HZ << 32) / rate);
}

void web_tone_set_rate(uint32_t hz) {
    tone.rate = hz;
    if (hz) {
        tone.step = tone_step(hz);
    }
}

static inline int32_t tone_value(uint32_t phase) {
    uint32_t i = phase >> 26;
    int32_t a = sine[i], b = sine[i + 1];
    return a + (((b - a) * (int32_t)((phase >> 10) & 0xffff)) >> 16);
}

// Called from the mode's audio interrupt, once per sample while a tone plays
uint32_t web_tone_sample(void) {
    uint32_t phase = tone.phase;
    int32_t l = (tone.channels & 1) ? tone_value(phase) : 0;
    int32_t r = (tone.channels & 2) ? tone_value(phase << 1) : 0;
    uint32_t next = phase + tone.step;
    uint32_t left = web_tone_left;
    if (left > 1) {
        web_tone_left = left - 1;
    } else if (next < phase) {
        // The time is up: end where both waves cross zero, without a click
        web_tone_left = 0;
        next = 0;
    }
    tone.phase = next;
    ++tone.sent;
    return ((uint32_t)l & 0xffff) | ((uint32_t)r << 16);
}

const char *web_selftest_tone(uint8_t channels, uint32_t ms) {
    if (channels > 3 || ms > TONE_MAX_MS) {
        return "invalid value";
    }
    if (!tone.rate) {
        return "This mode has no audio output.";
    }
    if (!channels || !ms) {
        // stop: the interrupt ends the tone at its next zero crossing
        if (web_tone_left) {
            web_tone_left = 1;
        }
        return NULL;
    }
    web_tone_left = 0;      // the interrupt leaves the tone's state alone from here
    tone.channels = channels;
    tone.phase = 0;
    web_tone_left = (uint32_t)((uint64_t)ms * tone.rate / 1000) + 1;
    return NULL;
}

// ---- MIDI test notes ----------------------------------------------------------

#ifdef SOUND_MPU
typedef struct {
    uint16_t wait_ms;       // time since the event before
    uint8_t len;
    uint8_t msg[3];         // channel 0 stands for the channel under test; channel 9 (drums) is kept
} midi_event_t;

#define NOTE(wait, n)   {wait, 3, {0x90, n, 100}}
#define OFF(wait, n)    {wait, 3, {0x80, n, 0}}
#define DRUM(wait, n)   {wait, 3, {0x99, n, 110}}
#define DRUMOFF(wait, n) {wait, 3, {0x89, n, 0}}

// A piano plays C E G C and the chord of them, then bass drum, snare, closed
// hi-hat and crash cymbal: about 3.5 seconds
static const midi_event_t midi_test[] = {
    {0, 2, {0xc0, 0}},          // program 1, a piano on General MIDI and on the MT-32
    {0, 3, {0xb0, 7, 100}},     // channel volume, should a program have left it at 0
    NOTE(0, 60), OFF(300, 60), NOTE(0, 64), OFF(300, 64), NOTE(0, 67), OFF(300, 67), NOTE(0, 72), OFF(300, 72),
    NOTE(0, 60), NOTE(0, 64), NOTE(0, 67), NOTE(0, 72),
    OFF(900, 60), OFF(0, 64), OFF(0, 67), OFF(0, 72),
    DRUM(100, 36), DRUMOFF(250, 36), DRUM(0, 38), DRUMOFF(250, 38), DRUM(0, 42), DRUMOFF(250, 42),
    DRUM(0, 49), DRUMOFF(600, 49),
};
#define MIDI_TEST_EVENTS (sizeof(midi_test) / sizeof(midi_test[0]))

static struct {
    bool busy;
    uint8_t channel;        // 0-15
    uint32_t next;          // index of the next event
    uint32_t due_us;        // when it is due
    uint32_t sent;          // bytes given to the MIDI port, ever
} notes;

// Send the events that are due. false if the MIDI port did not take one.
static bool notes_run(uint32_t now_us) {
    while (notes.busy && (int32_t)(now_us - notes.due_us) >= 0) {
        const midi_event_t *e = &midi_test[notes.next];
        uint8_t msg[3];
        memcpy(msg, e->msg, sizeof(msg));
        if ((msg[0] & 0x0f) == 0) {
            msg[0] |= notes.channel;
        }
        if (MIDI_InjectFree() < e->len) {
            return true;    // the queue is full: try again on the next call
        }
        if (!MIDI_Inject(msg, e->len)) {
            notes.busy = false;
            return false;
        }
        notes.sent += e->len;
        if (++notes.next >= MIDI_TEST_EVENTS) {
            notes.busy = false;
            break;
        }
        notes.due_us += midi_test[notes.next].wait_ms * 1000u;
    }
    return true;
}

const char *web_selftest_midi(uint8_t channel) {
    if (channel < 1 || channel > 16) {
        return "invalid value";
    }
    if (notes.busy) {
        return "The test notes are still playing.";
    }
    if (MIDI_InjectHeld()) {
        return "A program is using the MPU-401 in intelligent mode.";
    }
    notes.channel = (uint8_t)(channel - 1);
    notes.next = 0;
    notes.due_us = time_us_32();
    notes.busy = true;
    if (!notes_run(notes.due_us)) {
        return "The MIDI port is not running.";
    }
    return NULL;
}
#endif // SOUND_MPU

static void pins_task(uint32_t now_us);

void web_selftest_task(uint32_t now_us) {
#ifdef SOUND_MPU
    if (notes.busy) {
        notes_run(now_us);
    }
#endif
    pins_task(now_us);
}

// ---- pin check ------------------------------------------------------------------

// The chip pin a GPIO goes to is named on the PicoGUS v2.1, whose schematic
// these come from
#if PICOGUS_BOARD_V21
#define AT(pin) pin
#else
#define AT(pin) NULL
#endif

// Pins this firmware drives into chips on the card, with nothing else on the
// net that drives or loads it
static const struct {
    uint8_t gpio;
    uint8_t group;          // pins of one chip are checked against each other
    const char *name;
    const char *at;
} test_pins[] = {
#ifdef PICO_AUDIO_I2S_DATA_PIN
    {PICO_AUDIO_I2S_DATA_PIN, 0, "DAC data (DIN)", AT("U10 pin 14")},
    {PICO_AUDIO_I2S_CLOCK_PIN_BASE, 0, "DAC bit clock (BCK)", AT("U10 pin 13")},
    {PICO_AUDIO_I2S_CLOCK_PIN_BASE + 1, 0, "DAC word clock (LRCK)", AT("U10 pin 15")},
#endif
#if PICOGUS_BOARD_V21
    // M62429, the volume control of the wavetable header
    {24, 1, "Wavetable volume data", "U13 pin 4"},
    {25, 1, "Wavetable volume clock", "U13 pin 5"},
#endif
};
#define TEST_PINS (sizeof(test_pins) / sizeof(test_pins[0]))

// The ISA side. Driving these would reach the PC: the address and data lines go
// through bus switches to the slot, the strobes come out of gates, and the
// interrupt, DMA and wait lines go on to the slot. They are only looked at.
// GPIO numbers as in isa/isa_io.pio and isa/isa_dma.pio.
//
// Inputs: what drives them is a chip of the card, and behind it the PC
static const struct {
    uint8_t gpio;
    const char *name;
    const char *at;
} in_pins[] = {
    {6, "ISA address 0", AT("U1 pin 4")}, {7, "ISA address 1", AT("U1 pin 7")},
    {8, "ISA address 2", AT("U1 pin 12")}, {9, "ISA address 3", AT("U1 pin 9")},
    {10, "ISA address 4", AT("U2 pin 4")}, {11, "ISA address 5", AT("U2 pin 7")},
    {12, "ISA address 6", AT("U2 pin 12")}, {13, "ISA address 7", AT("U2 pin 9")},
    {14, "ISA address 8", AT("U7 pin 14")}, {15, "ISA address 9", AT("U7 pin 12")},
    {4, "ISA write (IOW)", AT("U4 pin 6")}, {5, "ISA read (IOR)", AT("U4 pin 3")},
    {19, "DMA acknowledge (DACK)", AT("U3 pin 6")}, {20, "DMA terminal count (TC)", AT("U7 pin 18")},
};
#define IN_PINS (sizeof(in_pins) / sizeof(in_pins[0]))

// Outputs of this firmware: a level other than the one it drives is a fault
static const struct {
    uint8_t gpio;
    const char *name;
    const char *at;
} watch_pins[] = {
    {27, "Address/data switch", AT("U1, U2 pin 1")},
    {21, "Interrupt (IRQ)", AT("U7 pin 15")},
    {22, "DMA request (DRQ)", AT("U7 pin 17")},
    {26, "Bus wait (IOCHRDY)", AT("U6 pin 4")},
#ifdef PICO_DEFAULT_UART_TX_PIN
    {PICO_DEFAULT_UART_TX_PIN, "MIDI out", AT("U4 pin 12")},
#endif
#ifdef PICOGUS_BOOTROM_SEL0_PIN
    {PICOGUS_BOOTROM_SEL0_PIN, "Boot ROM select 0", AT("U17 pin 14")},
    {PICOGUS_BOOTROM_SEL1_PIN, "Boot ROM select 1", AT("U17 pin 2")},
#endif
};
#define WATCH_PINS (sizeof(watch_pins) / sizeof(watch_pins[0]))
_Static_assert(WATCH_PINS <= WEB_PIN_WATCH_MAX, "room for the watched pins");
_Static_assert(TEST_PINS + IN_PINS + WATCH_PINS <= WEB_SELFTEST_MAX_PINS, "room for all pins");

#define PIN_SETTLE_US 5         // a driven pin
#define PIN_FLOAT_US 40         // a pin left to its pull resistor (about 50 kohm into a few pF)
// Looking at the ISA pins: rounds of a spell with pull-ups and one with
// pull-downs, each of bursts of samples a while apart. About 5 ms in all.
#define LOOK_ROUNDS 3
#define LOOK_BURSTS 16
#define LOOK_SAMPLES 8
#define LOOK_GAP_US 50
#define LOOK_DRIVEN_MIN 16      // samples of a driven level before a wrong one counts

#if PICO_ON_DEVICE
static uint32_t pin_pads[TEST_PINS + 1];

static void pin_begin(uint32_t i, uint gpio) {
    pin_pads[i] = pads_bank0_hw->io[gpio];
    gpio_set_input_enabled(gpio, true);
}

static void pin_end(uint32_t i, uint gpio) {
    pads_bank0_hw->io[gpio] = pin_pads[i];
    gpio_set_outover(gpio, GPIO_OVERRIDE_NORMAL);
    gpio_set_oeover(gpio, GPIO_OVERRIDE_NORMAL);
}

static void pin_drive(uint gpio, bool high) {
    gpio_set_outover(gpio, high ? GPIO_OVERRIDE_HIGH : GPIO_OVERRIDE_LOW);
    gpio_set_oeover(gpio, GPIO_OVERRIDE_HIGH);
    busy_wait_us_32(PIN_SETTLE_US);
}

// Take the pin to a level and let go of it with the pull resistor of that
// level, so a pin with nothing else on it stays there
static void pin_release(uint gpio, bool high) {
    pin_drive(gpio, high);
    gpio_set_pulls(gpio, high, !high);
    gpio_set_oeover(gpio, GPIO_OVERRIDE_LOW);
}

static bool pin_read(uint gpio) {
    busy_wait_us_32(PIN_FLOAT_US);
    return gpio_get(gpio);
}

#define PIN_EDGES (GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE)

// The pads latch the edges on a pin whether an interrupt asks for them or not:
// start counting from here
static void pins_forget_edges(void) {
    for (uint32_t i = 0; i < IN_PINS; ++i) {
        gpio_acknowledge_irq(in_pins[i].gpio, PIN_EDGES);
    }
}

// Look at the ISA pins without driving any. The pull resistors of the inputs
// are no match for a chip's output, so a driven pin does not notice; a pin with
// nothing on it follows them. (A floating pin of an RP2350 with erratum E9
// stays high under its pull-down: it then passes for a pin held high.)
static void pins_look(web_pin_look_t *l) {
    uint32_t mask = 0, pads[IN_PINS];
    memset(l, 0, sizeof(*l));
    for (uint32_t i = 0; i < IN_PINS; ++i) {
        uint gpio = in_pins[i].gpio;
        mask |= 1u << gpio;
        pads[i] = pads_bank0_hw->io[gpio];
        // before the pull resistors make edges of their own
        if (io_bank0_hw->intr[gpio / 8] & (PIN_EDGES << (4 * (gpio % 8)))) {
            l->changed |= 1u << gpio;
        }
    }
    l->and_up = l->and_down = mask;
    for (uint32_t round = 0; round < 2 * LOOK_ROUNDS; ++round) {
        bool up = !(round & 1);
        for (uint32_t i = 0; i < IN_PINS; ++i) {
            gpio_set_pulls(in_pins[i].gpio, up, !up);
        }
        busy_wait_us_32(PIN_FLOAT_US);
        uint32_t all = mask, any = 0;
        for (uint32_t burst = 0; burst < LOOK_BURSTS; ++burst) {
            for (uint32_t k = 0; k < LOOK_SAMPLES; ++k) {
                uint32_t v = gpio_get_all();
                all &= v;
                any |= v;
            }
            for (uint32_t w = 0; w < WATCH_PINS; ++w) {
                uint gpio = watch_pins[w].gpio;
                uint32_t status = io_bank0_hw->io[gpio].status;
                if (!(status & IO_BANK0_GPIO0_STATUS_OETOPAD_BITS)
                    || !(pads_bank0_hw->io[gpio] & PADS_BANK0_GPIO0_IE_BITS)) {
                    continue;       // not driven now, or its level cannot be read
                }
                bool level = status & IO_BANK0_GPIO0_STATUS_OUTTOPAD_BITS;
                if (l->driven[w][level] < UINT16_MAX) ++l->driven[w][level];
                if (!(status & IO_BANK0_GPIO0_STATUS_INFROMPAD_BITS) == level) ++l->wrong[w][level];
            }
            busy_wait_us_32(LOOK_GAP_US);
        }
        if (up) {
            l->and_up &= all;
            l->or_up |= any;
        } else {
            l->and_down &= all;
            l->or_down |= any;
        }
    }
    for (uint32_t i = 0; i < IN_PINS; ++i) {
        pads_bank0_hw->io[in_pins[i].gpio] = pads[i];
    }
    busy_wait_us_32(PIN_FLOAT_US);
    pins_forget_edges();
}
#else
// the unit test's model of the pins
void test_pin_drive(unsigned gpio, bool high);
void test_pin_release(unsigned gpio, bool high);
bool test_pin_read(unsigned gpio);
void test_pins_look(web_pin_look_t *l);
#define pin_begin(i, gpio) ((void)0)
#define pin_end(i, gpio) ((void)0)
#define pin_drive test_pin_drive
#define pin_release test_pin_release
#define pin_read test_pin_read
#define pins_look test_pins_look
#define pins_forget_edges() ((void)0)
#endif

uint32_t web_selftest_pins(web_selftest_pin_t *out, uint32_t max) {
    uint32_t n = 0;
    for (uint32_t i = 0; i < TEST_PINS && n < max; ++i, ++n) {
        out[n] = (web_selftest_pin_t){.gpio = test_pins[i].gpio, .name = test_pins[i].name, .at = test_pins[i].at, .bridge = -1};
        pin_begin(i, test_pins[i].gpio);
        pin_release(test_pins[i].gpio, false);
    }
    uint32_t tested = n;
    // each pin alone, the others let go
    for (uint32_t i = 0; i < tested; ++i) {
        unsigned gpio = out[i].gpio;
        uint8_t f = 0;
        pin_drive(gpio, true);
        if (!pin_read(gpio)) f |= WEB_PIN_NOT_HIGH;
        pin_release(gpio, true);
        if (!pin_read(gpio)) f |= WEB_PIN_HELD_LOW;
        pin_drive(gpio, false);
        if (pin_read(gpio)) f |= WEB_PIN_NOT_LOW;
        pin_release(gpio, false);
        if (pin_read(gpio)) f |= WEB_PIN_HELD_HIGH;
        out[i].flags = f;
    }
    // pairs: a pin that follows another one both ways is joined to it
    for (uint32_t i = 0; i < tested; ++i) {
        for (uint32_t j = 0; j < tested; ++j) {
            if (i == j || test_pins[i].group != test_pins[j].group || out[j].bridge >= 0) continue;
            unsigned a = out[i].gpio, b = out[j].gpio;
            pin_release(b, false);
            pin_drive(a, true);
            bool up = pin_read(b);
            pin_release(b, true);
            pin_drive(a, false);
            bool down = !pin_read(b);
            pin_release(a, false);
            pin_release(b, false);
            if (up && down) {
                out[j].bridge = (int8_t)a;
                if (out[i].bridge < 0) out[i].bridge = (int8_t)b;
            }
        }
    }
    for (uint32_t i = 0; i < tested; ++i) {
        pin_end(i, out[i].gpio);
    }

    // the ISA side, only looked at
    web_pin_look_t look;
    pins_look(&look);
    for (uint32_t i = 0; i < IN_PINS && n < max; ++i, ++n) {
        uint32_t bit = 1u << in_pins[i].gpio;
        bool high_up = look.and_up & bit, low_down = !(look.or_down & bit);
        uint8_t seen = 0;
        if ((look.or_up | look.or_down) & bit) seen |= WEB_PIN_SEEN_HIGH;
        if (!(look.and_up & look.and_down & bit)) seen |= WEB_PIN_SEEN_LOW;
        if ((look.changed | (look.or_up & ~look.and_up) | (look.or_down & ~look.and_down)) & bit) seen |= WEB_PIN_SEEN_CHANGE;
        out[n] = (web_selftest_pin_t){.gpio = in_pins[i].gpio, .name = in_pins[i].name, .at = in_pins[i].at, .bridge = -1,
            .flags = (uint8_t)(WEB_PIN_INPUT | (high_up && low_down ? WEB_PIN_FLOATS : 0)), .seen = seen};
    }
    for (uint32_t i = 0; i < WATCH_PINS && n < max; ++i, ++n) {
        uint8_t f = WEB_PIN_WATCHED, seen = 0;
        for (int level = 0; level < 2; ++level) {
            if (look.driven[i][level]) seen |= level ? WEB_PIN_SEEN_HIGH : WEB_PIN_SEEN_LOW;
            // a level it never reaches; an edge that a sample caught does not count
            if (look.driven[i][level] >= LOOK_DRIVEN_MIN && look.wrong[i][level] == look.driven[i][level]) {
                f |= level ? WEB_PIN_NOT_HIGH : WEB_PIN_NOT_LOW;
            }
        }
        out[n] = (web_selftest_pin_t){.gpio = watch_pins[i].gpio, .name = watch_pins[i].name, .at = watch_pins[i].at, .bridge = -1,
            .flags = f, .seen = seen};
    }
    return n;
}

// The ISA inputs count their changes from the last pin check. The first one
// counts from here: a few seconds after the start, when the pins have settled.
static void pins_task(uint32_t now_us) {
    static bool armed;
    if (!armed && now_us > 3000000u) {
        armed = true;
        pins_forget_edges();
    }
}

bool web_selftest_pins_wavetable(void) {
#if PICOGUS_BOARD_V21
    return true;
#else
    return false;
#endif
}

// ---- state for the web page ----------------------------------------------------

void web_selftest_get(web_selftest_info_t *info) {
    memset(info, 0, sizeof(*info));
    info->rate = tone.rate;
    info->data_pin = -1;
    info->clock_pin = -1;
#if PICO_ON_DEVICE && defined(PICO_AUDIO_I2S_DATA_PIN)
    if (tone.rate) {
        // What the mode's audio setup left behind: the three I2S pins belong
        // to the audio PIO, and its state machine runs
        const gpio_function_t func = __CONCAT(GPIO_FUNC_PIO, PICO_AUDIO_I2S_PIO);
        info->data_pin = PICO_AUDIO_I2S_DATA_PIN;
        info->clock_pin = PICO_AUDIO_I2S_CLOCK_PIN_BASE;
        info->pins_ok = gpio_get_function(PICO_AUDIO_I2S_DATA_PIN) == func
            && gpio_get_function(PICO_AUDIO_I2S_CLOCK_PIN_BASE) == func
            && gpio_get_function(PICO_AUDIO_I2S_CLOCK_PIN_BASE + 1) == func;
        info->sm_on = (__CONCAT(pio, PICO_AUDIO_I2S_PIO)->ctrl >> (PIO_CTRL_SM_ENABLE_LSB + PICO_AUDIO_I2S_SM)) & 1;
    }
#endif
    uint32_t left = web_tone_left;
    info->tone_channels = left ? tone.channels : 0;
    info->tone_ms = tone.rate ? (uint32_t)((uint64_t)left * 1000 / tone.rate) : 0;
    info->tone_sent = tone.sent;
#ifdef SOUND_MPU
    info->midi_busy = notes.busy;
    info->midi_channel = (uint8_t)(notes.channel + 1);
    info->midi_held = MIDI_InjectHeld();
    info->midi_sent = notes.sent;
#endif
}
