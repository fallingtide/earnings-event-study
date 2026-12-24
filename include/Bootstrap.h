#pragma once

#include "Stock.h"

#include <array>

namespace fre {
inline constexpr int samples = 1000;
inline constexpr int stocksPerSample = 30;

// Each group has four series of length 2N.
enum Metric { AARMean, AARStd, CAARMean, CAARStd };
using ResultMatrix = std::array<std::array<Vector, 4>, 3>;

ResultMatrix bootstrap(const Groups& groups, int n);
void showGroup(const ResultMatrix& results, int eventWindow, int group);

} // namespace fre
