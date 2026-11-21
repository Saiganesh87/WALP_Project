#pragma once
#include <cstdio>
#include <cstdlib>
#define fatal_if(cond, msg) do { if (cond) { std::fprintf(stderr, "fatal: %s\n", msg); std::exit(1);} } while (0)
