#pragma once
// Trunk Rattler DSP engine. Header-only, no JUCE dependency (so it can be tested on its own).
//
// Signal flow (per the concept brief):
//   INPUT -> SUB PRESSURE (mono sub band, box resonance, boost, saturation)
//         -> AMP (pumping compressor, drive, asymmetric clipping, blown-cone rub)
//         -> TRUNK RATTLE (low-frequency envelope / excursion gate exciting resonator banks)
//         -> CABIN VIBRATION (metallic sympathetic buzz, trim and plate modes)
//         -> DISTANCE (car-body transmission, ground reflection, narrowing)
//         -> OUTPUT MIXER (dry/wet, stereo width, trim) -> SAFETY (subsonic filter, look-ahead limiter, clamp)
//
// The key idea: every rattle source is driven by the *bass excursion itself*, so panels slap and plates
// chatter in time with each cycle of the subwoofer instead of sounding like a static noise layer.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace trk
{
constexpr float kPi = 3.14159265358979f;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float clamp01 (float x) { return std::min (1.0f, std::max (0.0f, x)); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

struct Params
{
    float woof = 0.6f;      // 0..1 sub intensity
    float rattle = 0.5f;    // 0..1 panel / loose-object rattle
    float buzz = 0.35f;     // 0..1 metallic buzz (plate, grille)
    float clip = 0.4f;      // 0..1 amp overload / speaker breakup
    float flex = 0.6f;      // 0..1 how much the rattles follow each bass cycle
    float distance = 0.3f;  // 0..1 close-up -> far away
    float size = 0.5f;      // 0..1 compact trunk -> big sedan trunk
    float mix = 1.0f;       // 0..1 dry/wet
    float width = 1.0f;     // 0..2 stereo image
    float outputDb = 0.0f;  // output trim
};

// ------------------------------------------------------------------ building blocks
struct Svf   // Zavalishin TPT state-variable filter
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;
    void set (float f, float q, float sr)
    {
        f = std::min (f, sr * 0.45f);
        g = std::tan (kPi * f / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    float tick (float x)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
        return v1;
    }
    void reset() { ic1 = ic2 = lp = bp = hp = 0; }
};

struct Biquad   // RBJ, transposed direct form II
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void peak (float f, float q, float db, float sr)
    {
        const float A = std::pow (10.0f, db / 40.0f), w = 2.0f * kPi * std::min (f, sr * 0.45f) / sr;
        const float al = std::sin (w) / (2.0f * q), c = std::cos (w), a0 = 1.0f + al / A;
        b0 = (1.0f + al * A) / a0; b1 = -2.0f * c / a0; b2 = (1.0f - al * A) / a0;
        a1 = -2.0f * c / a0; a2 = (1.0f - al / A) / a0;
    }
    void highpass (float f, float q, float sr)
    {
        const float w = 2.0f * kPi * f / sr, al = std::sin (w) / (2.0f * q), c = std::cos (w), a0 = 1.0f + al;
        b0 = (1.0f + c) * 0.5f / a0; b1 = -(1.0f + c) / a0; b2 = b0; a1 = -2.0f * c / a0; a2 = (1.0f - al) / a0;
    }
    float tick (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float next()   // -1..1
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (int32_t) s * (1.0f / 2147483648.0f);
    }
};

struct Smooth
{
    float v = 0, c = 0.001f;
    void setTime (float ms, float sr) { c = 1.0f - std::exp (-1.0f / (0.001f * ms * sr)); }
    float tick (float target) { v += (target - v) * c; return v; }
};

// A bank of resonant modes driven by one excitation signal.
template <int N>
struct ModeBank
{
    std::array<Svf, N> f;
    std::array<float, N> base {}, q {}, amp {};
    void configure (const float* freqs, const float* qs, const float* amps)
    {
        for (int i = 0; i < N; ++i) { base[(size_t) i] = freqs[i]; q[(size_t) i] = qs[i]; amp[(size_t) i] = amps[i]; }
    }
    void retune (float scale, float sr)
    {
        for (int i = 0; i < N; ++i) f[(size_t) i].set (base[(size_t) i] * scale, q[(size_t) i], sr);
    }
    float tick (float x)
    {
        float y = 0;
        for (int i = 0; i < N; ++i) y += amp[(size_t) i] * f[(size_t) i].tick (x);
        return y;
    }
    void reset() { for (auto& s : f) s.reset(); }
};

// ------------------------------------------------------------------ the engine
class RattleEngine
{
public:
    static constexpr int kBlock = 32;          // coefficient update interval (samples)
    static constexpr float kLookaheadMs = 1.5f;
    static constexpr float kCeiling = 0.891f;  // -1 dBFS

    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = (float) sampleRate;
        for (auto* s : { &sWoof, &sRattle, &sBuzz, &sClip, &sFlex, &sDist, &sSize, &sMix, &sWidth, &sOut })
            s->setTime (25.0f, sr);
        lookahead = std::max (1, (int) std::lround (kLookaheadMs * 0.001f * sr));
        for (auto& d : la) d.assign ((size_t) lookahead + 1, 0.0f);
        groundBuf[0].assign ((size_t) (0.02f * sr) + 4, 0.0f);
        groundBuf[1].assign (groundBuf[0].size(), 0.0f);
        rngL.s = 0x12345u; rngR.s = 0xBEEF1u; rngC.s = 0xCAFEu;
        reset();
        primed = false;
    }

    int latencySamples() const { return lookahead; }

    void reset()
    {
        for (auto* f : { &subLp1, &subLp2, &grill, &slapLp, &buzzBp1, &buzzBp2, &rubHp })
            f->reset();
        for (int c = 0; c < 2; ++c)
        {
            panel[c].reset(); plateLo[c].reset(); plateHi[c].reset(); trim[c].reset();
            bodyLp1[c].reset(); bodyLp2[c].reset(); rattleLp[c].reset(); rattleLp2[c].reset(); exLp[c].reset(); exLp2[c].reset(); dcHp[c].reset();
            std::fill (la[c].begin(), la[c].end(), 0.0f);
            std::fill (groundBuf[c].begin(), groundBuf[c].end(), 0.0f);
            boxPeak[c].reset(); infra[c].reset(); subHp[c].reset();
        }
        subEnv = gateEnv = compEnv = 0; limGain = 1; limHold = 1; holdCount = 0; laPos = 0; gWrite = 0;
        prevGate = 0; flicker = 1; flickerCount = 0; counter = 0;
    }

    void setParams (const Params& p) { target = p; if (! primed) { snapSmoothers(); primed = true; } }

    // Process in place. r may be nullptr (mono).
    void process (float* l, float* r, int n)
    {
        float inPk = 0, outPk = 0, grMin = 1, subPk = 0, gatePk = 0, platePk = 0;
        for (int i = 0; i < n; ++i)
        {
            if ((counter++ % kBlock) == 0) updateCoefficients();

            const float woof = sWoof.tick (target.woof), rat = sRattle.tick (target.rattle), buz = sBuzz.tick (target.buzz);
            const float clp = sClip.tick (target.clip), flx = sFlex.tick (target.flex), dist = sDist.tick (target.distance);
            sSize.tick (target.size);
            const float mix = sMix.tick (target.mix), width = sWidth.tick (target.width), outG = dbToGain (sOut.tick (target.outputDb));

            const float xl = l[i], xr = r ? r[i] : xl;
            inPk = std::max (inPk, std::max (std::abs (xl), std::abs (xr)));
            const float mono = 0.5f * (xl + xr);

            // ---------------- SUB PRESSURE: mono sub band, enclosure resonance, boost, saturation
            subLp1.tick (mono); subLp2.tick (subLp1.lp);
            float sub = subLp2.lp;
            sub = infra[0].tick (sub);                 // keep infrasonic energy out
            sub = boxPeak[0].tick (sub);               // trunk / port resonance
            const float subGain = dbToGain (woof * 15.0f);
            float subDriven = sub * subGain;
            const float satK = 1.0f + 2.5f * woof;
            subDriven = std::tanh (subDriven * satK) / satK * (1.0f + 0.35f * woof);   // pressure, adds harmonics

            // ---------------- AMP: music + sub into a pumping compressor and an overdriven amp
            float al = xl * musicLevel + subDriven, ar = xr * musicLevel + subDriven;
            const float det = std::max (std::abs (al), std::abs (ar));
            compEnv += (det - compEnv) * (det > compEnv ? compAtk : compRel);
            const float thr = lerp (0.7f, 0.25f, clp);
            const float comp = compEnv > thr ? std::pow (thr / compEnv, 0.6f) : 1.0f;    // ~2.5:1, audible pump
            const float drive = dbToGain (clp * 22.0f);
            const float bias = 0.18f * clp;
            auto amp = [&] (float x)
            {
                float y = x * comp * drive;
                y = std::tanh (y + bias) - std::tanh (bias);              // asymmetric amp clipping
                y = std::max (-0.95f, std::min (0.95f, y * 1.15f));       // rail clipping
                return y;
            };
            al = amp (al); ar = amp (ar);
            // blown cone: when excursion nears the limit the voice coil rubs
            const float exc = std::max (std::abs (al), std::abs (ar));
            const float rubAmt = std::max (0.0f, exc - lerp (0.9f, 0.45f, clp)) * clp * 1.6f;
            rubHp.tick (rngC.next());
            const float rub = rubHp.bp * rubAmt * 0.8f;               // voice-coil rub: a gritty midrange buzz
            const float makeup = dbToGain (-clp * 4.0f) / (1.0f + 0.04f * (drive - 1.0f));
            al = (al + rub) * makeup; ar = (ar + rub * 0.9f) * makeup;

            // ---------------- TRUNK RATTLE: bass excursion -> gate -> resonator banks
            const float subN = subDriven;                                   // the panel displacement
            const float a = std::abs (subN);
            subEnv += (a - subEnv) * (a > subEnv ? envAtk : envRel);
            subPk = std::max (subPk, subEnv);
            // FLEX blends a static envelope-driven rattle with per-cycle chatter on every excursion peak
            const float drv = lerp (subEnv * 1.15f, a * 1.45f, flx);
            const float gthr = lerp (0.30f, 0.035f, rat);
            const float gate = std::max (0.0f, drv - gthr) / (1.0f - gthr + 1.0e-3f);
            gateEnv += (gate - gateEnv) * (gate > gateEnv ? 0.05f : 0.0015f);
            gatePk = std::max (gatePk, gate);
            slapLp.tick (std::max (0.0f, gate - prevGate) * 6.0f);          // impact when a panel lifts off (softened)
            const float slap = slapLp.lp * 1.6f;
            prevGate = gate;
            if (--flickerCount <= 0) { flicker = 0.35f + 0.65f * std::abs (rngC.next()); flickerCount = 40 + (int) (std::abs (rngC.next()) * 160.0f); }

            const float g2 = gate * gate;
            // excitation noise is band-limited: loose parts thud and clatter, they do not hiss
            exLp[0].tick (rngL.next()); exLp2[0].tick (exLp[0].lp);
            exLp[1].tick (rngR.next()); exLp2[1].tick (exLp[1].lp);
            const float nL = exLp2[0].lp * 2.2f, nR = exLp2[1].lp * 2.2f;
            // panels: sympathetic boom (driven by the sub itself, opened by the gate)
            const float boomIn = subN * std::min (1.0f, gateEnv * 2.0f + 0.15f * rat);
            const float pnL = panel[0].tick (boomIn + 0.3f * slap * nL);
            const float pnR = panel[1].tick (boomIn + 0.3f * slap * nR);
            // interior trim: noisy chatter
            const float trL = trim[0].tick (g2 * nL * flicker + slap * 0.4f);
            const float trR = trim[1].tick (g2 * nR * flicker + slap * 0.4f);
            // license plate: low flap + bright metallic ring, struck by the slaps
            const float plateEx = slap * (0.6f + 0.4f * nL) + g2 * 0.25f * nR;
            const float plL = plateLo[0].tick (plateEx) + plateHi[0].tick (plateEx);
            const float plR = plateLo[1].tick (plateEx * 0.9f) + plateHi[1].tick (plateEx * 1.1f);
            platePk = std::max (platePk, std::abs (plateEx));
            // fine mechanical chatter: grille / speaker buzz in the highs
            const float fine = grill.tick (nL * std::pow (gate, 1.5f) * flicker);

            // ---------------- CABIN VIBRATION: metallic sympathetic buzz tracking the bass
            const float sq = std::tanh (subN * 18.0f);                   // buzzing contact follows the cone
            buzzBp1.tick (sq * subEnv);
            const float buzzSig = buzzBp2.tick (buzzBp1.bp);

            const float rattleL = rat * (pnL * 0.55f + trL * 0.22f) + buz * (plL * 0.10f + buzzSig * 0.9f) + (0.5f * rat + 0.5f * buz) * fine * 0.06f;
            const float rattleR = rat * (pnR * 0.55f + trR * 0.22f) + buz * (plR * 0.10f + buzzSig * 0.8f) + (0.5f * rat + 0.5f * buz) * fine * 0.05f;

            // ---------------- DISTANCE: the car body filters the stereo; rattles are on the outside
            bodyLp1[0].tick (al); bodyLp2[0].tick (bodyLp1[0].lp);
            bodyLp1[1].tick (ar); bodyLp2[1].tick (bodyLp1[1].lp);
            const float ml = bodyLp2[0].lp, mr = bodyLp2[1].lp;
            rattleLp[0].tick (rattleL); rattleLp2[0].tick (rattleLp[0].lp);
            rattleLp[1].tick (rattleR); rattleLp2[1].tick (rattleLp[1].lp);
            float wl = ml + rattleLp2[0].lp * rattleTrim, wr = mr + rattleLp2[1].lp * rattleTrim;
            // ground reflection
            {
                const size_t sz = groundBuf[0].size();
                groundBuf[0][(size_t) gWrite] = wl; groundBuf[1][(size_t) gWrite] = wr;
                const int dly = (int) (lerp (0.0008f, 0.009f, dist) * sr);
                const int rd = (gWrite - dly + (int) sz) % (int) sz;
                const float gg = 0.4f * dist;
                wl += gg * groundBuf[1][(size_t) rd]; wr += gg * groundBuf[0][(size_t) rd];
                gWrite = (gWrite + 1) % (int) sz;
            }
            // the sub is omnidirectional: at a distance the image collapses toward mono
            const float effW = width * (1.0f - 0.7f * dist);
            {
                const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * effW;
                wl = m + s; wr = m - s;
            }
            const float comp2 = wetComp;
            wl *= comp2; wr *= comp2;

            // ---------------- OUTPUT MIXER
            float yl = xl * (1.0f - mix) + wl * mix;
            float yr = xr * (1.0f - mix) + wr * mix;
            yl = dcHp[0].tick (yl) * outG;
            yr = dcHp[1].tick (yr) * outG;

            // ---------------- SAFETY: look-ahead peak limiter with a hard ceiling
            la[0][(size_t) laPos] = yl; la[1][(size_t) laPos] = yr;
            const float pk = std::max (std::abs (yl), std::abs (yr));
            const float want = pk > kCeiling ? kCeiling / pk : 1.0f;
            if (want <= limHold) { limHold = want; holdCount = lookahead; }   // hold the lowest gain for the look-ahead window
            else if (holdCount > 0) --holdCount;
            else limHold = want;
            // attack fast toward the held target, release smoothly
            limGain += (limHold - limGain) * (limHold < limGain ? limAtk : limRel);
            const int rdPos = (laPos + 1) % (lookahead + 1);
            laPos = rdPos;
            float ol = la[0][(size_t) rdPos] * limGain, orr = la[1][(size_t) rdPos] * limGain;
            ol = std::max (-0.98f, std::min (0.98f, ol));
            orr = std::max (-0.98f, std::min (0.98f, orr));
            if (! std::isfinite (ol) || ! std::isfinite (orr)) { ol = orr = 0; reset(); }
            grMin = std::min (grMin, limGain);
            outPk = std::max (outPk, std::max (std::abs (ol), std::abs (orr)));

            l[i] = ol;
            if (r) r[i] = orr;
        }
        meters.inPeak = inPk; meters.outPeak = outPk; meters.gainReduction = grMin;
        meters.sub = subPk; meters.rattle = gatePk; meters.plate = std::min (1.0f, platePk * 5.0f);
    }

    struct Meters { float inPeak = 0, outPeak = 0, gainReduction = 1, sub = 0, rattle = 0, plate = 0; } meters;

private:
    void snapSmoothers()
    {
        sWoof.v = target.woof; sRattle.v = target.rattle; sBuzz.v = target.buzz; sClip.v = target.clip;
        sFlex.v = target.flex; sDist.v = target.distance; sSize.v = target.size; sMix.v = target.mix;
        sWidth.v = target.width; sOut.v = target.outputDb;
        updateCoefficients();
    }

    void updateCoefficients()
    {
        const float size = sSize.v, dist = sDist.v, flex = sFlex.v, woof = sWoof.v, clip = sClip.v;
        // bigger trunk: lower crossover, lower box resonance, lower panel modes
        const float xover = lerp (125.0f, 80.0f, size);
        subLp1.set (xover, 0.7071f, sr); subLp2.set (xover, 0.7071f, sr);
        const float boxF = lerp (70.0f, 45.0f, size);
        boxPeak[0].peak (boxF, 1.4f, 3.0f + 6.0f * woof, sr);
        infra[0].highpass (lerp (30.0f, 24.0f, size), 0.8f, sr);

        // rattle modes stiffen (rise) slightly as the bass pushes harder (FLEX)
        const float push = 1.0f + 0.10f * flex * std::min (1.0f, subEnv * 1.5f);
        const float sc = lerp (1.25f, 0.85f, size) * push;
        if (! banksConfigured) configureBanks();
        for (int c = 0; c < 2; ++c)
        {
            const float det = c == 0 ? 1.0f : 1.031f;   // left and right panels are never quite identical
            panel[c].retune (sc * det, sr);
            trim[c].retune (sc * det, sr);
            plateLo[c].retune (push * det * lerp (1.08f, 0.94f, size), sr);
            plateHi[c].retune (push * (c == 0 ? 1.0f : 1.017f), sr);
            // standing outside the car: glass, doors and trunk lid soak up the top end
            const float bodyF = lerp (4200.0f, 600.0f, std::pow (dist, 0.7f));
            bodyLp1[c].set (bodyF, 0.62f, sr); bodyLp2[c].set (bodyF * 1.15f, 0.62f, sr);
            const float ratF = lerp (3800.0f, 1700.0f, dist);
            rattleLp[c].set (ratF, 0.6f, sr); rattleLp2[c].set (ratF * 1.1f, 0.6f, sr);
            exLp[c].set (lerp (1400.0f, 900.0f, size), 0.6f, sr); exLp2[c].set (lerp (1600.0f, 1000.0f, size), 0.6f, sr);
            dcHp[c].highpass (18.0f, 0.7071f, sr);
        }
        grill.set (lerp (2100.0f, 1500.0f, size), 1.8f, sr);
        buzzBp1.set (lerp (1100.0f, 800.0f, size), 2.5f, sr);
        buzzBp2.set (lerp (1500.0f, 1150.0f, size), 3.0f, sr);
        rubHp.set (750.0f, 0.9f, sr);
        slapLp.set (1200.0f, 0.6f, sr);

        envAtk = 1.0f - std::exp (-1.0f / (0.002f * sr));
        envRel = 1.0f - std::exp (-1.0f / (lerp (0.25f, 0.045f, flex) * sr));
        compAtk = 1.0f - std::exp (-1.0f / (0.004f * sr));
        compRel = 1.0f - std::exp (-1.0f / (lerp (0.18f, 0.09f, clip) * sr));
        limAtk = 1.0f - std::exp (-1.0f / (0.0004f * sr));
        limRel = 1.0f - std::exp (-1.0f / (0.08f * sr));

        // outside the car the music is a little quieter than the bass; far away, more so
        musicLevel = lerp (0.85f, 0.55f, dist);
        rattleTrim = lerp (1.0f, 0.75f, dist);
        // static loudness compensation so turning WOOF / CLIP up does not just make it louder
        wetComp = dbToGain (-7.5f + clip * 3.0f - (woof * 6.0f + sRattle.v * 2.5f + sBuzz.v * 1.0f) + 2.0f * dist);
    }

    void configureBanks()
    {
        // 45-70 Hz: trunk panels and large body cavities
        const float pf[3] = { 48.0f, 57.0f, 67.0f }, pq[3] = { 5.0f, 6.0f, 7.0f }, pa[3] = { 0.20f, 0.16f, 0.13f };
        // 150-250 Hz (+ some smaller, higher trim pieces): interior plastic trim
        const float tf[6] = { 158.0f, 187.0f, 214.0f, 246.0f, 430.0f, 690.0f }, tq[6] = { 12, 14, 13, 15, 18, 22 },
                    ta[6] = { 0.30f, 0.26f, 0.24f, 0.20f, 0.12f, 0.08f };
        // 80-120 Hz: license plate flapping on its bolts
        const float lf[3] = { 86.0f, 103.0f, 119.0f }, lq[3] = { 16, 18, 20 }, la_[3] = { 0.22f, 0.18f, 0.15f };
        // metallic plate modes (inharmonic, like a thin stamped sheet) - the buzzing license plate
        const float hf[6] = { 520.0f, 826.0f, 1113.0f, 1377.0f, 1871.0f, 2493.0f }, hq[6] = { 40, 45, 50, 50, 55, 55 },
                    ha[6] = { 0.055f, 0.045f, 0.034f, 0.024f, 0.014f, 0.008f };
        for (int c = 0; c < 2; ++c)
        {
            panel[c].configure (pf, pq, pa);
            trim[c].configure (tf, tq, ta);
            plateLo[c].configure (lf, lq, la_);
            plateHi[c].configure (hf, hq, ha);
        }
        banksConfigured = true;
    }

    float sr = 48000.0f;
    Params target;
    bool primed = false, banksConfigured = false;
    Smooth sWoof, sRattle, sBuzz, sClip, sFlex, sDist, sSize, sMix, sWidth, sOut;

    Svf subLp1, subLp2, grill, buzzBp1, buzzBp2, rubHp;
    Biquad boxPeak[2], infra[2], subHp[2], dcHp[2];
    ModeBank<3> panel[2], plateLo[2];
    ModeBank<6> trim[2], plateHi[2];
    Svf bodyLp1[2], bodyLp2[2], rattleLp[2], rattleLp2[2], exLp[2], exLp2[2], slapLp;
    Rng rngL, rngR, rngC;

    float subEnv = 0, gateEnv = 0, compEnv = 0, prevGate = 0, flicker = 1;
    int flickerCount = 0;
    float envAtk = 0.01f, envRel = 0.001f, compAtk = 0.01f, compRel = 0.001f, limAtk = 0.1f, limRel = 0.001f;
    float musicLevel = 0.8f, rattleTrim = 1.0f, wetComp = 1.0f;

    std::vector<float> la[2], groundBuf[2];
    int lookahead = 72, laPos = 0, gWrite = 0, holdCount = 0;
    float limGain = 1.0f, limHold = 1.0f;
    uint32_t counter = 0;
};
} // namespace trk
