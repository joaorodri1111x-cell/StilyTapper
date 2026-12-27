#include <3ds.h>
#include <3ds/services/csnd.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "sfx.h"

#define SFX_RATE 22050
#define SFX_SAMPLES 2425
#define SFX_VOICES 4
#define MUSIC_STEPS 16
#define MUSIC_BPM 120
#define MUSIC_SAMPLES (SFX_RATE * MUSIC_STEPS * 60 / (MUSIC_BPM * 2))
#define SFX_GAIN 0.23f
#define MUSIC_GAIN 0.11f

static const int sample_counts[SFX_COUNT] = {
    1212, 2315, 771, 1764, 1433, 2425
};

static const int melody[MUSIC_STEPS] = {
    72, 76, 79, 84, 79, 76, 74, 76,
    72, 76, 79, 83, 81, 79, 76, 74
};

static const int bass[MUSIC_STEPS] = {
    48, 48, 55, 55, 53, 53, 50, 50,
    48, 48, 55, 55, 57, 57, 50, 50
};

static int16_t presets[SFX_COUNT][SFX_SAMPLES];

typedef struct {
    int channel;
    int16_t *samples;
    uint64_t busy_until;
} SfxVoice;

static SfxVoice voices[SFX_VOICES];
static int16_t *music_samples;
static int music_channel = -1;
static unsigned int next_voice;
static bool ready;
static bool enabled = true;
static bool music_requested;
static uint64_t last_hit;

static float note_frequency(int midi_note) {
    return 440.0f * powf(2.0f, (float)(midi_note - 69) / 12.0f);
}

static float square_wave(float phase) {
    return phase < 0.5f ? 1.0f : -1.0f;
}

static float triangle_wave(float phase) {
    return 1.0f - 4.0f * fabsf(phase - 0.5f);
}

static void synthesize_presets(int16_t presets[SFX_COUNT][SFX_SAMPLES]) {
    static const float frequency[SFX_COUNT] = {
        740.0f, 1046.5f, 880.0f, 587.3f, 440.0f, 220.0f
    };
    memset(presets, 0, sizeof(int16_t) * SFX_COUNT * SFX_SAMPLES);
    for (int cue = 0; cue < SFX_COUNT; cue++) {
        int count = sample_counts[cue];
        for (int i = 0; i < count; i++) {
            float t = (float)i / (float)SFX_RATE;
            float phase = fmodf(t * frequency[cue], 1.0f);
            float envelope = 1.0f - (float)i / (float)count;
            float tone = square_wave(phase);
            if (cue == SFX_MILESTONE)
                tone = 0.6f * tone + 0.4f * square_wave(fmodf(phase * 1.5f, 1.0f));
            if (cue == SFX_MISS)
                tone = 0.65f * tone + 0.35f * triangle_wave(fmodf(t * 165.0f, 1.0f));
            presets[cue][i] = (int16_t)(tone * envelope * 5600.0f);
        }
    }
}

static void synthesize_music(void) {
    const unsigned int step_samples = SFX_RATE * 60 / (MUSIC_BPM * 2);
    for (unsigned int i = 0; i < MUSIC_SAMPLES; i++) {
        unsigned int step = i / step_samples;
        unsigned int sample_in_step = i % step_samples;
        float t = (float)sample_in_step / (float)SFX_RATE;
        float fade = 1.0f;
        if (sample_in_step < 180)
            fade = (float)sample_in_step / 180.0f;
        else if (sample_in_step > step_samples - 180)
            fade = (float)(step_samples - sample_in_step) / 180.0f;

        float lead_phase = fmodf(t * note_frequency(melody[step]), 1.0f);
        float bass_phase = fmodf(t * note_frequency(bass[step]), 1.0f);
        float note = square_wave(lead_phase) * 0.55f + triangle_wave(bass_phase) * 0.28f;
        music_samples[i] = (int16_t)(note * fade * 6200.0f);
    }
}

static int find_channel(unsigned int *mask) {
    for (int channel = 0; channel < CSND_NUM_CHANNELS; channel++) {
        unsigned int bit = 1u << channel;
        if (*mask & bit) {
            *mask &= ~bit;
            return channel;
        }
    }
    return -1;
}

