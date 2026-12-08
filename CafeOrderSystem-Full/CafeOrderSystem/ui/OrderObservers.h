#pragma once
#include <msclr/gcroot.h>
#include "../Interop.h"
#include "../core/Order.h"
#include "UiKit.h"
using namespace std;
using namespace System::Windows::Forms;

// Observer pattern: the two concrete observers of the order status.
// They are the parts of the cashier screen that show the status, so they register with
// the order and the order calls update() on them when the status changes.
// The order is a native class, so the controls are held with gcroot.
class StatusBadgeObserver : public Observer
{
public:
    StatusBadgeObserver(Order* order, RoundButton^ badge) : order_(order), badge_(badge) {}

    void update() override
    {
        badge_->Text = L"Order #" + order_->id().ToString() + L"  -  " +
            toNet(statusName(order_->status()));
    }
private:
    Order* order_;
    msclr::gcroot<RoundButton^> badge_;
};

class ActivityListObserver : public Observer
{
public:
    ActivityListObserver(Order* order, ListBox^ notes) : order_(order), notes_(notes) {}

    void update() override
    {
        notes_->Items->Add(L"Order #" + order_->id().ToString() + L" (" +
            toNet(order_->customer()) + L")  -  " +
            toNet(statusName(order_->status())));
        notes_->TopIndex = notes_->Items->Count - 1;
    }
private:
    Order* order_;
    msclr::gcroot<ListBox^> notes_;
};
