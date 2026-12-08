#pragma once
#include <string>
#include "Beverages.h"
using namespace std;

// Factory Method pattern: Creator.  (PizzaStore in the lecture)
// orderDrink() is the fixed framework method: written once here, it never changes.
// createDrink() is the factory method: pure virtual, so every subclass decides which
// drink class is instantiated. The client asks a store for a drink and never names a class.
class DrinkStore
{
public:
    virtual ~DrinkStore() = default;

    // Fixed framework method (orderPizza() in the lecture).
    BeveragePtr orderDrink(Money price)
    {
        BeveragePtr drink = createDrink(price);
        return drink;
    }

protected:
    // The factory method (createPizza() in the lecture).
    virtual BeveragePtr createDrink(Money price) = 0;
};

// Factory Method pattern: Concrete Creators.
// (NYPizzaStore and ChicagoPizzaStore in the lecture.) Each one overrides createDrink()
// and decides which class of drink is created.
class EspressoStore : public DrinkStore
{
public:
    BeveragePtr createDrink(Money price) override
    {
        return make_shared<Espresso>(price);
    }
};

class LatteStore : public DrinkStore
{
public:
    BeveragePtr createDrink(Money price) override
    {
        return make_shared<Latte>(price);
    }
};

class TeaStore : public DrinkStore
{
public:
    BeveragePtr createDrink(Money price) override
    {
        return make_shared<Tea>(price);
    }
};

// A drink the manager adds later has no class of its own, so this creator keeps the name
// from the menu row and passes it to SimpleDrink.
class SimpleDrinkStore : public DrinkStore
{
public:
    explicit SimpleDrinkStore(string name) : name_(move(name)) {}

    BeveragePtr createDrink(Money price) override
    {
        return make_shared<SimpleDrink>(name_, price);
    }

private:
    string name_;
};
