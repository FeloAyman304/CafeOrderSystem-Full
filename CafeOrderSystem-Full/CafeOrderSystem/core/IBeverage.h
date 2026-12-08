#pragma once
#include <memory>
#include <string>
#include "Money.h"
using namespace std;

// Decorator pattern: Component.  (Beverage in the lecture)
// The abstract parent of every drink and of every add-on that wraps a drink.
// Same shape as the lecture: an inherited description, getDescription() and cost().
class Beverage
{
public:
    Beverage() { description = "Unknown Beverage"; }

    virtual string getDescription() { return description; }

    virtual Money cost() = 0;

    virtual ~Beverage() = default;

    string description;
};

// The lecture passes raw Beverage* around; here the wrappers are chained at runtime, so the
// chain owns its parts with shared_ptr. Same composition, no manual delete.
using BeveragePtr = shared_ptr<Beverage>;
