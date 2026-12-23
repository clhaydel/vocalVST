// Threshold Gate — passes the voice only while it is loud enough; otherwise turns it down by Range.
//   detect:  Dry = the analysed dry-voice envelope (the same one every "React" control uses);
//            Local = a fast peak follower on this slot's own input (so it gates on what earlier bays did).
//   Gate:    opens when the level crosses Threshold, stays open while it is above Threshold - Hysteresis,
//            then for Hold, then closes over Release.
//   Snippet: each onset passes one fixed-length slice. After a slice the gate re-arms once the level dips
//            Hysteresis dB below its recent peak (or below Threshold - Hysteresis), and fires again when the
//            level rises Hysteresis dB above that dip while over Threshold: about one slice per syllable,
//            even in connected speech that never drops below the threshold.
//   Chance:  each opening (a phrase in Gate mode, a slice in Snippet mode) is let through with this probability (seeded, so renders repeat exactly).
//   Range:   gain while closed; -80 dB = true silence.
#include "Modules.h"

namespace hv
{
namespace
{
class ThresholdGate final : public ModuleBase
{
public:
    ThresholdGate() : ModuleBase (ModuleType::ThresholdGate) {}
    enum { pThreshold, pHold, pRelease, pRange, pHyst, pAttack, pDetect, pMode, pSnippet, pChance };

    void prepareModule() override
    {
        folAtk = 1.0f - std::exp (-1.0f / (0.0005f * (float) sr));
        folRel = 1.0f - std::exp (-1.0f / (0.020f * (float) sr));
    }
    void resetModule() override
    {
        state = State::Closed; counter = 0; passing = false; gain = 0.0f; follower = 0.0f;
        peakDb = troughDb = -120.0f;
        rng.seedWith (1, 0x6a7e);
    }
    void onSeedChanged (uint64_t s) override { rng.seedWith (s, 0x6a7e); }

    void process (juce::AudioBuffer<float>& buf, const AnalysisFrame& f) override
    {
        const int n = buf.getNumSamples(), nch = channels (buf);
        const float thr = block (pThreshold, n), hyst = block (pHyst, n);
        const float rangeDb = block (pRange, n);
        const float floorGain = rangeDb <= -79.5f ? 0.0f : dbToGain (rangeDb);
        const int holdN = (int) std::lround (block (pHold, n) * 0.001f * (float) sr);
        const int snipN = std::max (1, (int) std::lround (block (pSnippet, n) * 0.001f * (float) sr));
        const float atk = 1.0f - std::exp (-1.0f / (block (pAttack, n) * 0.001f * (float) sr));
        const float rel = 1.0f - std::exp (-1.0f / (block (pRelease, n) * 0.001f * (float) sr));
        const float chance = block (pChance, n) * 0.01f;
        const bool local = choice (pDetect) == 1, snippet = choice (pMode) == 1;
        const float closeThr = thr - hyst;
        const float dip = std::max (1.0f, hyst);   // snippet onset hysteresis

        for (int i = 0; i < n; ++i)
        {
            float levelDb;
            if (local)
            {
                float pk = 0.0f;
                for (int c = 0; c < nch; ++c) pk = std::max (pk, std::abs (buf.getSample (c, i)));
                follower += (pk > follower ? folAtk : folRel) * (pk - follower);
                levelDb = gainToDb (follower);
            }
            else levelDb = f.envDb[i];

            switch (state)
            {
                case State::Closed:
                    troughDb = std::min (troughDb, levelDb);
                    if (levelDb > thr && (! snippet || levelDb > troughDb + dip))
                    {
                        passing = rng.uniform() < chance;
                        state = State::Open;
                        counter = snippet ? snipN : holdN;
                        peakDb = levelDb;
                    }
                    break;
                case State::Open:
                    peakDb = std::max (peakDb, levelDb);
                    if (snippet)
                    {
                        if (--counter <= 0) state = State::Spent;
                    }
                    else if (levelDb > closeThr) counter = holdN;   // still loud: keep holding
                    else if (--counter <= 0) { state = State::Closed; troughDb = levelDb; }
                    break;
                case State::Spent:   // slice done: re-arm at the next dip (end of the syllable)
                    peakDb = std::max (peakDb, levelDb);
                    if (levelDb < closeThr || levelDb < peakDb - dip) { state = State::Closed; troughDb = levelDb; }
                    break;
            }
            const float target = state == State::Open && passing ? 1.0f : floorGain;
            gain += (target > gain ? atk : rel) * (target - gain);
            for (int c = 0; c < nch; ++c) buf.getWritePointer (c)[i] *= gain;
        }
    }

private:
    enum class State { Closed, Open, Spent };
    State state = State::Closed;
    int counter = 0;
    bool passing = false;
    float gain = 0.0f, follower = 0.0f, folAtk = 0.1f, folRel = 0.01f;
    float peakDb = -120.0f, troughDb = -120.0f;
    Pcg32 rng;
};
} // namespace

std::unique_ptr<VocalModule> makeThresholdGate() { return std::make_unique<ThresholdGate>(); }
} // namespace hv
