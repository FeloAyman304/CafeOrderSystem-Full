#pragma once
#include "IBeverage.h"
using namespace std;

// Decorator pattern: abstract Decorator.
// It IS-A IBeverage (inheritance) and it HAS-A IBeverage (the wrapped drink).
class BeverageDecorator : public IBeverage
{
public:
    explicit BeverageDecorator(BeveragePtr inner) : inner_(move(inner)) {}

    string description() const override { return inner_->description(); }
    Money cost() const override { return inner_->cost(); }

protected:
    BeveragePtr inner_;
};
