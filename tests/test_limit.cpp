#include "../src/Limit.h"
#include <cassert>
#include <cstdio>

int main()
{
    assert(sparCap(10, 40, 1.0f, 101) == 40);   // higher partner
    assert(sparCap(40, 10, 0.5f, 101) == 20);
    assert(sparCap(10, 40, 2.0f, 101) == 80);
    assert(sparCap(10, 80, 2.0f, 101) == 101);  // game maximum
    assert(sparCap(10, 80, 0.0f, 101) == 0);

    assert(limitStat(25, 27, 50) == 26);        // (50 - 25) / 50 = half
    assert(limitStat(0, 2, 50) == 2);           // untrained: full gain
    assert(limitStat(10, 1000, 50) == 50);      // stops at cap
    assert(limitStat(50, 52, 50) == 50);        // at cap
    assert(limitStat(60, 62, 50) == 60);        // above cap: never lowered
    assert(limitStat(10, 12, 0) == 10);         // ratio 0
    assert(limitStat(10, 8, 50) == 8);          // losses untouched
    std::puts("limit tests passed");
    return 0;
}
