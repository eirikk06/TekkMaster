// TekkMaster - mastering chain for hardtekk
// Portable DSP core (no JUCE dependency) so it can be unit-tested offline.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace tekk
{
constexpr double kPi = 3.14159265358979323846;
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g)  { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }

//==============================================================================
// Stereo biquad (transposed direct form II), RBJ cookbook designs
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double s1[2] {}, s2[2] {};

    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0.0; }

    inline double process (double x, int ch)
    {
        const double y = b0 * x + s1[ch];
        s1[ch] = b1 * x - a1 * y + s2[ch];
        s2[ch] = b2 * x - a2 * y;
        return y;
    }

    void setRaw (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    void lowpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * f / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + al, -2 * cw, 1 - al);
    }
    void highpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * f / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + al, -2 * cw, 1 - al);
    }
    void peak (double fs, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * kPi * f / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw (1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
    }
    void lowShelf (double fs, double f, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * kPi * f / fs, cw = std::cos (w), sw = std::sin (w);
        const double al = sw / 2 * std::sqrt (2.0), sA = 2 * std::sqrt (A) * al;
        setRaw (A * ((A + 1) - (A - 1) * cw + sA), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sA),
                (A + 1) + (A - 1) * cw + sA, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sA);
    }
    void highShelf (double fs, double f, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * kPi * f / fs, cw = std::cos (w), sw = std::sin (w);
        const double al = sw / 2 * std::sqrt (2.0), sA = 2 * std::sqrt (A) * al;
        setRaw (A * ((A + 1) + (A - 1) * cw + sA), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sA),
                (A + 1) - (A - 1) * cw + sA, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sA);
    }
};

//==============================================================================
// Linkwitz-Riley 24 dB/oct crossover (LP + HP sum to an allpass -> flat response)
struct LR4
{
    Biquad lp1, lp2, hp1, hp2;
    void set (double fs, double f)
    {
        const double q = 0.70710678118654752;
        lp1.lowpass (fs, f, q);  lp2.lowpass (fs, f, q);
        hp1.highpass (fs, f, q); hp2.highpass (fs, f, q);
    }
    void reset() { lp1.reset(); lp2.reset(); hp1.reset(); hp2.reset(); }
    inline void split (double x, int ch, double& lo, double& hi)
    {
        lo = lp2.process (lp1.process (x, ch), ch);
        hi = hp2.process (hp1.process (x, ch), ch);
    }
    inline double allpass (double x, int ch)
    {
        double lo, hi; split (x, ch, lo, hi); return lo + hi;
    }
};

//==============================================================================
// Stereo-linked feed-forward compressor with soft knee
struct Compressor
{
    double thresholdDb = -18, ratio = 2, kneeDb = 6;
    double attCoef = 0, relCoef = 0, envDb = 0;
    double lastGrDb = 0;

    void set (double fs, double thr, double rat, double attMs, double relMs)
    {
        thresholdDb = thr; ratio = std::max (1.0, rat);
        attCoef = std::exp (-1.0 / (0.001 * attMs * fs));
        relCoef = std::exp (-1.0 / (0.001 * relMs * fs));
    }
    void reset() { envDb = 0; lastGrDb = 0; }

    inline double staticCurve (double levelDb) const
    {
        const double over = levelDb - thresholdDb, slope = 1.0 / ratio - 1.0;
        if (2 * over < -kneeDb) return 0.0;
        if (2 * std::abs (over) <= kneeDb) return slope * (over + kneeDb / 2) * (over + kneeDb / 2) / (2 * kneeDb);
        return slope * over;
    }

    // returns linear gain to apply
    inline double process (double peakLin)
    {
        const double target = staticCurve (gainToDb (peakLin));
        if (target < envDb) envDb = attCoef * envDb + (1 - attCoef) * target;
        else                envDb = relCoef * envDb + (1 - relCoef) * target;
        lastGrDb = envDb;
        return dbToGain (envDb);
    }
};

//==============================================================================
// 2x polyphase FIR up/down sampler (windowed-sinc half-band)
struct Oversampler2x
{
    std::vector<double> h;           // full prototype filter, odd length
    std::vector<double> he, ho;      // polyphase branches
    std::vector<double> upBuf[2];    // low-rate history for upsampler
    std::vector<double> dnBuf[2];    // high-rate history for downsampler
    int upPos[2] {}, dnPos[2] {};

