// Renders the firmware's sounds to WAV files with the real AudioCore code, so
// they can be auditioned on a computer (for example with "afplay").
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

// Renders one sound, followed by 'tailMs' of silence, appending to 'out'.
static void renderSound(const SoundRef &s, unsigned tailMs, HighPass &hp, std::vector<float> &out)
{
  unsigned long total = tailMs;
  for (uint8_t k = 0; k < s.count; k++) total += pgm_read_word(&s.steps[k].durationMs);
  AudioCore core;
  core.play(0, s.steps, s.count, 0);
  long samples = (long)(total * (unsigned long)kAudioSampleRate / 1000);
  unsigned long lastMs = 0;
  for (long n = 0; n < samples; n++) {
    unsigned long ms = (unsigned long)(n * 1000L / kAudioSampleRate);
    if (ms != lastMs) { core.tick(ms); lastMs = ms; }
    out.push_back(hp.run(core.renderSample() / 256.0f * g_gain));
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
  if (list) {
    for (uint8_t i = 0; i < kAllSoundsCount; i++) printf("%s\n", kAllSounds[i]->name);
    return 0;
  }

  std::vector<float> all;
  int rendered = 0;
  for (uint8_t i = 0; i < kAllSoundsCount; i++) {
    const SoundRef &s = *kAllSounds[i];
    if (!names.empty()) {
      bool wanted = false;
      for (size_t k = 0; k < names.size(); k++) if (names[k] == s.name) wanted = true;
      if (!wanted) continue;
    }
    HighPass hp;
    if (hpHz > 0) hp.set(hpHz, kAudioSampleRate);
    std::vector<float> one;
    renderSound(s, 120, hp, one);
    float peak = 0;
    for (size_t n = 0; n < one.size(); n++) if (fabsf(one[n]) > peak) peak = fabsf(one[n]);
    std::string path = dir + "/" + s.name + ".wav";
    if (!writeWav(path, one)) { fprintf(stderr, "cannot write %s (does the directory exist?)\n", path.c_str()); return 1; }
    printf("%-26s %5.0f ms  peak %.2f  -> %s\n", s.name, one.size() * 1000.0 / kAudioSampleRate, peak, path.c_str());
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
