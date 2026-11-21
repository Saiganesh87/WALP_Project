#pragma once
namespace gem5 {
struct ConditionalPredictorParams { unsigned numThreads = 1; };
struct WALPBPParams : public ConditionalPredictorParams {
    unsigned localHistBits = 10, localTableSize = 1024, shortHistBits = 6,
             longHistBits = 16, globalTableSize = 8192, accTableSize = 2048,
             windowSize = 4096, lowMissPerMille = 20, highMissPerMille = 80;
    bool useAdaptive = true;
    int fixedComponent = -1;
};
}
