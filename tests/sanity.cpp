// Standalone software sanity test for WALP-BP logic (NOT gem5, NOT a result).
// Compiled against stub headers; drives the predictor through the same call
// sequence gem5 uses: lookup -> updateHistories -> (squashed update) -> commit update.
#include <cstdio>
#include <vector>
#include <string>
#include <random>
#include "cpu/pred/walp_bp.hh"
using namespace gem5;
using namespace gem5::branch_prediction;

struct Br { uint64_t pc; bool t; };
using Trace = std::vector<Br>;

static Trace tLoops(int n){ Trace t; for(int i=0;i<n;i++) t.push_back({0x400, (i%8)!=7}); return t; }
static Trace tRandom(int n){ std::mt19937 g(1); Trace t; for(int i=0;i<n;i++) t.push_back({0x500, (bool)(g()&1)}); return t; }
static Trace tCorr(int n){ std::mt19937 g(2); Trace t; for(int i=0;i<n;i++){ bool a=g()&1,b=g()&1;
    t.push_back({0x600,a}); t.push_back({0x604,b}); t.push_back({0x608,a&&b}); t.push_back({0x60c,a!=b}); } return t; }
static Trace tLongPat(int n){ std::mt19937 g(3); std::vector<bool> p(24); for(auto&&x:p) x=g()&1;
    Trace t; for(int i=0;i<n;i++) t.push_back({0x700, (bool)p[i%24]}); return t; }
static Trace tPhased(int n){ std::mt19937 g(4); Trace t; for(int i=0;i<n;i++){ bool easy=((i/5000)%2)==0;
    t.push_back({0x800, easy ? ((i%8)!=7) : (bool)(g()&1)}); } return t; }

struct Bimodal { std::vector<uint8_t> c=std::vector<uint8_t>(4096,2);
    bool p(uint64_t pc){return c[(pc>>2)&4095]>1;} void u(uint64_t pc,bool t){auto&x=c[(pc>>2)&4095]; if(t){if(x<3)x++;}else if(x)x--;} };
struct Gshare { std::vector<uint8_t> c=std::vector<uint8_t>(16384,2); uint64_t h=0;
    unsigned ix(uint64_t pc){return ((pc>>2)^h)&16383;} bool p(uint64_t pc){return c[ix(pc)]>1;}
    void u(uint64_t pc,bool t){auto&x=c[ix(pc)]; if(t){if(x<3)x++;}else if(x)x--; h=(h<<1)|t;} };

static double runWalp(WALPBPParams prm, const Trace &tr){
    WALPBP bp(prm); long miss=0; StaticInstPtr none;
    for(auto &b: tr){
        void *h=nullptr;
        bool p=bp.lookup(0,b.pc,h);
        bp.updateHistories(0,b.pc,false,p,0,none,h);
        if(p!=b.t){ miss++; bp.update(0,b.pc,b.t,h,true,none,0); }   // squash repair
        bp.update(0,b.pc,b.t,h,false,none,0);                        // commit
        if(h){ std::fprintf(stderr,"history leak\n"); return -1; }
    }
    return 100.0*miss/tr.size();
}
template<class P> static double runRef(P p, const Trace &tr){ long miss=0;
    for(auto&b:tr){ if(p.p(b.pc)!=b.t) miss++; p.u(b.pc,b.t);} return 100.0*miss/tr.size(); }

int main(){
    std::vector<std::pair<std::string,Trace>> ts = {
        {"loops",tLoops(200000)},{"random",tRandom(200000)},{"corr",tCorr(50000)},
        {"longpat24",tLongPat(200000)},{"phased",tPhased(200000)}};
    WALPBPParams full, noad, longOnly, localOnly;
    noad.useAdaptive=false; longOnly.fixedComponent=2; localOnly.fixedComponent=0;
    std::printf("%-10s %9s %9s %9s %9s %9s %9s\n","trace","bimodal","gshare14","WALP","noAdapt","longOnly","localOnly");
    for(auto &kv: ts){
        std::printf("%-10s %8.3f%% %8.3f%% %8.3f%% %8.3f%% %8.3f%% %8.3f%%\n", kv.first.c_str(),
            runRef(Bimodal(),kv.second), runRef(Gshare(),kv.second),
            runWalp(full,kv.second), runWalp(noad,kv.second),
            runWalp(longOnly,kv.second), runWalp(localOnly,kv.second));
    }
}
