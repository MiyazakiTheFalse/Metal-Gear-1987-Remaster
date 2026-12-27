#pragma once
// Engine-independent grouping rules. These are starting points for profiling,
// not a claim that any particular group size is optimal on every GPU.
#include <cmath>
#include <limits>

namespace MGInstanceBatchRules
{
    constexpr double CellSizeCm = 3200.0;
    constexpr int MinSharedInstances = 2;
    constexpr int DenseStaticInstances = 256;

    inline bool TryCell(double Position, int& Cell)
    {
        if (!std::isfinite(Position)) return false;
        const double Index = std::floor(Position / CellSizeCm);
        if (Index < double((std::numeric_limits<int>::min)()) ||
            Index > double((std::numeric_limits<int>::max)())) return false;
        Cell = static_cast<int>(Index);
        return true;
    }

    constexpr bool Share(int Count) { return Count >= MinSharedInstances; }
    constexpr bool Hierarchy(int Count, bool Fixed, bool Enabled)
    {
        return Fixed && Enabled && Count >= DenseStaticInstances;
    }
}
