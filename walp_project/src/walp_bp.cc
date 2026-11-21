#include "cpu/pred/walp_bp.hh"

#include "base/bitfield.hh"
#include "base/intmath.hh"
#include "base/logging.hh"

namespace gem5
{
namespace branch_prediction
{

const uint8_t WALPBP::ctrMax[WALPBP::NC] = {7, 3, 3};
const uint8_t WALPBP::accMax;

WALPBP::WALPStats::WALPStats(statistics::Group *parent)
    : statistics::Group(parent, "walp"),
      ADD_STAT(selLocal, statistics::units::Count::get(),
               "Committed conditional predictions taken from the local component"),
      ADD_STAT(selShort, statistics::units::Count::get(),
               "Committed conditional predictions taken from the short-global component"),
      ADD_STAT(selLong, statistics::units::Count::get(),
               "Committed conditional predictions taken from the long-global component"),
      ADD_STAT(phaseHighWindows, statistics::units::Count::get(),
               "Phase windows classified as high misprediction"),
      ADD_STAT(phaseMidWindows, statistics::units::Count::get(),
               "Phase windows classified as medium misprediction"),
      ADD_STAT(phaseLowWindows, statistics::units::Count::get(),
               "Phase windows classified as low misprediction")
{
    selected[0] = &selLocal;
    selected[1] = &selShort;
    selected[2] = &selLong;
}

WALPBP::WALPBP(const WALPBPParams &p)
    : ConditionalPredictor(p),
      localHistBits(p.localHistBits), localTableSize(p.localTableSize),
      shortBits(p.shortHistBits), longBits(p.longHistBits),
      globalTableSize(p.globalTableSize), accTableSize(p.accTableSize),
      window(p.windowSize), lowThresh(p.lowMissPerMille),
      highThresh(p.highMissPerMille), adaptive(p.useAdaptive),
      fixedComp(p.fixedComponent),
      localHist(p.localTableSize, 0),
      ghr(p.numThreads, 0),
      walpStats(this)
{
    fatal_if(!isPowerOf2(localTableSize) || !isPowerOf2(globalTableSize) ||
             !isPowerOf2(accTableSize), "WALP table sizes must be powers of 2");
    fatal_if(fixedComp >= NC, "WALP fixedComponent must be -1, 0, 1 or 2");
    ctr[0].assign(1u << localHistBits, 4);      // 3-bit, weakly taken
    ctr[1].assign(globalTableSize, 2);          // 2-bit, weakly taken
    ctr[2].assign(globalTableSize, 2);
    for (int i = 0; i < NC; i++)
        acc[i].assign(accTableSize, 8);
}

unsigned
WALPBP::globalIdx(Addr pc, uint64_t h, unsigned bits) const
{
    uint64_t hist = h & mask(bits);
    unsigned lg = ceilLog2(globalTableSize);
    uint64_t x = pcIdx(pc) ^ hist ^ (hist >> lg);   // fold long history
    return x & (globalTableSize - 1);
}

void
WALPBP::branchPlaceholder(ThreadID tid, Addr pc, bool uncond,
                          void * &bp_history)
{
    // Nothing to record: updateHistories() allocates a history record
    // for any branch that reaches it without a lookup().
}

bool
WALPBP::lookup(ThreadID tid, Addr pc, void * &bp_history)
{
    BPHistory *h = new BPHistory;
    h->cond = true;
    h->ghr = ghr[tid];
    h->accIdx = pcIdx(pc) & (accTableSize - 1);

    h->idx[0] = localHist[localIdx(pc)] & mask(localHistBits);
    h->idx[1] = globalIdx(pc, h->ghr, shortBits);
    h->idx[2] = globalIdx(pc, h->ghr, longBits);

    int best = -1, bestScore = -1;
    const int order[NC] = {1, 2, 0};          // tie-break: short, long, local
    for (int k = 0; k < NC; k++) {
        int i = order[k];
        uint8_t c = ctr[i][h->idx[i]];
        h->comp[i] = c > (ctrMax[i] >> 1);
        bool strong = (c == 0 || c == ctrMax[i]);
        int score = 2 * acc[i][h->accIdx] + (strong ? 1 : 0) + bias[i];
        if (score > bestScore) { bestScore = score; best = i; }
    }
    if (fixedComp >= 0)
        best = fixedComp;
    h->sel = best;
    h->pred = h->comp[best];
    bp_history = h;
    return h->pred;
}

void
WALPBP::updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken,
                        Addr target, const StaticInstPtr &inst,
                        void * &bp_history)
{
    if (!bp_history) {                       // unconditional: no lookup() ran
        BPHistory *h = new BPHistory;
        h->ghr = ghr[tid];
        h->cond = false;
        bp_history = h;
    }
    ghr[tid] = (ghr[tid] << 1) | (taken ? 1 : 0);    // speculative shift
}

void
WALPBP::squash(ThreadID tid, void * &bp_history)
{
    BPHistory *h = static_cast<BPHistory *>(bp_history);
    if (!h)
        return;
    ghr[tid] = h->ghr;
    delete h;
    bp_history = nullptr;
}

void
WALPBP::phaseUpdate(bool miss)
{
    winBranches++;
    if (miss)
        winMiss++;
    if (winBranches < window)
        return;

    unsigned rate = (winMiss * 1000) / winBranches;
    if (rate >= highThresh) {
        ++walpStats.phaseHighWindows;
        if (adaptive) { bias[0] = 1; bias[1] = 0; bias[2] = 1; }
    } else if (rate <= lowThresh) {
        ++walpStats.phaseLowWindows;
        if (adaptive) { bias[0] = 0; bias[1] = 1; bias[2] = 0; }
    } else {
        ++walpStats.phaseMidWindows;
        if (adaptive) { bias[0] = 0; bias[1] = 0; bias[2] = 0; }
    }
    winBranches = winMiss = 0;
}

void
WALPBP::update(ThreadID tid, Addr pc, bool taken, void * &bp_history,
               bool squashed, const StaticInstPtr &inst, Addr target)
{
    BPHistory *h = static_cast<BPHistory *>(bp_history);
    if (!h)
        return;

    if (squashed) {
        // Mispredicted branch: repair GHR with the real outcome. The
        // history object stays allocated until the branch commits.
        ghr[tid] = (h->ghr << 1) | (taken ? 1 : 0);
        return;
    }

    if (h->cond) {
        for (int i = 0; i < NC; i++) {
            train(ctr[i][h->idx[i]], taken, ctrMax[i]);
            // Recent-accuracy counter (4-bit): +1 when right, divide by 4
            // when wrong. A steep penalty is needed: with -1 or halving, a
            // component that is right 7 times in 8 recovers fully between
            // its mistakes and looks as good as a perfect one.
            uint8_t &a = acc[i][h->accIdx];
            if (h->comp[i] == taken) { if (a < accMax) ++a; }
            else a >>= 2;
        }
        uint32_t &lh = localHist[localIdx(pc)];
        lh = ((lh << 1) | (taken ? 1 : 0)) & mask(localHistBits);
        ++(*walpStats.selected[h->sel]);
        phaseUpdate(h->pred != taken);
    }
    delete h;
    bp_history = nullptr;
}

} // namespace branch_prediction
} // namespace gem5
