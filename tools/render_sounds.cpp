// Renders the firmware's sounds to WAV files with the real AudioCore code, so
// they can be auditioned on a computer (for example with "afplay").
//
// It renders every sound of Sounds.cpp, the four synth instruments (one note and
// a run up and down the scale) and the Groove (the default, every synth preset
// over the default beat and every beat under the default synth), built from the
// same tables the firmware uses (SynthSounds.cpp, GroovePatterns.cpp).
//
// Usage: render_sounds [--out DIR] [--hp HZ] [--list] [name ...]
//   --hp HZ   apply a 2nd-order high-pass at HZ as a rough imitation of a tiny
//             speaker that loses the bass (try 500). It does NOT model the PWM
//             carrier, the resistor and capacitor, or the real speaker.
//   no names  renders every sound, plus all.wav with all of them in a row.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "AudioCore.h"
#include "Sounds.h"
#include "SynthSounds.h"
#include "GroovePatterns.h"
#include "Config.h"

static const float kPi = 3.14159265358979f;
static float g_gain = 1.8f;   // fixed gain, so that relative loudness is preserved

// RBJ cookbook high-pass biquad.
struct HighPass {
  float b0, b1, b2, a1, a2, x1, x2, y1, y2;
  bool on;
  HighPass() : b0(1), b1(0), b2(0), a1(0), a2(0), x1(0), x2(0), y1(0), y2(0), on(false) {}
  void set(float fc, float fs) {
    float w = 2 * kPi * fc / fs, c = cosf(w), s = sinf(w), alpha = s / (2 * 0.7071f);
    float a0 = 1 + alpha;
    b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = (1 + c) / 2 / a0;
    a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
    on = true;
  }
  float run(float x) {
    if (!on) return x;
    float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return y;
  }
};

// A rendered item is some timed events on the four voices, played by one
// AudioCore exactly as the firmware plays them (steps, base note, voice gain).
struct Event {
  unsigned long ms;
  uint8_t voice;
  const SoundStep *steps;
  uint8_t count;
  uint16_t base;
};

struct Item {
  std::string name;
  std::vector<Event> events;
  uint8_t gain[kAudioVoices];
  Item() { for (uint8_t v = 0; v < kAudioVoices; v++) gain[v] = 255; }
};

static unsigned long durationOf(const SoundStep *steps, uint8_t count)
{
  unsigned long total = 0;
  for (uint8_t k = 0; k < count; k++) total += pgm_read_word(&steps[k].durationMs);
  return total;
}

// Renders an item, followed by 'tailMs' of silence, appending to 'out'.
static void renderItem(const Item &item, unsigned tailMs, HighPass &hp, std::vector<float> &out)
{
  unsigned long total = 0;
  for (size_t e = 0; e < item.events.size(); e++) {
    unsigned long end = item.events[e].ms + durationOf(item.events[e].steps, item.events[e].count);
    if (end > total) total = end;
  }
  total += tailMs;

  AudioCore core;
  for (uint8_t v = 0; v < kAudioVoices; v++) core.setGain(v, item.gain[v]);
  size_t next = 0;
  long samples = (long)(total * (unsigned long)kAudioSampleRate / 1000);
  unsigned long lastMs = (unsigned long)-1;
  for (long n = 0; n < samples; n++) {
    unsigned long ms = (unsigned long)(n * 1000L / kAudioSampleRate);
    if (ms != lastMs) {
      while (next < item.events.size() && item.events[next].ms <= ms) {
        const Event &ev = item.events[next++];
        core.play(ev.voice, ev.steps, ev.count, ms, ev.base);
      }
      core.tick(ms);
      lastMs = ms;
    }
    out.push_back(hp.run(core.renderSample() / 256.0f * g_gain));
  }
}

static void add(Item &item, unsigned long ms, uint8_t voice, const SoundStep *steps, uint8_t count, uint16_t base = 0)
{
  Event e = { ms, voice, steps, count, base };
  item.events.push_back(e);
}

// Two bars of the Groove with a synth preset and a beat, played the way
// Groove.cpp plays them: the two synth lines on voices 0 and 1, the kick on
// voice 2 and the snare on voice 3, a 16th note every 150 ms, with the
// firmware's voice gains.
static void addGroove(Item &item, uint8_t synth, uint8_t beat)
{
  item.gain[0] = item.gain[1] = cfg::kGrooveGainSynth;
  item.gain[2] = cfg::kGrooveGainKick;
  item.gain[3] = cfg::kGrooveGainSnare;
  for (unsigned bar = 0; bar < 2; bar++) {
    for (unsigned step = 0; step < 16; step++) {
      unsigned long ms = (bar * 16 + step) * cfg::kGrooveStepMs;
      for (uint8_t line = 0; line < 2; line++) {
        uint8_t note = grooveNote(synth, line, (uint8_t)step);
        if (note == kGrooveRest) continue;
        uint8_t count;
        const SoundStep *steps = synthSteps(grooveInstrument(synth, line), count);
        add(item, ms, line, steps, count, synthNoteHz(note));
      }
      if (grooveKick(beat) & (1U << step)) add(item, ms, 2, kSoundKick.steps, kSoundKick.count);
      if (grooveSnare(beat) & (1U << step)) add(item, ms, 3, kSoundSnare.steps, kSoundSnare.count);
    }
  }
}