static void stop_channels(void) {
    for (int i = 0; i < SFX_VOICES; i++) {
        if (voices[i].channel >= 0)
            CSND_SetPlayState(voices[i].channel, 0);
    }
    if (music_channel >= 0) CSND_SetPlayState(music_channel, 0);
    csndExecCmds(false);
}

static void start_music(void) {
    if (!ready || !enabled || !music_requested || music_channel < 0 || !music_samples)
        return;
    CSND_SetPlayState(music_channel, 0);
    csndExecCmds(false);
    csndPlaySound(music_channel, SOUND_FORMAT_16BIT | SOUND_REPEAT, SFX_RATE,
                  MUSIC_GAIN, 0.0f, music_samples, music_samples,
                  MUSIC_SAMPLES * sizeof(int16_t));
}

void sfx_init(void) {
    synthesize_presets(presets);
    if (R_FAILED(csndInit())) return;

    unsigned int channels = csndChannels;
    for (int i = 0; i < SFX_VOICES; i++) {
        voices[i].channel = find_channel(&channels);
        if (voices[i].channel < 0) goto fail;
        voices[i].samples = (int16_t *)linearAlloc(sizeof(presets[0]));
        if (!voices[i].samples) goto fail;
    }

    music_channel = find_channel(&channels);
    if (music_channel < 0) goto fail;
    music_samples = (int16_t *)linearAlloc(MUSIC_SAMPLES * sizeof(int16_t));
    if (!music_samples) goto fail;
    synthesize_music();
    if (R_FAILED(CSND_FlushDataCache(music_samples, MUSIC_SAMPLES * sizeof(int16_t))))
        goto fail;
    ready = true;
    return;

fail:
    for (int i = 0; i < SFX_VOICES; i++) {
        if (voices[i].samples) linearFree(voices[i].samples);
        voices[i].samples = NULL;
        voices[i].channel = -1;
    }
    if (music_samples) linearFree(music_samples);
    music_samples = NULL;
    music_channel = -1;
    csndExit();
}

void sfx_shutdown(void) {
    if (ready) {
        stop_channels();
        csndExit();
    }
    ready = false;
    for (int i = 0; i < SFX_VOICES; i++) {
        if (voices[i].samples) linearFree(voices[i].samples);
        voices[i].samples = NULL;
        voices[i].channel = -1;
    }
    if (music_samples) linearFree(music_samples);
    music_samples = NULL;
    music_channel = -1;
}

void sfx_play(SfxCue cue) {
    if (!ready || !enabled || cue < 0 || cue >= SFX_COUNT) return;

    uint64_t now = svcGetSystemTick();
    if (cue == SFX_HIT) {
        uint64_t cooldown = (uint64_t)(35.0 * CPU_TICKS_PER_MSEC);
        if (now - last_hit < cooldown) return;
        last_hit = now;
    }

    for (int offset = 0; offset < SFX_VOICES; offset++) {
        unsigned int index = (next_voice + (unsigned int)offset) % SFX_VOICES;
        if (now < voices[index].busy_until) continue;

        memcpy(voices[index].samples, presets[cue],
               (size_t)sample_counts[cue] * sizeof(int16_t));
        if (R_FAILED(CSND_FlushDataCache(voices[index].samples,
                                         sample_counts[cue] * sizeof(int16_t))))
            return;
        csndPlaySound(voices[index].channel, SOUND_FORMAT_16BIT | SOUND_ONE_SHOT,
                      SFX_RATE, SFX_GAIN, 0.0f, voices[index].samples, NULL,
                      sample_counts[cue] * sizeof(int16_t));
        voices[index].busy_until = now +
            (uint64_t)sample_counts[cue] * CPU_TICKS_PER_MSEC / SFX_RATE;
        next_voice = (index + 1) % SFX_VOICES;
        return;
    }
}

void sfx_music(bool play) {
    music_requested = play;
    if (play) start_music();
    else if (ready && music_channel >= 0) {
        CSND_SetPlayState(music_channel, 0);
        csndExecCmds(false);
    }
}

void sfx_toggle(void) {
    enabled = !enabled;
    if (enabled) start_music();
    else if (ready) stop_channels();
}

bool sfx_enabled(void) {
    return enabled;
}
