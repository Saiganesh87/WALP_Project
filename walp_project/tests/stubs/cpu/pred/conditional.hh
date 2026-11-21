#pragma once
#include "base/types.hh"
#include "base/stats/group.hh"
#include "params/WALPBP.hh"
namespace gem5 { namespace branch_prediction {
class ConditionalPredictor : public statistics::Group {
  public:
    ConditionalPredictor(const ConditionalPredictorParams &) : statistics::Group(nullptr) {}
    virtual ~ConditionalPredictor() {}
    virtual bool lookup(ThreadID, Addr, void *&) = 0;
    virtual void branchPlaceholder(ThreadID, Addr, bool, void *&) = 0;
    virtual void updateHistories(ThreadID, Addr, bool, bool, Addr, const StaticInstPtr &, void *&) = 0;
    virtual void update(ThreadID, Addr, bool, void *&, bool, const StaticInstPtr &, Addr) = 0;
    virtual void squash(ThreadID, void *&) = 0;
  protected:
    unsigned instShiftAmt = 2;
};
}}
