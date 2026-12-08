#pragma once
namespace gem5 { namespace statistics {
namespace units { struct Count { static int get() { return 0; } }; }
struct Group;
struct Scalar {
    double v = 0;
    Scalar(Group *, const char *, int, const char *) {}
    Scalar &operator++() { ++v; return *this; }
};
struct Group { Group(Group *, const char * = nullptr) {} virtual ~Group() {} };
}}
#define ADD_STAT(n, ...) n(this, #n, __VA_ARGS__)