static void buildItems(std::vector<Item> &items)
{
  // Every plain sound of Sounds.cpp.
  for (uint8_t i = 0; i < kAllSoundsCount; i++) {
    Item it;
    it.name = kAllSounds[i]->name;
    add(it, 0, 0, kAllSounds[i]->steps, kAllSounds[i]->count);
    items.push_back(it);
  }
  // The instruments: the demo note (C6), then a run up and down the scale.
  for (uint8_t inst = 0; inst < kSynthInstrumentCount; inst++) {
    uint8_t count;
    const SoundStep *steps = synthSteps(inst, count);
    Item one;
    one.name = std::string("synth_") + synthInstrumentName(inst) + "_note";
    add(one, 0, 0, steps, count, synthNoteHz(5));
    items.push_back(one);

    Item run;
    run.name = std::string("synth_") + synthInstrumentName(inst) + "_run";
    unsigned long t = 0;
    for (int n = 0; n < 15; n++, t += 110) add(run, t, 0, steps, count, synthNoteHz((uint8_t)n));
    for (int n = 13; n >= 0; n--, t += 110) add(run, t, 0, steps, count, synthNoteHz((uint8_t)n));
    items.push_back(run);
  }
  // The Groove: the start state, then each synth preset over the default beat and each beat under the default synth.
  Item d; d.name = "groove_default"; addGroove(d, cfg::kGrooveDefaultSynth, cfg::kGrooveDefaultBeat); items.push_back(d);
  for (uint8_t p = 1; p < cfg::kGroovePresets; p++) {
    Item it; it.name = "groove_synth" + std::string(1, (char)('0' + p));
    addGroove(it, p, cfg::kGrooveDefaultBeat);
    items.push_back(it);
  }
  for (uint8_t b = 1; b < cfg::kGroovePresets; b++) {
    Item it; it.name = "groove_beat" + std::string(1, (char)('0' + b));
    addGroove(it, cfg::kGrooveDefaultSynth, b);
    items.push_back(it);
  }
}

static bool writeWav(const std::string &path, const std::vector<float> &samples)
{
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) return false;
  uint32_t dataBytes = (uint32_t)samples.size() * 2;
  uint32_t rate = kAudioSampleRate;
  uint32_t byteRate = rate * 2;
  uint8_t h[44];
  memcpy(h, "RIFF", 4);
  uint32_t riff = 36 + dataBytes;
  memcpy(h + 4, &riff, 4);
  memcpy(h + 8, "WAVEfmt ", 8);
  uint32_t fmtLen = 16; memcpy(h + 16, &fmtLen, 4);
  uint16_t pcm = 1, ch = 1, align = 2, bits = 16;
  memcpy(h + 20, &pcm, 2); memcpy(h + 22, &ch, 2);
  memcpy(h + 24, &rate, 4); memcpy(h + 28, &byteRate, 4);
  memcpy(h + 32, &align, 2); memcpy(h + 34, &bits, 2);
  memcpy(h + 36, "data", 4); memcpy(h + 40, &dataBytes, 4);
  fwrite(h, 1, 44, f);   // assumes a little-endian host, true for x86 and ARM
  for (size_t i = 0; i < samples.size(); i++) {
    float v = samples[i];
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    int16_t s = (int16_t)lrintf(v * 32767);
    fwrite(&s, 2, 1, f);
  }
  fclose(f);
  return true;
}

int main(int argc, char **argv)
{
  std::string dir = "build/sounds";
  float hpHz = 0;
  bool list = false;
  std::vector<std::string> names;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--out") && i + 1 < argc) dir = argv[++i];
    else if (!strcmp(argv[i], "--hp") && i + 1 < argc) hpHz = (float)atof(argv[++i]);
    else if (!strcmp(argv[i], "--list")) list = true;
    else names.push_back(argv[i]);
  }
  if (hpHz > 0) g_gain = 1.0f;   // the high-pass overshoots on square waves, keep the preview from clipping
  std::vector<Item> items;
  buildItems(items);
  if (list) {
    for (size_t i = 0; i < items.size(); i++) printf("%s\n", items[i].name.c_str());
    return 0;
  }

  std::vector<float> all;
  int rendered = 0;
  for (size_t i = 0; i < items.size(); i++) {
    const Item &item = items[i];
    if (!names.empty()) {
      bool wanted = false;
      for (size_t k = 0; k < names.size(); k++) if (names[k] == item.name) wanted = true;
      if (!wanted) continue;
    }
    HighPass hp;
    if (hpHz > 0) hp.set(hpHz, kAudioSampleRate);
    std::vector<float> one;
    renderItem(item, 120, hp, one);
    float peak = 0;
    for (size_t n = 0; n < one.size(); n++) if (fabsf(one[n]) > peak) peak = fabsf(one[n]);
    // The preview gain is generous, so overlapping voices can exceed full scale. The firmware's own
    // mix is already limited to the PWM range by AudioCore (that clipping is part of what is rendered
    // here), so scale such a file down instead of letting the WAV clip a second time.
    float scale = 1.0f;
    if (peak > 0.98f) {
      scale = 0.98f / peak;
      for (size_t n = 0; n < one.size(); n++) one[n] *= scale;
    }
    std::string path = dir + "/" + item.name + ".wav";
    if (!writeWav(path, one)) { fprintf(stderr, "cannot write %s (does the directory exist?)\n", path.c_str()); return 1; }
    printf("%-26s %5.0f ms  peak %.2f", item.name.c_str(), one.size() * 1000.0 / kAudioSampleRate, peak);
    if (scale < 1.0f) printf(" (scaled by %.2f)", scale);
    printf("  -> %s\n", path.c_str());
    all.insert(all.end(), one.begin(), one.end());
    all.insert(all.end(), (size_t)(kAudioSampleRate * 0.3), 0.0f);
    rendered++;
  }
  if (rendered == 0) { fprintf(stderr, "no sound matches\n"); return 1; }
  if (names.empty()) {
    std::string path = dir + "/all.wav";
    writeWav(path, all);
    printf("all sounds in a row -> %s\n", path.c_str());
  }
  return 0;
}