    void design (int numTaps)
    {
        if (numTaps % 2 == 0) ++numTaps;
        h.assign ((size_t) numTaps, 0.0);
        const int M = (numTaps - 1) / 2;
        double sum = 0;
        for (int n = 0; n < numTaps; ++n)
        {
            const int k = n - M;
            const double x = 0.5 * k;                    // cutoff at fs_hi/4
            const double sinc = (k == 0) ? 1.0 : std::sin (kPi * x) / (kPi * x);
            const double w = 0.42 - 0.5 * std::cos (2 * kPi * n / (numTaps - 1)) + 0.08 * std::cos (4 * kPi * n / (numTaps - 1));
            h[(size_t) n] = 0.5 * sinc * w;
            sum += h[(size_t) n];
        }
        for (auto& v : h) v /= sum;
        he.clear(); ho.clear();
        for (int n = 0; n < numTaps; ++n) (n % 2 == 0 ? he : ho).push_back (h[(size_t) n]);
        for (int c = 0; c < 2; ++c)
        {
            upBuf[c].assign (he.size(), 0.0);
            dnBuf[c].assign (h.size(), 0.0);
            upPos[c] = dnPos[c] = 0;
        }
    }

    // latency in samples at the LOW rate for a full up+down round trip
    double latencyLowRate() const { return (double) (h.size() - 1) / 2.0; }

    void reset()
    {
        for (int c = 0; c < 2; ++c) { std::fill (upBuf[c].begin(), upBuf[c].end(), 0.0); std::fill (dnBuf[c].begin(), dnBuf[c].end(), 0.0); upPos[c] = dnPos[c] = 0; }
    }

    inline void up (double x, int ch, double& y0, double& y1)
    {
        auto& b = upBuf[ch];
        const int L = (int) b.size();
        upPos[ch] = (upPos[ch] + 1) % L;
        b[(size_t) upPos[ch]] = x;
        double a0 = 0, a1 = 0;
        int idx = upPos[ch];
        for (int k = 0; k < L; ++k)
        {
            a0 += he[(size_t) k] * b[(size_t) idx];
            if (k < (int) ho.size()) a1 += ho[(size_t) k] * b[(size_t) idx];
            idx = (idx == 0) ? L - 1 : idx - 1;
        }
        y0 = 2.0 * a0; y1 = 2.0 * a1;
    }

    inline double down (double x0, double x1, int ch)
    {
        auto& b = dnBuf[ch];
        const int L = (int) b.size();
        dnPos[ch] = (dnPos[ch] + 1) % L; b[(size_t) dnPos[ch]] = x0;
        dnPos[ch] = (dnPos[ch] + 1) % L; b[(size_t) dnPos[ch]] = x1;
        double acc = 0; int idx = dnPos[ch];
        for (int k = 0; k < L; ++k)
        {
            acc += h[(size_t) k] * b[(size_t) idx];
            idx = (idx == 0) ? L - 1 : idx - 1;
        }
        return acc;
    }
};

//==============================================================================
// Soft-knee clipper running at 4x oversampling (kills aliasing from hard kicks)
struct Clipper
{
    Oversampler2x stageA, stageB;
    double knee = 0.3;   // 0 = hard clip, 0.5 = very soft
    double ceiling = 1.0;

    void prepare()
    {
        stageA.design (47);   // 1x <-> 2x
        stageB.design (31);   // 2x <-> 4x
    }
    void reset() { stageA.reset(); stageB.reset(); }
    double latency() const { return stageA.latencyLowRate() + stageB.latencyLowRate() / 2.0; }

    inline double shape (double x) const
    {
        const double a = std::abs (x) / ceiling, s = (x < 0 ? -1.0 : 1.0);
        const double k = std::max (1.0e-4, knee);
        double y;
        if (a <= 1 - k)      y = a;
        else if (a >= 1 + k) y = 1;
        else                 y = a - (a - (1 - k)) * (a - (1 - k)) / (4 * k);
        return s * y * ceiling;
    }

    inline double process (double x, int ch)
    {
        double u0, u1; stageA.up (x, ch, u0, u1);
        double v0, v1, v2, v3;
        stageB.up (u0, ch, v0, v1);
        stageB.up (u1, ch, v2, v3);
        v0 = shape (v0); v1 = shape (v1); v2 = shape (v2); v3 = shape (v3);
        const double d0 = stageB.down (v0, v1, ch);
        const double d1 = stageB.down (v2, v3, ch);
        return stageA.down (d0, d1, ch);
    }
};

