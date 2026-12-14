// DSP-only tests for the Trunk Rattler engine (no JUCE needed).
//   g++ -O2 -std=c++17 -I Source tests/dsp_test.cpp -o dsp_test && ./dsp_test out
// Writes a WAV per preset into the output folder and checks safety, loudness and rattle behaviour.
#include "dsp/RattleEngine.h"
#include "Presets.h"
#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("[%s] %s\n", ok ? " OK " : "FAIL", what.c_str());
    if (! ok) ++failures;
}

static trk::Params presetParams (const FactoryPreset& p)
{
    float woof = 60, rattle = 50, buzz = 35, clip = 40, flex = 60, dist = 30, size = 50, mix = 100, width = 100, out = 0;
    for (auto& [id, v] : p.values)
    {
        const std::string s (id);
        if (s == "woof") woof = v; else if (s == "rattle") rattle = v; else if (s == "buzz") buzz = v;
        else if (s == "clip") clip = v; else if (s == "flex") flex = v; else if (s == "distance") dist = v;
        else if (s == "trunk_size") size = v; else if (s == "mix") mix = v; else if (s == "width") width = v;
        else if (s == "output") out = v;
        else { std::printf ("  unknown id %s\n", id); ++failures; }
    }
    trk::Params r;
    r.woof = woof / 100; r.rattle = rattle / 100; r.buzz = buzz / 100; r.clip = clip / 100; r.flex = flex / 100;
    r.distance = dist / 100; r.size = size / 100; r.mix = mix / 100; r.width = width / 100; r.outputDb = out;
    return r;
}

