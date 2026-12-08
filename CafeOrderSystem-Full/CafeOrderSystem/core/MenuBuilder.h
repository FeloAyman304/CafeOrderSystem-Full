#pragma once
#include <string>
#include "AddOns.h"
#include "Beverages.h"
#include "DrinkFactory.h"
using namespace std;

// Client of the Factory Method pattern: it picks the creator for the name in the menu row
// and asks that creator for the drink (orderDrink()). It never names a concrete drink class.
inline BeveragePtr makeDrink(const string& name, Money price)
{
    if (name == "Espresso") return EspressoStore().orderDrink(price);
    if (name == "Latte")    return LatteStore().orderDrink(price);
    if (name == "Tea")      return TeaStore().orderDrink(price);
    return SimpleDrinkStore(name).orderDrink(price);
}

// Decorator pattern in use: wraps a drink in one more add-on. Calling it several times
// stacks the wrappers, so two of the same add-on give "... , Milk, Milk" (the double
// mocha of the lecture). The decorator adds its own text and its own price.
inline BeveragePtr decorate(BeveragePtr drink, const string& addOn, Money price)
{
    if (addOn == "Milk")       return make_shared<MilkDecorator>(move(drink), price);
    if (addOn == "Sugar")      return make_shared<SugarDecorator>(move(drink), price);
    if (addOn == "Caramel")    return make_shared<CaramelDecorator>(move(drink), price);
    if (addOn == "Extra Shot") return make_shared<ExtraShotDecorator>(move(drink), price);
    return make_shared<GenericAddOnDecorator>(move(drink), addOn, price);
}