//==============================================================================
// Look-ahead brickwall limiter (stereo linked). Guarantees |out| <= ceiling.
// Optional true-peak detection: peaks are measured on a 4x upsampled copy.
struct Limiter
{
    int la = 64;                          // look-ahead in samples
    int tpDelay = 0;                      // extra audio delay to align TP detector
    std::vector<double> delay[2];
    std::vector<double> holdBuf, avgBuf;
    int dPos = 0, hPos = 0, aPos = 0;
    double avgSum = 0, relEnv = 1, relCoef = 0.999;
    double ceiling = 0.966, lastGain = 1;
    Oversampler2x tpA, tpB;

    void prepare (double fs, double lookaheadMs)
    {
        la = std::max (1, (int) std::round (lookaheadMs * 0.001 * fs));
        tpA.design (63); tpB.design (31);
        tpDelay = (int) std::round (tpA.latencyLowRate() / 2.0 + tpB.latencyLowRate() / 4.0);
        for (auto& d : delay) d.assign ((size_t) (la + tpDelay), 0.0);
        holdBuf.assign ((size_t) la + 5, 1.0);   // a little wider to cover TP interpolation spread
        avgBuf.assign ((size_t) la, 1.0);
        reset();
    }
    void reset()
    {
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0);
        std::fill (holdBuf.begin(), holdBuf.end(), 1.0); std::fill (avgBuf.begin(), avgBuf.end(), 1.0);
        tpA.reset(); tpB.reset();
        dPos = hPos = aPos = 0; avgSum = la; relEnv = 1; lastGain = 1;
    }
    void setRelease (double fs, double ms) { relCoef = std::exp (-1.0 / (0.001 * ms * fs)); }
    int latency() const { return la + tpDelay; }

    inline double tpPeak (double x, int ch)
    {
        double u0, u1, v0, v1, v2, v3;
        tpA.up (x, ch, u0, u1); tpB.up (u0, ch, v0, v1); tpB.up (u1, ch, v2, v3);
        return std::max (std::max (std::abs (v0), std::abs (v1)), std::max (std::abs (v2), std::abs (v3)));
    }

    inline void process (double& l, double& r)
    {
        // true-peak detector (4x upsampled); it is tpDelay samples late, audio delay is extended to match
        const double pk = std::max (tpPeak (l, 0), tpPeak (r, 1));
        const double req = pk > ceiling ? ceiling / pk : 1.0;

        // sliding minimum
        holdBuf[(size_t) hPos] = req;
        hPos = (hPos + 1) % (int) holdBuf.size();
        double held = 1.0;
        for (double v : holdBuf) held = std::min (held, v);

        // instant attack / exponential release
        relEnv = (held < relEnv) ? held : held + (relEnv - held) * relCoef;

        // boxcar smoothing -> smooth attack ramp that lands exactly on the peak
        avgSum += relEnv - avgBuf[(size_t) aPos];
        avgBuf[(size_t) aPos] = relEnv;
        aPos = (aPos + 1) % la;
        const double g = avgSum / la;
        lastGain = g;

        // delay audio
        const int D = la + tpDelay;
        const double dl = delay[0][(size_t) dPos], dr = delay[1][(size_t) dPos];
        delay[0][(size_t) dPos] = l; delay[1][(size_t) dPos] = r;
        dPos = (dPos + 1) % D;

        l = std::clamp (dl * g, -ceiling, ceiling);
        r = std::clamp (dr * g, -ceiling, ceiling);
    }
};

//==============================================================================
// EBU R128 / BS.1770 loudness meter (momentary 400 ms, short-term 3 s)
struct LoudnessMeter
{
    Biquad shelf, hp;
    double fs = 48000; int blockLen = 4800, count = 0; double acc = 0;
    std::array<double, 30> blocks {}; int bPos = 0, filled = 0;
    double momentary = -70, shortTerm = -70;

