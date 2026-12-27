#include "MGInstanceBatchRules.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace MGInstanceBatchRules;
    int Cell = 99;
    assert(TryCell(0., Cell) && Cell == 0);
    assert(TryCell(CellSizeCm - 0.001, Cell) && Cell == 0);
    assert(TryCell(CellSizeCm, Cell) && Cell == 1);
    assert(TryCell(-0.001, Cell) && Cell == -1);
    assert(TryCell(-CellSizeCm, Cell) && Cell == -1);
    assert(TryCell(-CellSizeCm - 0.001, Cell) && Cell == -2);
    assert(TryCell(-4 * CellSizeCm, Cell) && Cell == -4);
    assert(!TryCell(std::numeric_limits<double>::quiet_NaN(), Cell));
    assert(!TryCell(std::numeric_limits<double>::infinity(), Cell));
    assert(!TryCell(std::numeric_limits<double>::max(), Cell));
    assert(!TryCell(-std::numeric_limits<double>::max(), Cell));
    assert(!Share(0) && !Share(1) && Share(2));
    assert(!Hierarchy(DenseStaticInstances-1,true,true));
    assert(Hierarchy(DenseStaticInstances,true,true));
    assert(!Hierarchy(DenseStaticInstances*10,false,true));
    assert(!Hierarchy(DenseStaticInstances*10,true,false));
}
