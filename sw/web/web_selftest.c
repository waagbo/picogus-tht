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

// Self test of the web server: a test tone on the audio output and test notes
// on the MIDI port, to check a card without a DOS program.
//
//  * The tone replaces what the mode plays, at the last step before the I2S
//    state machine (web_tone_apply() in the mode's audio interrupt), so it does
//    not depend on the volume settings or on anything the PC has set up.
//    Left is 440 Hz and right is 880 Hz, so swapped channels are heard.
//  * The notes go through MIDI_Inject(), like everything the web page sends to
//    the MIDI port, timed from web_task().

#include <string.h>

#include "pico/stdlib.h"
#if PICO_ON_DEVICE
#include "hardware/gpio.h"
#include "hardware/pio.h"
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

void web_selftest_task(uint32_t now_us) {
#ifdef SOUND_MPU
    if (notes.busy) {
        notes_run(now_us);
    }
#else
    (void)now_us;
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