// a small "track": 808-style kick + sub bass line + hats + a mid pad, 4 bars at 90 BPM
static void makeTrack (std::vector<float>& L, std::vector<float>& R, float sr, float seconds, float level)
{
    const int n = (int) (sr * seconds);
    L.assign ((size_t) n, 0); R.assign ((size_t) n, 0);
    const float beat = 60.0f / 90.0f;
    const float notes[4] = { 43.65f, 43.65f, 38.89f, 49.0f };  // F1 F1 Eb1 G1
    trk::Rng rng;
    double ph = 0, padPh = 0;
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / sr;
        const float inBeat = std::fmod (t, beat);
        const int bar = (int) (t / (4 * beat)) % 4;
        // kick with pitch drop
        const float kf = 45.0f + 120.0f * std::exp (-inBeat * 30.0f);
        ph += 2.0 * trk::kPi * kf / sr;
        const float kick = std::sin ((float) ph) * std::exp (-inBeat * 4.5f);
        // sustained sub line
        const float sub = 0.5f * std::sin (2.0f * trk::kPi * notes[bar] * t) * (inBeat > 0.02f ? 1.0f : inBeat / 0.02f);
        // hats on 8ths
        const float e = std::fmod (t, beat * 0.5f);
        const float hat = 0.12f * rng.next() * std::exp (-e * 60.0f);
        // pad
        padPh += 2.0 * trk::kPi * 220.0 / sr;
        const float pad = 0.08f * (std::sin ((float) padPh) + 0.6f * std::sin ((float) padPh * 1.26f) + 0.5f * std::sin ((float) padPh * 1.5f));
        const float m = (0.55f * kick + 0.35f * sub + pad) * level;
        L[(size_t) i] = m + hat * level * 0.9f;
        R[(size_t) i] = m + hat * level * 1.1f - 0.02f * pad;
    }
}

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) L.size(), data = n * 4;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + data); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (data);
    for (uint32_t i = 0; i < n; ++i)
    {
        const int16_t a = (int16_t) std::lround (std::max (-1.0f, std::min (1.0f, L[i])) * 32767.0f);
        const int16_t b = (int16_t) std::lround (std::max (-1.0f, std::min (1.0f, R[i])) * 32767.0f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

static float rms (const std::vector<float>& x, size_t from = 0)
{
    double s = 0; for (size_t i = from; i < x.size(); ++i) s += (double) x[i] * x[i];
    return (float) std::sqrt (s / (double) std::max<size_t> (1, x.size() - from));
}

static float db (float g) { return 20.0f * std::log10 (std::max (1.0e-9f, g)); }

// RMS of the band above ~2 kHz minus the dry signal's (rough "rattle energy" measure)
static std::vector<float> highBand (const std::vector<float>& x, float sr)
{
    trk::Svf hp; hp.set (900.0f, 0.7f, sr);
    std::vector<float> y (x.size());
    for (size_t i = 0; i < x.size(); ++i) { hp.tick (x[i]); y[i] = hp.hp; }
    return y;
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : ".";
    const float sr = 48000.0f;
    std::vector<float> dl, dr;
    makeTrack (dl, dr, sr, 10.0f, 0.7f);
    const float dryRms = rms (dl);
    std::printf ("dry track RMS %.1f dBFS\n", db (dryRms));

    const auto& presets = factoryPresets();
    check (presets.size() == 10, "10 factory presets");

    for (size_t p = 0; p < presets.size(); ++p)
    {
        trk::RattleEngine eng;
        eng.prepare (sr, 512);
        eng.setParams (presetParams (presets[p]));
        auto L = dl, R = dr;
        for (size_t i = 0; i < L.size(); i += 512)
        {
            const int n = (int) std::min<size_t> (512, L.size() - i);
            eng.process (L.data() + i, R.data() + i, n);
        }
        float pk = 0; bool finite = true;
        for (size_t i = 0; i < L.size(); ++i) { pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i]))); finite &= std::isfinite (L[i]) && std::isfinite (R[i]); }
        const float level = db (rms (L, (size_t) sr)) - db (dryRms);
        char buf[200];
        std::snprintf (buf, sizeof buf, "%-20s peak %.3f  level %+5.1f dB vs dry", presets[p].name, pk, level);
        check (finite && pk <= 0.981f && level > -5.0f && level < 5.0f, buf);
        std::string fn = presets[p].name; for (auto& c : fn) if (c == ' ' || c == '-' || c == '\'') c = '_';
        writeWav (out + "/" + std::to_string (p + 1) + "_" + fn + ".wav", L, R, (int) sr);
    }

    // rattle follows the bass: high-band energy right after a kick must be well above the energy just before the next one
    {
        trk::RattleEngine eng; eng.prepare (sr, 512);
        trk::Params pr; pr.woof = 0.7f; pr.rattle = 0.8f; pr.buzz = 0.7f; pr.flex = 0.9f; pr.distance = 0.2f;
        eng.setParams (pr);
        std::vector<float> kl ((size_t) (sr * 4), 0.0f);
        const float beat = 60.0f / 90.0f;
        double ph = 0;
        for (size_t i = 0; i < kl.size(); ++i)
        {
            const float t = (float) i / sr, inBeat = std::fmod (t, beat);
            ph += 2.0 * trk::kPi * (45.0f + 60.0f * std::exp (-inBeat * 30.0f)) / sr;
            kl[i] = 0.6f * (float) std::sin (ph) * std::exp (-inBeat * 6.0f);
        }
        auto kr = kl;
        eng.process (kl.data(), kr.data(), (int) kl.size());
        const auto hb = highBand (kl, sr);
        double on = 0, off = 0; int non = 0, noff = 0;
        for (size_t i = (size_t) sr; i < hb.size(); ++i)
        {
            const float inBeat = std::fmod ((float) i / sr, beat);
            if (inBeat < 0.15f) { on += hb[i] * hb[i]; ++non; }
            else if (inBeat > 0.55f) { off += hb[i] * hb[i]; ++noff; }
        }
        const float ratio = db ((float) std::sqrt (on / non)) - db ((float) std::sqrt (off / noff + 1e-20));
        char buf[120]; std::snprintf (buf, sizeof buf, "rattle pulses with the kick (on/off high-band ratio %.1f dB)", ratio);
        check (ratio > 12.0f, buf);
    }

    // no hiss: with a bass-only input, the plug-in must not inject noticeable energy above 5 kHz
    // (from outside a car the body soaks up the top end)
    {
        bool ok = true; float worst = -200;
        for (auto& pr : presets)
        {
            trk::RattleEngine eng; eng.prepare (sr, 512); eng.setParams (presetParams (pr));
            std::vector<float> l ((size_t) (sr * 5)); double ph = 0;
            for (size_t i = 0; i < l.size(); ++i)
            {
                const double t = i / sr, ib = std::fmod (t, 0.6667);
                ph += 2.0 * trk::kPi * (45 + 110 * std::exp (-ib * 30)) / sr;
                l[i] = (float) (0.55 * std::sin (ph) * std::exp (-ib * 3) + 0.3 * std::sin (2.0 * trk::kPi * 43.65 * t));
            }
            auto r = l;
            for (size_t i = 0; i < l.size(); i += 512) eng.process (l.data() + i, r.data() + i, (int) std::min<size_t> (512, l.size() - i));
            trk::Svf a, b; a.set (5000.0f, 0.7071f, sr); b.set (5000.0f, 0.7071f, sr);
            double hf = 0, tot = 0;
            for (size_t i = (size_t) sr; i < l.size(); ++i) { a.tick (l[i]); b.tick (a.hp); hf += (double) b.hp * b.hp; tot += (double) l[i] * l[i]; }
            const float rel = 10.0f * std::log10 ((float) (hf / tot) + 1e-20f);
            worst = std::max (worst, rel);
            if (rel > -50.0f) { ok = false; std::printf ("  %s: %.1f dB above 5 kHz\n", pr.name, rel); }
        }
        char buf[120]; std::snprintf (buf, sizeof buf, "no injected hiss above 5 kHz on bass-only input (worst preset %.1f dB)", worst);
        check (ok, buf);
    }

    // silence in, silence out (no self-oscillation or noise floor from the rattle bank)
    {
        trk::RattleEngine eng; eng.prepare (sr, 512);
        trk::Params pr; pr.woof = 1; pr.rattle = 1; pr.buzz = 1; pr.clip = 1; pr.flex = 1;
        eng.setParams (pr);
        std::vector<float> z ((size_t) sr, 0.0f), z2 = z;
        eng.process (z.data(), z2.data(), (int) z.size());
        float pk = 0; for (float v : z) pk = std::max (pk, std::abs (v));
        check (pk < 1.0e-4f, "silence stays silent at full settings");
    }

    // a hot, full-scale input with everything maxed never exceeds the ceiling
    {
        trk::RattleEngine eng; eng.prepare (44100.0, 256);
        trk::Params pr; pr.woof = 1; pr.rattle = 1; pr.buzz = 1; pr.clip = 1; pr.flex = 1; pr.outputDb = 12; pr.width = 2;
        eng.setParams (pr);
        std::vector<float> l, r; makeTrack (l, r, 44100.0f, 4.0f, 1.4f);
        float pk = 0;
        for (size_t i = 0; i < l.size(); i += 256)
        {
            const int n = (int) std::min<size_t> (256, l.size() - i);
            eng.process (l.data() + i, r.data() + i, n);
        }
        for (size_t i = 0; i < l.size(); ++i) pk = std::max (pk, std::max (std::abs (l[i]), std::abs (r[i])));
        char buf[100]; std::snprintf (buf, sizeof buf, "+12 dB trim, everything maxed, hot input: peak %.3f <= 0.98", pk);
        check (pk <= 0.981f, buf);
    }

    std::printf ("\n%s (%d failure%s)\n", failures ? "FAILED" : "ALL PASSED", failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
