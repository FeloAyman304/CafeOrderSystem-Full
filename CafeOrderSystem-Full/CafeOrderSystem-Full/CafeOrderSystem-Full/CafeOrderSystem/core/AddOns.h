#pragma once
#include <string>
#include "BeverageDecorator.h"
using namespace std;

// Decorator pattern: Concrete Decorators (add-ons). Each one adds a single
// responsibility: its own text and its own price on top of the wrapped drink.
// The add-on price comes from the database row, so it is editable in the admin screen.
class MilkDecorator : public BeverageDecorator
{
public:
    MilkDecorator(BeveragePtr inner, Money price) : BeverageDecorator(move(inner)), price_(price) {}
    string description() const override { return inner_->description() + " + Milk"; }
    Money cost() const override { return inner_->cost() + price_; }
private:
    Money price_;
};

class SugarDecorator : public BeverageDecorator
{
public:
    SugarDecorator(BeveragePtr inner, Money price) : BeverageDecorator(move(inner)), price_(price) {}
    string description() const override { return inner_->description() + " + Sugar"; }
    Money cost() const override { return inner_->cost() + price_; }
private:
    Money price_;
};

class CaramelDecorator : public BeverageDecorator
{
public:
    CaramelDecorator(BeveragePtr inner, Money price) : BeverageDecorator(move(inner)), price_(price) {}
    string description() const override { return inner_->description() + " + Caramel"; }
    Money cost() const override { return inner_->cost() + price_; }
private:
    Money price_;
};

class ExtraShotDecorator : public BeverageDecorator
{
public:
    ExtraShotDecorator(BeveragePtr inner, Money price) : BeverageDecorator(move(inner)), price_(price) {}
    string description() const override { return inner_->description() + " + Extra Shot"; }
    Money cost() const override { return inner_->cost() + price_; }
private:
    Money price_;
};

// An add-on the admin added in the database. Same Decorator role, custom name and price.
class GenericAddOnDecorator : public BeverageDecorator
{
public:
    GenericAddOnDecorator(BeveragePtr inner, string name, Money price)
        : BeverageDecorator(move(inner)), name_(move(name)), price_(price) {}
    string description() const override { return inner_->description() + " + " + name_; }
    Money cost() const override { return inner_->cost() + price_; }
private:
    string name_;
    Money price_;
};
