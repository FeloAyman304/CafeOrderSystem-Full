#pragma once
#include <string>
#include "BeverageDecorator.h"
using namespace std;

// Decorator pattern: Concrete Decorators (the add-ons).
// Each one wraps a Beverage, delegates to it first and then adds its own text and its own
// price, exactly like Mocha and Whip in the lecture. The price comes from the database row,
// so the admin can change it in the admin screen.

class MilkDecorator : public CondimentDecorator
{
public:
    MilkDecorator(BeveragePtr bev, Money price) : CondimentDecorator(move(bev)), price_(price) {}

    string getDescription() override
    {
        return beverage->getDescription() + ", Milk";
    }

    Money cost() override
    {
        return beverage->cost() + price_;
    }

private:
    Money price_;
};

class SugarDecorator : public CondimentDecorator
{
public:
    SugarDecorator(BeveragePtr bev, Money price) : CondimentDecorator(move(bev)), price_(price) {}

    string getDescription() override
    {
        return beverage->getDescription() + ", Sugar";
    }

    Money cost() override
    {
        return beverage->cost() + price_;
    }

private:
    Money price_;
};

class CaramelDecorator : public CondimentDecorator
{
public:
    CaramelDecorator(BeveragePtr bev, Money price) : CondimentDecorator(move(bev)), price_(price) {}

    string getDescription() override
    {
        return beverage->getDescription() + ", Caramel";
    }

    Money cost() override
    {
        return beverage->cost() + price_;
    }

private:
    Money price_;
};

class ExtraShotDecorator : public CondimentDecorator
{
public:
    ExtraShotDecorator(BeveragePtr bev, Money price) : CondimentDecorator(move(bev)), price_(price) {}

    string getDescription() override
    {
        return beverage->getDescription() + ", Extra Shot";
    }

    Money cost() override
    {
        return beverage->cost() + price_;
    }

private:
    Money price_;
};

// An add-on the admin added in the database. Same Decorator role, the name comes from the row.
class GenericAddOnDecorator : public CondimentDecorator
{
public:
    GenericAddOnDecorator(BeveragePtr bev, string name, Money price)
        : CondimentDecorator(move(bev)), name_(move(name)), price_(price) {
    }

    string getDescription() override
    {
        return beverage->getDescription() + ", " + name_;
    }

    Money cost() override
    {
        return beverage->cost() + price_;
    }

private:
    string name_;
    Money price_;
};
