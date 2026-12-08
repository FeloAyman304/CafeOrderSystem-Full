#pragma once
#include <string>
#include "Beverages.h"
using namespace std;

// Factory Method pattern: Creator.
// It declares the factory method. The client asks a creator for a drink and never
// names the concrete class itself.
class DrinkFactory
{
public:
    virtual ~DrinkFactory() = default;
    virtual BeveragePtr createDrink(Money price) const = 0;
};

// Factory Method pattern: Concrete Creators.
// Each one overrides createDrink() to decide which class of drink is instantiated.
class EspressoFactory : public DrinkFactory
{
public:
    BeveragePtr createDrink(Money price) const override
    {
        return make_shared<Espresso>(price);
    }
};

class LatteFactory : public DrinkFactory
{
public:
    BeveragePtr createDrink(Money price) const override
    {
        return make_shared<Latte>(price);
    }
};

class TeaFactory : public DrinkFactory
{
public:
    BeveragePtr createDrink(Money price) const override
    {
        return make_shared<Tea>(price);
    }
};

// A drink the manager adds later has no class of its own, so this creator keeps the
// name from the menu row and passes it to SimpleDrink.
class SimpleDrinkFactory : public DrinkFactory
{
public:
    explicit SimpleDrinkFactory(string name) : name_(move(name)) {}

    BeveragePtr createDrink(Money price) const override
    {
        return make_shared<SimpleDrink>(name_, price);
    }
private:
    string name_;
};
