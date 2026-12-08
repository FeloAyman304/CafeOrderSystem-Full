#pragma once
#include <string>
#include "AddOns.h"
#include "Beverages.h"
#include "DrinkFactory.h"
using namespace std;

// Turns a menu row from the database into objects.
// makeDrink() is the client of the Factory Method pattern: it picks the creator for the
// name in the row and asks it for the drink, so the class of the object is chosen by the
// creator and not by this function.
inline BeveragePtr makeDrink(const string& name, Money price)
{
    if (name == "Espresso") return EspressoFactory().createDrink(price);
    if (name == "Latte")    return LatteFactory().createDrink(price);
    if (name == "Tea")      return TeaFactory().createDrink(price);
    return SimpleDrinkFactory(name).createDrink(price);
}

// Wraps a drink in one more add-on. Calling it several times stacks the wrappers.
inline BeveragePtr decorate(BeveragePtr drink, const string& addOn, Money price)
{
    if (addOn == "Milk")       return make_shared<MilkDecorator>(move(drink), price);
    if (addOn == "Sugar")      return make_shared<SugarDecorator>(move(drink), price);
    if (addOn == "Caramel")    return make_shared<CaramelDecorator>(move(drink), price);
    if (addOn == "Extra Shot") return make_shared<ExtraShotDecorator>(move(drink), price);
    return make_shared<GenericAddOnDecorator>(move(drink), addOn, price);
}
