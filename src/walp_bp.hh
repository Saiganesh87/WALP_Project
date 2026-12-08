/*
 * WALP-BP: Workload-Aware, confidence-gated Local/Global hybrid branch
 * predictor for gem5 v25.x (ConditionalPredictor API:
 * lookup / branchPlaceholder / updateHistories / update / squash).
 */
#ifndef __CPU_PRED_WALP_BP_HH__
#define __CPU_PRED_WALP_BP_HH__

#include <cstdint>
#include <vector>

#include "base/statistics.hh"
#include "base/stats/group.hh"
#include "base/types.hh"
#include "cpu/pred/conditional.hh"
#include "params/WALPBP.hh"

namespace gem5
{
namespace branch_prediction
{

class WALPBP : public ConditionalPredictor
{
  public:
    WALPBP(const WALPBPParams &params);

    bool lookup(ThreadID tid, Addr pc, void * &bp_history) override;
    void branchPlaceholder(ThreadID tid, Addr pc, bool uncond,
                           void * &bp_history) override;
    void updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken,
                         Addr target, const StaticInstPtr &inst,
                         void * &bp_history) override;
    void update(ThreadID tid, Addr pc, bool taken, void * &bp_history,
                bool squashed, const StaticInstPtr &inst,
                Addr target) override;
    void squash(ThreadID tid, void * &bp_history) override;

  private:
    static constexpr int NC = 3;      // 0 = local, 1 = global-short, 2 = global-long

    struct BPHistory
    {
        uint64_t ghr = 0;             // GHR before the speculative shift
        bool cond = false;            // conditional branch (lookup() ran)
        bool pred = false;            // final prediction
        int sel = 0;                  // component that produced it
        bool comp[NC] = {false, false, false};
        unsigned idx[NC] = {0, 0, 0};
        unsigned accIdx = 0;
    };

    // ---- parameters ----
    const unsigned localHistBits, localTableSize;
    const unsigned shortBits, longBits, globalTableSize, accTableSize;
    const unsigned window;
    const unsigned lowThresh, highThresh;   // misprediction rate, per mille
    const bool adaptive;
    const int fixedComp;                    // >=0: bypass selector (ablation)

    // ---- state ----
    std::vector<uint32_t> localHist;        // per-branch local history
    std::vector<uint8_t> ctr[NC];           // component counters
    std::vector<uint8_t> acc[NC];           // per-branch recent accuracy (4-bit)
    std::vector<uint64_t> ghr;              // per-thread global history
    int bias[NC] = {0, 0, 0};               // phase-monitor bias
    unsigned winBranches = 0, winMiss = 0;

    static const uint8_t ctrMax[NC];
    static constexpr uint8_t accMax = 15;   // 4-bit accuracy counters

    struct WALPStats : public statistics::Group
    {
        WALPStats(statistics::Group *parent);
        statistics::Scalar selLocal;
        statistics::Scalar selShort;
        statistics::Scalar selLong;
        statistics::Scalar phaseHighWindows;
        statistics::Scalar phaseMidWindows;
        statistics::Scalar phaseLowWindows;
        statistics::Scalar *selected[NC];
    } walpStats;

    unsigned pcIdx(Addr pc) const { return pc >> instShiftAmt; }
    unsigned localIdx(Addr pc) const
    { return pcIdx(pc) & (localTableSize - 1); }
    unsigned globalIdx(Addr pc, uint64_t h, unsigned bits) const;
    static void train(uint8_t &c, bool up, uint8_t max)
    {
        if (up) { if (c < max) ++c; } else { if (c > 0) --c; }
    }
    void phaseUpdate(bool miss);
};

} // namespace branch_prediction
} // namespace gem5

#endif // __CPU_PRED_WALP_BP_HH__
