// Overload — the voice itself (not its LPC excitation) slammed into a chain of hard, lopsided clippers,
// like stacked fuzz stages. Per stage: low cut -> presence peak -> gain -> clipper. Each clipper blends
// soft (tanh) -> hard, has separate positive / negative ceilings and first-order antiderivative
// anti-aliasing. After the last stage: DC blocker -> gentle (one-pole) tone low-pass.
// Re-filtering and re-clipping between stages pushes the zero crossings up toward the presence band,
// which is where the harsh "wall" character comes from. No level compensation.
// A gate keyed from the dry voice envelope closes the output between phrases, so the 50-70 dB of gain
// doesn't turn the room noise into a constant wall.
#include "Modules.h"
#include "Clipper.h"

namespace hv
{
namespace
{
class Overload final : public ModuleBase
{
public:
    Overload() : ModuleBase (ModuleType::Overload) {}
    enum { pGain, pHard, pAsym, pPresence, pStages, pPresFreq, pLowCut, pTone, pReactAmt, pReactThr, pGate };
    static constexpr int kMaxStages = 3;

    void prepareModule() override
    {
        for (auto& c : ch) c.dc.prepare (sr, 15.0);
        gateAtk = 1.0f - std::exp (-1.0f / (0.001f * (float) sr));
        gateRel = 1.0f - std::exp (-1.0f / (0.020f * (float) sr));
    }
    void resetModule() override
    {
        for (auto& c : ch)
        {
            for (auto& st : c.st) { st.lowCut.reset(); st.pres.reset(); st.x1 = 0.0; }
            c.tone.reset(); c.dc.reset();
        }
        gateOpen = false; gateGain = 0.0f;
    }

    void process (juce::AudioBuffer<float>& buf, const AnalysisFrame& f) override
    {
        const int n = buf.getNumSamples(), nch = channels (buf);
        const int stages = std::clamp ((int) std::lround (raw (pStages)), 1, kMaxStages);
        const float rThr = raw (pReactThr);
        float lastGain = 0.0f;
        const float gateThr = raw (pGate);
        const bool gateOff = gateThr <= -79.5f;
        for (int i = 0; i < n; ++i)
        {
            // gate with 4 dB hysteresis on the dry envelope, 1 ms open / 20 ms close
            if (gateOff) gateOpen = true;
            else if (f.envDb[i] > gateThr) gateOpen = true;
            else if (f.envDb[i] < gateThr - 4.0f) gateOpen = false;
            gateGain += (gateOpen ? gateAtk : gateRel) * ((gateOpen ? 1.0f : 0.0f) - gateGain);
            gate[i] = gateGain;
            const float g = next (pGain), rAmt = next (pReactAmt);
            const float eff = clampf (g + rAmt * reactDrive (f.envDb[i], rThr) * 24.0f, 0.0f, 84.0f);
            stageGain[i] = dbToGain (eff / (float) stages);   // total gain split evenly across the stages
            lastGain = eff;
        }
        Clipper clip;
        clip.h = block (pHard, n) * 0.01;
        clip.a = 1.0;
        clip.b = 1.0 - 0.9 * block (pAsym, n) * 0.01;
        const float presence = block (pPresence, n), presFreq = block (pPresFreq, n);
        const float lowCut = block (pLowCut, n), tone = block (pTone, n);

        for (int c = 0; c < nch; ++c)
        {
            auto& s = ch[(size_t) c];
            for (int k = 0; k < stages; ++k)
            {
                auto& st = s.st[(size_t) k];
                if (k == 0) st.lowCut.highpass (sr, lowCut, 0.7071);   // 12 dB/oct into the first stage
                else        st.lowCut.highpass1 (sr, lowCut);           // coupling-cap style between stages
                st.pres.peak (sr, presFreq, 0.7, presence);
            }
            for (int k = stages; k < kMaxStages; ++k)   // idle stages start clean if switched back in
            {
                auto& st = s.st[(size_t) k];
                st.lowCut.reset(); st.pres.reset(); st.x1 = 0.0;
            }
            s.tone.setCutoff (sr, tone);
            float* x = buf.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                double y = x[i];
                for (int k = 0; k < stages; ++k)
                {
                    auto& st = s.st[(size_t) k];
                    const double u = (double) stageGain[i] * st.pres.process (st.lowCut.process ((float) y));
                    y = clip.step (u, st.x1);
                    st.x1 = u;
                }
                x[i] = sanitize (kCeiling * gate[i] * s.tone.lp (s.dc.process ((float) y)));
            }
        }
        setLive (pGain, lastGain);
    }

private:
    static constexpr float kCeiling = 0.5f;   // -6 dBFS positive ceiling
    struct Stage
    {
        Biquad lowCut, pres;
        double x1 = 0.0;
    };
    struct Ch
    {
        std::array<Stage, kMaxStages> st;
        OnePole tone;
        DcBlocker dc;
    };
    std::array<Ch, 2> ch;
    float stageGain[kMaxSubBlock] {}, gate[kMaxSubBlock] {};
    float gateAtk = 0.1f, gateRel = 0.01f, gateGain = 0.0f;
    bool gateOpen = false;
};
} // namespace

std::unique_ptr<VocalModule> makeOverload() { return std::make_unique<Overload>(); }
} // namespace hv