    void prepare (double sampleRate)
    {
        fs = sampleRate; blockLen = std::max (1, (int) (fs * 0.1));
        { // pre-filter (high shelf)
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf.setRaw ((Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
                          1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0);
        }
        { // RLB high-pass
            const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan (kPi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            hp.setRaw (1.0, -2.0, 1.0, 1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0);
        }
        reset();
    }
    void reset() { shelf.reset(); hp.reset(); count = 0; acc = 0; blocks.fill (0); bPos = 0; filled = 0; momentary = shortTerm = -70; }

    static double toLufs (double ms) { return ms > 1.0e-12 ? -0.691 + 10.0 * std::log10 (ms) : -70.0; }

    inline void process (double l, double r)
    {
        const double fl = hp.process (shelf.process (l, 0), 0);
        const double fr = hp.process (shelf.process (r, 1), 1);
        acc += fl * fl + fr * fr;
        if (++count >= blockLen)
        {
            blocks[(size_t) bPos] = acc / count; bPos = (bPos + 1) % 30; filled = std::min (filled + 1, 30);
            acc = 0; count = 0;
            double m = 0; for (int i = 1; i <= 4; ++i) m += blocks[(size_t) ((bPos - i + 30) % 30)];
            double s = 0; for (int i = 0; i < 30; ++i) s += blocks[(size_t) i];
            momentary = toLufs (m / 4.0);
            shortTerm = toLufs (s / std::max (1, filled));
        }
    }
};

//==============================================================================
struct Params
{
    double inputDb = 0;
    bool   eqOn = true;
    double lowCutHz = 28, lowDb = 1.5, lowHz = 70, presenceDb = 1.0, airDb = 1.5;
    bool   compOn = true;
    double xLowHz = 120, xHighHz = 4000;
    double thrLow = -16, thrMid = -18, thrHigh = -20, ratio = 2.5, attackMs = 12, releaseMs = 90;
    bool   monoBass = true;
    double widthPct = 115;
    bool   clipOn = true;
    double clipDriveDb = 6, clipSoft = 0.3;
    bool   limOn = true;
    double limGainDb = 6, ceilingDb = -0.3, limReleaseMs = 50;
    bool   gainMatch = false;
};

//==============================================================================
class MasterChain
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        clipper.prepare();
        limiter.prepare (fs, 1.5);
        inMeter.prepare (fs); outMeter.prepare (fs);
        reset();
        setParams (p, true);
    }

    void reset()
    {
        lowCut1.reset(); lowCut2.reset(); lowShelf.reset(); presence.reset(); air.reset();
        x1.reset(); x2.reset(); apLow.reset();
        for (auto& c : comp) c.reset();
        clipper.reset(); limiter.reset(); inMeter.reset(); outMeter.reset();
        matchDb = 0;
    }

    int latencySamples() const { return (int) std::round (clipper.latency()) + limiter.latency(); }

    void setParams (const Params& np, bool force = false)
    {
        const bool eqChanged = force || np.lowCutHz != p.lowCutHz || np.lowDb != p.lowDb || np.lowHz != p.lowHz
                            || np.presenceDb != p.presenceDb || np.airDb != p.airDb;
        const bool xChanged  = force || np.xLowHz != p.xLowHz || np.xHighHz != p.xHighHz;
        p = np;
        const double ny = fs * 0.45;
        if (eqChanged)
        {
            lowCut1.highpass (fs, p.lowCutHz, 0.5411961); lowCut2.highpass (fs, p.lowCutHz, 1.3065630); // 24 dB/oct Butterworth
            lowShelf.lowShelf (fs, p.lowHz, p.lowDb);
            presence.peak (fs, std::min (3200.0, ny), 0.8, p.presenceDb);
            air.highShelf (fs, std::min (11000.0, ny), p.airDb);
        }
        if (xChanged)
        {
            const double lo = std::min (p.xLowHz, p.xHighHz * 0.5);
            x1.set (fs, lo); x2.set (fs, std::min (p.xHighHz, ny)); apLow.set (fs, std::min (p.xHighHz, ny));
        }
        comp[0].set (fs, p.thrLow,  p.ratio, p.attackMs * 1.5, p.releaseMs * 1.3); // slower on the sub so the kick tail isn't pumped
        comp[1].set (fs, p.thrMid,  p.ratio, p.attackMs,       p.releaseMs);
        comp[2].set (fs, p.thrHigh, p.ratio, p.attackMs * 0.5, p.releaseMs * 0.8);
        clipper.knee = p.clipSoft * 0.5;
        clipper.ceiling = 1.0;
        limiter.ceiling = dbToGain (p.ceilingDb);
        limiter.setRelease (fs, p.limReleaseMs);
        inGain = dbToGain (p.inputDb); clipDrive = dbToGain (p.clipDriveDb); limGain = dbToGain (p.limGainDb);
        width = p.widthPct / 100.0;
    }

