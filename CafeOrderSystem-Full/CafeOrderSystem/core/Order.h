#pragma once
#include <string>
#include <vector>
#include "IBeverage.h"
#include "Observer.h"
using namespace std;

enum class OrderStatus { Placed, Preparing, Ready, Completed };

inline const char* statusName(OrderStatus s)
{
    switch (s) {
    case OrderStatus::Placed:    return "Placed";
    case OrderStatus::Preparing: return "Preparing";
    case OrderStatus::Ready:     return "Ready";
    case OrderStatus::Completed: return "Completed";
    }
    return "Placed";
}

// A customer type with a fixed discount. Plain data read from the Discounts table
// (the admin can change it). It is only a percentage in a simple calculation, not a pattern.
struct CustomerType
{
    string name;
    int percentOff = 0;
};

// One customer order: a list of decorated drinks plus the discount of the customer type.
// It is also the subject of the Observer pattern: the status is the state that changes,
// and the parts of the screen that show the status are the observers.
class Order : public Subject
{
public:
    Order(int id, string customer, CustomerType type)
        : id_(id), customer_(move(customer)), type_(move(type)) {}

    // Observer pattern: the subject keeps the list and tells every observer.
    void registerObserver(Observer* o) override { observers_.push_back(o); }

    void removeObserver(Observer* o) override
    {
        for (size_t i = 0; i < observers_.size(); ++i)
            if (observers_[i] == o) { observers_.erase(observers_.begin() + i); return; }
    }

    void notifyObservers() override
    {
        for (Observer* o : observers_) o->update();
    }

    int id() const { return id_; }
    const string& customer() const { return customer_; }
    OrderStatus status() const { return status_; }
    void setStatus(OrderStatus s) { status_ = s; notifyObservers(); }

    const CustomerType& customerType() const { return type_; }
    void setCustomerType(CustomerType t) { type_ = move(t); }

    const vector<BeveragePtr>& items() const { return items_; }
    void addItem(BeveragePtr drink) { items_.push_back(move(drink)); }

    Money subtotal() const
    {
        Money sum = 0;
        for (const auto& i : items_) sum += i->cost();
        return sum;
    }

    // Discount applied to the subtotal, rounded to the nearest piastre.
    Money total() const
    {
        return (subtotal() * (100 - type_.percentOff) + 50) / 100;
    }

private:
    int id_;
    string customer_;
    CustomerType type_;
    OrderStatus status_ = OrderStatus::Placed;
    vector<BeveragePtr> items_;
    vector<Observer*> observers_;
};
