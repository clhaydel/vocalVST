// Starved Fuzz — an under-powered, over-driven fuzz stage with signal-dependent bias.
//   pre:  80 Hz high-pass -> presence peak (Tone) -> gain
//   bias: like grid current charging a coupling capacitor, signal driven past the positive ceiling
//         charges a bias offset that is subtracted from the input; it bleeds away over Recovery.
//         Loud input therefore shoves the stage off centre (thump, one-sided buzz, then blocking).
//   stage: dead zone (the starved transistor won't conduct small signals -> sputter on quiet input)
//          feeding a soft-to-hard clipper whose ceiling drops as the "battery" is starved.
//          Dead zone + clipper are anti-aliased together (first-order ADAA).
//   post: first-order Sub Cut high-pass (how much of the bias thump gets through).
#include "Modules.h"
#include "Clipper.h"

namespace hv
{
namespace
{
class StarvedFuzz final : public ModuleBase
{
public:
    StarvedFuzz() : ModuleBase (ModuleType::StarvedFuzz) {}
    enum { pGain, pStarve, pDrift, pRecovery, pHard, pTone, pSubCut, pReactAmt, pReactThr };

    void prepareModule() override
    {
        for (auto& c : ch) c.hp.highpass (sr, 80.0, 0.7071);
        chargeCoef = 1.0f - std::exp (-1.0f / (0.002f * (float) sr));   // ~2 ms to charge the bias
    }
    void resetModule() override
    {
        for (auto& c : ch) { c.hp.reset(); c.pres.reset(); c.sub.reset(); c.bias = 0.0f; c.x1 = 0.0; }
    }

    void process (juce::AudioBuffer<float>& buf, const AnalysisFrame& f) override
    {
        const int n = buf.getNumSamples(), nch = channels (buf);
        const float rThr = raw (pReactThr);
        float lastGain = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float g = next (pGain), rAmt = next (pReactAmt);
            const float eff = clampf (g + rAmt * reactDrive (f.envDb[i], rThr) * 24.0f, 0.0f, 72.0f);
            gain[i] = dbToGain (eff);
            lastGain = eff;
        }
        const float starve = block (pStarve, n) * 0.01f;
        const float drift  = block (pDrift, n) * 0.01f * 0.9f;   // 0.9 at most: the stage never latches shut
        const float recMs  = block (pRecovery, n);
        const float tone = block (pTone, n), subCut = block (pSubCut, n);
        const float hard = block (pHard, n) * 0.01f;
        const float decay = std::exp (-1.0f / (recMs * 0.001f * (float) sr));

        const float supply = 1.0f - 0.7f * starve;          // clipper ceiling ("battery voltage")
        const double dead  = 1.5 * (double) starve;          // conduction threshold, in clipper-input units
        Clipper clip;
        clip.a = clip.b = supply;
        clip.h = hard;
        // dead zone then clipper: f(u) = clip(dz(u)), and since dz' = 1 outside the zone, F(u) = Clip.F(dz(u))
        auto dz = [dead] (double u) { return u > dead ? u - dead : u < -dead ? u + dead : 0.0; };
        const float outGain = 0.5f / std::sqrt (supply);    // a starved stage is quieter, but not by the full ratio

        for (int c = 0; c < nch; ++c)
        {
            auto& s = ch[(size_t) c];
            s.pres.peak (sr, 2500.0, 0.8, tone);
            s.sub.highpass1 (sr, subCut);
            float* x = buf.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                const float in = gain[i] * s.pres.process (s.hp.process (x[i]));
                const double u = (double) (in - s.bias);
                // bias: charge toward drift x (overshoot past the ceiling), otherwise bleed away
                const float target = drift * std::max (0.0f, in - supply);
                s.bias = target > s.bias ? s.bias + chargeCoef * (target - s.bias) : s.bias * decay;
                const double d = u - s.x1;
                const double y = std::abs (d) > 1.0e-6 ? (clip.F (dz (u)) - clip.F (dz (s.x1))) / d
                                                       : clip.f (dz (0.5 * (u + s.x1)));
                s.x1 = u;
                x[i] = sanitize (outGain * s.sub.process ((float) y));
            }
        }
        setLive (pGain, lastGain);
    }

private:
    struct Ch
    {
        Biquad hp, pres, sub;
        float bias = 0.0f;
        double x1 = 0.0;
    };
    std::array<Ch, 2> ch;
    float chargeCoef = 0.01f;
    float gain[kMaxSubBlock] {};
};
} // namespace

std::unique_ptr<VocalModule> makeStarvedFuzz() { return std::make_unique<StarvedFuzz>(); }
} // namespace hv
