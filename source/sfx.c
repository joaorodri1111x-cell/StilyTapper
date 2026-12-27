#include <3ds.h>
#include <3ds/env.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "sfx.h"

#define SFX_RATE 22050
#define SFX_SAMPLES 2425
#define SFX_VOICES 4
#define SFX_GAIN 0.40f

static const int sample_counts[SFX_COUNT] = {
    1212, 2315, 771, 1764, 1433, 2425
};

typedef struct {
    ndspWaveBuf wave;
    int16_t *samples;
} SfxVoice;

static SfxVoice voices[SFX_VOICES];
static int16_t presets[SFX_COUNT][SFX_SAMPLES];
static unsigned int next_voice;
static bool ready;
static bool enabled = true;
static bool ndsp_started;
static uint64_t last_hit;

static void synthesize_presets(void) {
    static const float frequency[SFX_COUNT] = {
        740.0f, 1046.5f, 880.0f, 587.3f, 440.0f, 220.0f
    };
    static const float duration[SFX_COUNT] = {
        0.055f, 0.105f, 0.035f, 0.080f, 0.065f, 0.110f
    };

    for (int cue = 0; cue < SFX_COUNT; cue++) {
        int count = (int)(duration[cue] * SFX_RATE);
        for (int i = 0; i < count; i++) {
            float t = (float)i / (float)SFX_RATE;
            float envelope = 1.0f - (float)i / (float)count;
            float tone = sinf(2.0f * (float)M_PI * frequency[cue] * t);
            if (cue == SFX_MILESTONE)
                tone = 0.68f * tone + 0.32f * sinf(2.0f * (float)M_PI * frequency[cue] * 1.5f * t);
            if (cue == SFX_MISS)
                tone = 0.7f * tone + 0.3f * sinf(2.0f * (float)M_PI * 165.0f * t);
            presets[cue][i] = (int16_t)(tone * envelope * 8000.0f);
        }
    }
}

void sfx_init(void) {
    /* Avoid libctru's unsafe DSP initialization path without the loader component. */
    if (!envGetHandle("hb:ndsp")) return;
    if (R_FAILED(ndspInit())) return;
    ndsp_started = true;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    synthesize_presets();

    for (int i = 0; i < SFX_VOICES; i++) {
        voices[i].samples = (int16_t *)linearAlloc(sizeof(presets[0]));
        if (!voices[i].samples) {
            sfx_shutdown();
            return;
        }
        memset(&voices[i].wave, 0, sizeof(voices[i].wave));
        voices[i].wave.data_vaddr = (u32 *)voices[i].samples;
        voices[i].wave.looping = false;
        ndspChnSetFormat(i, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetRate(i, (float)SFX_RATE);
        float mix[12] = { SFX_GAIN, SFX_GAIN };
        ndspChnSetMix(i, mix);
    }
    ready = true;
}

void sfx_shutdown(void) {
    ready = false;
    if (ndsp_started) {
        for (int i = 0; i < SFX_VOICES; i++)
            ndspChnWaveBufClear(i);
        ndspExit();
        ndsp_started = false;
    }
    for (int i = 0; i < SFX_VOICES; i++) {
        if (voices[i].samples) linearFree(voices[i].samples);
        voices[i].samples = NULL;
        memset(&voices[i].wave, 0, sizeof(voices[i].wave));
    }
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
        SfxVoice *voice = &voices[index];
        if (voice->wave.status != NDSP_WBUF_DONE &&
            voice->wave.status != NDSP_WBUF_FREE)
            continue;

        int count = sample_counts[cue];
        memcpy(voice->samples, presets[cue], (size_t)count * sizeof(int16_t));
        voice->wave.nsamples = count;
        voice->wave.looping = false;
        voice->wave.status = NDSP_WBUF_FREE;
        DSP_FlushDataCache(voice->samples, (u32)count * sizeof(int16_t));
        ndspChnWaveBufAdd(index, &voice->wave);
        next_voice = (index + 1) % SFX_VOICES;
        return;
    }
}

void sfx_toggle(void) {
    if (ready) enabled = !enabled;
}

bool sfx_enabled(void) {
    return ready && enabled;
}
