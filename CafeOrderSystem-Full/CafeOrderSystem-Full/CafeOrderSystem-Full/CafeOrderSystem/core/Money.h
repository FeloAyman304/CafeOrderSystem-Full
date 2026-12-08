#pragma once
#include <cstdio>
#include <string>
using namespace std;

// Money is kept as a whole number of piastres (1 EGP = 100), so adding prices
// never produces floating point rounding errors.
using Money = long long;

inline string formatMoney(Money piastres)
{
    char buf[48];
    snprintf(buf, sizeof buf, "%lld.%02lld", piastres / 100, piastres % 100);
    return buf;
}
