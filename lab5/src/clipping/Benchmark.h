#pragma once
#include "ClipEngine.h"
namespace clip {
struct BenchmarkRow {
 double density=0; int depth=0;
 double buildMs=0, linearMs=0, cohenMs=0, indexMs=0, p95Ms=0, candidates=0;
 Stats liangOps, cohenOps;
};
// Actual measurements; all algorithms process the same generated segments/windows.
std::vector<BenchmarkRow> runBenchmark();
}
