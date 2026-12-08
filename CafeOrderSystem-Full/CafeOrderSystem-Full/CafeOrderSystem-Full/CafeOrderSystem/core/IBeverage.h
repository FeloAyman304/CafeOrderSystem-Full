#pragma once
#include <memory>
#include <string>
#include "Money.h"
using namespace std;

// Decorator pattern: Component.
// The common interface of a plain drink and of a drink wrapped in add-ons.
class IBeverage
{
public:
    virtual ~IBeverage() = default;
    virtual string description() const = 0;
    virtual Money cost() const = 0;
};

using BeveragePtr = shared_ptr<IBeverage>;
