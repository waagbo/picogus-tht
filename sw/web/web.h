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

// Web server for PicoGUS on Pico W (CYW43) boards.
//
// Design rules (the sound card always wins):
//  * Everything network related runs on core 1, in thread mode, from web_task().
//    Audio, PIC timers and USB are interrupt driven or run in the same loop, so
//    they preempt or share time with the web server, never the other way round.
//  * Core 0 (the ISA bus loop) only ever touches a handful of flags through the
//    non-blocking functions marked "core 0" below.
//  * The CYW43 driver runs in lwIP "poll" mode: no background interrupts besides
//    the tiny host-wake GPIO handler, which runs at the lowest NVIC priority.
//  * web_task() is rate limited and each call does a bounded amount of work.
//    Where the WiFi driver has to wait for its chip, the mode's wait hook keeps
//    the audio going (web_set_wait_hook()).

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- core 0 (ISA loop) hooks: all non-blocking ----------------------------

// Call once from main() on core 0 before core 1 is launched.
void web_init_core0(void);
// Call from main() on core 0 once all PIO/DMA resources have been claimed.
// WiFi is not brought up before this, so the CYW43 driver can never grab a
// state machine that the ISA bus code expects to be free.
void web_core0_ready(void);
// pgusinit /wifissid + /wifipass were sent: reconnect with the new credentials
void web_wifi_request_connect(void);
// pgusinit /wifistatus: latch the current status string for reading
void web_wifi_request_status(void);
// pgusinit /wifistatus: next character of the status string (0 terminates)
char web_wifi_read_status_char(void);

// Flash access arbitration between core 0 (settings save from pgusinit) and
// core 1 (reading the CYW43 firmware blob, firmware upload from the web).
// Returns false if core 1 is currently using the flash; retry later.
bool web_flash_try_lock(void);
void web_flash_unlock(void);

// ---- core 1 --------------------------------------------------------------

// Call from the core 1 main loop of every mode. Cheap when there is no work.
void web_task(void);

// Work that must go on while web_task() waits for the WiFi chip. The chip's
// driver busy waits on core 1, in steps of up to 50ms while it starts the chip
// and of a few ms while it joins a network or waits for an answer. Modes whose
// audio is made in the core 1 loop, not in an interrupt (Sound Blaster and
// AdLib: the OPL emulation), pass the part of their loop that keeps the audio
// buffer filled. It is called over and over during those waits, never from
// itself, and must return quickly once the buffer is full.
void web_set_wait_hook(void (*hook)(void));

// ---- self test: the test tone (web_selftest.c) -----------------------------

// A mode with an audio output tells the web server its sample rate, once the
// output runs and again whenever the rate changes (GUS). Without this call
// the Self Test screen has no test tone.
void web_tone_set_rate(uint32_t hz);
// Samples left of the test tone, 0 while there is none
extern volatile uint32_t web_tone_left;
uint32_t web_tone_sample(void);
// In the mode's audio interrupt, on the word it gives to the I2S state machine
// (left in bits 0-15, right in bits 16-31): the test tone takes its place
// while one plays.
static inline uint32_t web_tone_apply(uint32_t word) {
    return __builtin_expect(web_tone_left != 0, 0) ? web_tone_sample() : word;
}

// ---- provided by the mode, for the Information screen (optional) ----------

typedef struct {
    const char *name;   // what is buffered, e.g. "OPL"
    uint32_t underruns; // times the buffer ran empty while playing
    uint32_t size;      // buffer size in samples
    uint32_t low;       // fewest samples left in the buffer seen
} web_audio_stats_t;
// Weak default returns false: the mode makes its audio in an interrupt
bool web_audio_stats(web_audio_stats_t *stats);

// ---- provided by picogus.cpp, used by the web API (core 1) -----------------

// Apply one PicoGUS control register value, exactly like pgusinit would.
// Ports and the mouse sensitivity take their full 16 bit value. Returns false
// if the register may not be written from the web UI.
bool picogus_web_write(uint8_t reg, uint16_t value);
// Ask core 0 to save settings to flash (done in the same place pgusinit's
// /save is handled, so both paths behave identically).
void picogus_request_save(void);
bool picogus_save_pending(void);
// Reset settings to defaults (same as pgusinit /defaults)
void picogus_load_defaults(void);
extern const char *firmware_string;

#ifdef __cplusplus
}
#endif