    // process a block in place
    void process (float* L, float* R, int n)
    {
        double grL = 0, grM = 0, grH = 0, minLim = 1.0, clipAmt = 0;
        for (int i = 0; i < n; ++i)
        {
            double l = L[i] * inGain, r = R[i] * inGain;
            inMeter.process (l, r);

            if (p.eqOn)
            {
                l = air.process (presence.process (lowShelf.process (lowCut2.process (lowCut1.process (l, 0), 0), 0), 0), 0);
                r = air.process (presence.process (lowShelf.process (lowCut2.process (lowCut1.process (r, 1), 1), 1), 1), 1);
            }

            // --- multiband dynamics + imager
            double lLo, lRest, rLo, rRest, lMid, lHi, rMid, rHi;
            x1.split (l, 0, lLo, lRest); x1.split (r, 1, rLo, rRest);
            x2.split (lRest, 0, lMid, lHi); x2.split (rRest, 1, rMid, rHi);
            lLo = apLow.allpass (lLo, 0); rLo = apLow.allpass (rLo, 1);

            if (p.compOn)
            {
                const double g0 = comp[0].process (std::max (std::abs (lLo), std::abs (rLo)));
                const double g1 = comp[1].process (std::max (std::abs (lMid), std::abs (rMid)));
                const double g2 = comp[2].process (std::max (std::abs (lHi), std::abs (rHi)));
                lLo *= g0; rLo *= g0; lMid *= g1; rMid *= g1; lHi *= g2; rHi *= g2;
                grL = std::min (grL, comp[0].lastGrDb); grM = std::min (grM, comp[1].lastGrDb); grH = std::min (grH, comp[2].lastGrDb);
            }
            if (p.monoBass) { const double m = 0.5 * (lLo + rLo); lLo = rLo = m; }
            { const double m = 0.5 * (lHi + rHi), s = 0.5 * (lHi - rHi) * width; lHi = m + s; rHi = m - s; }

            l = lLo + lMid + lHi; r = rLo + rMid + rHi;

            // --- clipper (4x oversampled)
            if (p.clipOn)
            {
                l *= clipDrive; r *= clipDrive;
                const double pre = std::max (std::abs (l), std::abs (r));
                l = clipper.process (l, 0); r = clipper.process (r, 1);
                if (pre > 1.0) clipAmt = std::max (clipAmt, gainToDb (pre));
            }

            // --- maximizer
            if (p.limOn)
            {
                l *= limGain; r *= limGain;
                limiter.process (l, r);
                minLim = std::min (minLim, limiter.lastGain);
            }

            outMeter.process (l, r);

            if (p.gainMatch) { const double g = dbToGain (matchDb); l *= g; r *= g; }
            L[i] = (float) l; R[i] = (float) r;
        }

        // gain-match tracks the short-term loudness difference, slowly
        const double target = std::clamp (inMeter.shortTerm - outMeter.shortTerm, -30.0, 6.0);
        const double a = std::exp (-n / (0.5 * fs));
        matchDb = a * matchDb + (1 - a) * target;

        grLowDb = (float) grL; grMidDb = (float) grM; grHighDb = (float) grH;
        limGrDb = (float) gainToDb (minLim); clipDb = (float) clipAmt;
        inLufs = (float) inMeter.shortTerm; outLufs = (float) outMeter.shortTerm; outMomentary = (float) outMeter.momentary;
    }

    // meter values (read from GUI thread)
    std::atomic<float> grLowDb { 0 }, grMidDb { 0 }, grHighDb { 0 }, limGrDb { 0 }, clipDb { 0 };
    std::atomic<float> inLufs { -70 }, outLufs { -70 }, outMomentary { -70 };

private:
    double fs = 48000;
    Params p;
    Biquad lowCut1, lowCut2, lowShelf, presence, air;
    LR4 x1, x2, apLow;
    Compressor comp[3];
    Clipper clipper;
    Limiter limiter;
    LoudnessMeter inMeter, outMeter;
    double inGain = 1, clipDrive = 1, limGain = 1, width = 1, matchDb = 0;
};

} // namespace tekk
