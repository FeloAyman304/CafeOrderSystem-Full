#pragma once
#include <string>
#include "IBeverage.h"
using namespace std;

// Decorator pattern: Concrete Components (the base drinks).
// The price is passed in from the database row, so the admin can change a price
// without touching this code or rebuilding the application.
class Espresso : public IBeverage
{
public:
    explicit Espresso(Money price) : price_(price) {}
    string description() const override { return "Espresso"; }
    Money cost() const override { return price_; }
private:
    Money price_;
};

class Latte : public IBeverage
{
public:
    explicit Latte(Money price) : price_(price) {}
    string description() const override { return "Latte"; }
    Money cost() const override { return price_; }
private:
    Money price_;
};

class Tea : public IBeverage
{
public:
    explicit Tea(Money price) : price_(price) {}
    string description() const override { return "Tea"; }
    Money cost() const override { return price_; }
private:
    Money price_;
};

// A drink the admin added in the database. It has no dedicated class.
class SimpleDrink : public IBeverage
{
public:
    SimpleDrink(string name, Money price) : name_(move(name)), price_(price) {}
    string description() const override { return name_; }
    Money cost() const override { return price_; }
private:
    string name_;
    Money price_;
};
