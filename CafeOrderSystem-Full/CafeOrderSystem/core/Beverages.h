#pragma once
#include <string>
#include "IBeverage.h"
using namespace std;

// Decorator pattern: Concrete Components (the base drinks).
// Each one sets its description in the constructor and returns its own cost(),
// exactly like Espresso and HouseBlend in the lecture. The price comes from the
// database row, so the admin can change a price without touching this code.

class Espresso : public Beverage
{
public:
    explicit Espresso(Money price) : price_(price)
    {
        description = "Espresso";
    }

    Money cost() override
    {
        return price_;
    }

private:
    Money price_;
};

class Latte : public Beverage
{
public:
    explicit Latte(Money price) : price_(price)
    {
        description = "Latte";
    }

    Money cost() override
    {
        return price_;
    }

private:
    Money price_;
};

class Tea : public Beverage
{
public:
    explicit Tea(Money price) : price_(price)
    {
        description = "Tea";
    }

    Money cost() override
    {
        return price_;
    }

private:
    Money price_;
};

// A drink the admin added in the database. It has no class of its own, so the name
// comes from the menu row instead of the constructor body.
class SimpleDrink : public Beverage
{
public:
    SimpleDrink(string name, Money price) : price_(price)
    {
        description = name;
    }

    Money cost() override
    {
        return price_;
    }

private:
    Money price_;
};
