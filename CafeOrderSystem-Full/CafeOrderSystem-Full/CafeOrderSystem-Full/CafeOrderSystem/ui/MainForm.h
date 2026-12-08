#pragma once
#include <memory>
#include <vector>
#include "../Interop.h"
#include "../core/MenuBuilder.h"
#include "../core/Order.h"
#include "../data/MenuRepository.h"
#include "../data/OrderRepository.h"
#include "AdminForm.h"
#include "OrderObservers.h"
#include "UiKit.h"
using namespace std;

using namespace System::Collections::Generic;

// Native state of the cashier screen: the current order and the orders already closed.
struct CashierState
{
    unique_ptr<Order> order;
    vector<unique_ptr<Order>> history;
    int nextId = 1;
    int completedOrders = 0;
    Money revenue = 0;
};

// Main window. It is the client of the Decorator pattern: it builds a base drink with
// the Factory Method, wraps it in the add-ons the user ticked, and registers the two
// observers that react to a status change of the order.
ref class MainForm : public Form
{
public:
    MainForm(MenuRepository^ menu, OrderRepository^ orders) : menuRepo_(menu), orderRepo_(orders)
    {
        st_ = new CashierState();
        notesObs_ = nullptr;
        badgeObs_ = nullptr;
        Build();

        int completed = 0;
        long long revenue = 0;
        st_->nextId = orderRepo_->NextOrderId();
        orderRepo_->Summary(completed, revenue);
        st_->completedOrders = completed;
        st_->revenue = revenue;

        ReloadMenu();
        NewOrder();
    }

    ~MainForm() { this->!MainForm(); }
    !MainForm()
    {
        delete notesObs_; notesObs_ = nullptr;
        delete badgeObs_; badgeObs_ = nullptr;
        delete st_; st_ = nullptr;
    }

private:
    MenuRepository^ menuRepo_;
    OrderRepository^ orderRepo_;
    CashierState* st_;
    ActivityListObserver* notesObs_;
    StatusBadgeObserver* badgeObs_;

    List<MenuEntry^>^ drinks_;
    List<MenuEntry^>^ addOns_;
    List<DiscountEntry^>^ types_;

    ListBox^ lstDrinks_;
    CheckedListBox^ lstAddOns_;
    TextBox^ txtCustomer_;
    ComboBox^ cmbType_;
    ListView^ grid_;
    Label^ lblSubtotal_;
    Label^ lblPricing_;
    Label^ lblTotal_;
    RoundButton^ lblBadge_;
    ListBox^ lstNotes_;

    static Label^ Caption(String^ text, int x, int y, int w, float size, bool bold, Color fore)
    {
        return UiKit::MakeLabel(text, x, y, w, 22, size, bold, fore, Color::White);
    }

    // Card heading: bold title on the left, small caption on the right.
    static void Heading(Control^ card, String^ title, String^ caption, int y)
    {
        card->Controls->Add(Caption(title, 18, y, 150, 10.5f, true, UiKit::Text()));
        Label^ c = UiKit::MakeLabel(caption, card->Width - 18 - 150, y + 4, 150, 18, 8.0f, false, UiKit::Muted(), Color::White);
        c->TextAlign = ContentAlignment::TopRight;
        card->Controls->Add(c);
    }

    void Build()
    {
        Text = "Cafe Order System";
        ClientSize = System::Drawing::Size(1040, 700);
        MinimumSize = System::Drawing::Size(1056, 739);
        StartPosition = FormStartPosition::CenterScreen;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();

        // ---- header ----
        Panel^ header = gcnew Panel();
        header->BackColor = UiKit::Accent();
        header->Dock = DockStyle::Top;
        header->Height = 78;
        header->Width = ClientSize.Width;

        header->Controls->Add(UiKit::MakeLabel("Cafe Order System", 24, 8, 500, 38, 20.0f, true, Color::White, UiKit::Accent()));
        header->Controls->Add(UiKit::MakeLabel(
            L"Take custom drink orders  \u00b7  stack add-ons on any drink  \u00b7  see the price update",
            26, 48, 640, 22, 9.0f, false, Color::FromArgb(0xD7, 0xE0, 0xFF), UiKit::Accent()));

        RoundButton^ admin = Buttons::Make("Admin", 1040 - 24 - 200 - 12 - 96, 20, 96, 36);
        Buttons::OnHeader(admin);
        admin->Anchor = AnchorStyles::Top | AnchorStyles::Right;
        admin->Click += gcnew EventHandler(this, &MainForm::OnAdmin);
        header->Controls->Add(admin);

        lblBadge_ = Buttons::Make("", 1040 - 24 - 200, 20, 200, 36);
        Buttons::OnHeader(lblBadge_);
        lblBadge_->Static = true;
        lblBadge_->Cursor = Cursors::Default;
        lblBadge_->TabStop = false;
        lblBadge_->Anchor = AnchorStyles::Top | AnchorStyles::Right;
        header->Controls->Add(lblBadge_);

        AnchorStyles cardAnchor = AnchorStyles::Top | AnchorStyles::Bottom | AnchorStyles::Left;

        // ---- card 1: order entry ----
        RoundedPanel^ c1 = gcnew RoundedPanel();
        c1->Location = Point(24, 98);
        c1->Size = System::Drawing::Size(300, 578);
        c1->Anchor = cardAnchor;
        Heading(c1, "Base drink", "concrete component", 14);
        lstDrinks_ = gcnew ListBox();
        lstDrinks_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lstDrinks_->Location = Point(18, 44);
        lstDrinks_->Size = System::Drawing::Size(264, 110);
        lstDrinks_->IntegralHeight = false;
        c1->Controls->Add(lstDrinks_);
        Heading(c1, "Add-ons", "decorators", 166);
        lstAddOns_ = gcnew CheckedListBox();
        lstAddOns_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lstAddOns_->CheckOnClick = true;
        lstAddOns_->Location = Point(18, 196);
        lstAddOns_->Size = System::Drawing::Size(264, 170);
        lstAddOns_->IntegralHeight = false;
        c1->Controls->Add(lstAddOns_);
        c1->Controls->Add(Caption("Customer", 18, 378, 200, 10.5f, true, UiKit::Text()));
        txtCustomer_ = gcnew TextBox();
        txtCustomer_->Text = "Ahmed";
        txtCustomer_->Location = Point(18, 406);
        txtCustomer_->Size = System::Drawing::Size(264, 26);
        c1->Controls->Add(txtCustomer_);
        cmbType_ = gcnew ComboBox();
        cmbType_->DropDownStyle = ComboBoxStyle::DropDownList;
        cmbType_->Location = Point(18, 440);
        cmbType_->Size = System::Drawing::Size(264, 26);
        c1->Controls->Add(cmbType_);
        RoundButton^ bNew = Buttons::Make("New order", 18, 520, 128, 40);
        Buttons::Outlined(bNew);
        bNew->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        bNew->Click += gcnew EventHandler(this, &MainForm::OnNewOrder);
        RoundButton^ bAdd = Buttons::Make("Add to order", 154, 520, 128, 40);
        bAdd->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        bAdd->Click += gcnew EventHandler(this, &MainForm::OnAddToOrder);
        c1->Controls->Add(bNew);
        c1->Controls->Add(bAdd);
        Controls->Add(c1);

        // ---- card 2: current order ----
        RoundedPanel^ c2 = gcnew RoundedPanel();
        c2->Location = Point(344, 98);
        c2->Size = System::Drawing::Size(376, 578);
        c2->Anchor = cardAnchor;
        Heading(c2, "Current order", "description + cost()", 14);
        grid_ = gcnew ListView();
        grid_->View = View::Details;
        grid_->FullRowSelect = true;
        grid_->GridLines = false;
        grid_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        grid_->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        grid_->Columns->Add("ITEM", 250);
        grid_->Columns->Add("PRICE (EGP)", 88, HorizontalAlignment::Right);
        grid_->Location = Point(18, 44);
        grid_->Size = System::Drawing::Size(340, 410);
        grid_->Anchor = AnchorStyles::Top | AnchorStyles::Bottom | AnchorStyles::Left;
        c2->Controls->Add(grid_);
        lblSubtotal_ = UiKit::MakeLabel("", 18, 468, 340, 22, 10.0f, false, UiKit::Muted(), Color::White);
        lblPricing_ = UiKit::MakeLabel("", 18, 494, 340, 22, 10.0f, false, UiKit::Muted(), Color::White);
        lblTotal_ = UiKit::MakeLabel("", 18, 524, 340, 36, 18.0f, true, UiKit::Accent(), Color::White);
        lblSubtotal_->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        lblPricing_->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        lblTotal_->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        c2->Controls->Add(lblSubtotal_);
        c2->Controls->Add(lblPricing_);
        c2->Controls->Add(lblTotal_);
        Controls->Add(c2);

        // ---- card 3: status, notifications, actions ----
        RoundedPanel^ c3 = gcnew RoundedPanel();
        c3->Location = Point(740, 98);
        c3->Size = System::Drawing::Size(276, 578);
        c3->Anchor = cardAnchor;
        Heading(c3, "Order status", "", 14);
        c3->Controls->Add(StatusButton("Placed", 18, 44, OrderStatus::Placed, 0x88, 0x92, 0xA0));
        c3->Controls->Add(StatusButton("Preparing", 18 + 120, 44, OrderStatus::Preparing, 0xE8, 0xA3, 0x3D));
        c3->Controls->Add(StatusButton("Ready", 18, 88, OrderStatus::Ready, 0x2F, 0xA3, 0x6B));
        c3->Controls->Add(StatusButton("Completed", 18 + 120, 88, OrderStatus::Completed, 0x3B, 0x82, 0xF6));
        c3->Controls->Add(Caption("Activity", 18, 138, 200, 10.5f, true, UiKit::Text()));
        lstNotes_ = gcnew ListBox();
        lstNotes_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lstNotes_->HorizontalScrollbar = true;
        lstNotes_->IntegralHeight = false;
        lstNotes_->Location = Point(18, 166);
        lstNotes_->Size = System::Drawing::Size(240, 336);
        lstNotes_->Anchor = AnchorStyles::Top | AnchorStyles::Bottom | AnchorStyles::Left;
        c3->Controls->Add(lstNotes_);
        RoundButton^ bR = Buttons::Make("Print receipt", 18, 520, 116, 40);
        Buttons::Outlined(bR);
        bR->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        bR->Click += gcnew EventHandler(this, &MainForm::OnReceipt);
        RoundButton^ bE = Buttons::Make("End of day", 142, 520, 116, 40);
        bE->Anchor = AnchorStyles::Bottom | AnchorStyles::Left;
        bE->Click += gcnew EventHandler(this, &MainForm::OnEndOfDay);
        c3->Controls->Add(bR);
        c3->Controls->Add(bE);
        Controls->Add(c3);

        Controls->Add(header);   // added last so it docks on top
    }

    RoundButton^ StatusButton(String^ text, int x, int y, OrderStatus s, int r, int g, int b)
    {
        RoundButton^ btn = Buttons::Make(text, x, y, 116, 36);
        Buttons::Colored(btn, r, g, b);
        int code = static_cast<int>(s);
        btn->Tag = safe_cast<Object^>(code);
        btn->Click += gcnew EventHandler(this, &MainForm::OnStatus);
        return btn;
    }

    // ---- data -> screen ----
    void ReloadMenu()
    {
        try {
            drinks_ = menuRepo_->Drinks();
            addOns_ = menuRepo_->AddOns();
            types_ = menuRepo_->Discounts();
        } catch (Exception^ ex) {
            MessageBox::Show(this, ex->Message, "Menu", MessageBoxButtons::OK, MessageBoxIcon::Warning);
            return;
        }
        lstDrinks_->Items->Clear();
        for each (MenuEntry^ d in drinks_)
            lstDrinks_->Items->Add(d->Name + L"   \u00b7   " + egp(d->Price) + " EGP");
        if (lstDrinks_->Items->Count > 0) lstDrinks_->SelectedIndex = 0;

        lstAddOns_->Items->Clear();
        for each (MenuEntry^ a in addOns_)
            lstAddOns_->Items->Add(a->Name + "   (+" + egp(a->Price) + " EGP)", false);

        // Customer types come from the Discounts table. Keep the selection by name.
        String^ keep = nullptr;
        if (st_->order && cmbType_->SelectedIndex >= 0)
            keep = toNet(st_->order->customerType().name);
        cmbType_->SelectedIndexChanged -= gcnew EventHandler(this, &MainForm::OnTypeChanged);
        cmbType_->Items->Clear();
        for each (DiscountEntry^ t in types_) {
            String^ label = t->Percent > 0 ? t->Name + " (" + t->Percent.ToString() + "% off)" : t->Name;
            cmbType_->Items->Add(label);
        }
        int pick = types_->Count > 0 ? 0 : -1;
        if (keep != nullptr)
            for (int i = 0; i < types_->Count; ++i)
                if (types_[i]->Name == keep) pick = i;
        cmbType_->SelectedIndex = pick;
        cmbType_->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnTypeChanged);
        if (st_->order) ApplyTypeToOrder();
    }

    void Notify(String^ line)
    {
        lstNotes_->Items->Add(line);
        lstNotes_->TopIndex = lstNotes_->Items->Count - 1;
    }

    CustomerType SelectedType()
    {
        CustomerType t;
        int i = cmbType_->SelectedIndex;
        if (i >= 0 && i < types_->Count) {
            t.name = toStd(types_[i]->Name);
            t.percentOff = types_[i]->Percent;
        } else {
            t.name = "Regular";
            t.percentOff = 0;
        }
        return t;
    }

    void Save()
    {
        try {
            if (st_->order) orderRepo_->Save(st_->order.get());
        } catch (Exception^ ex) {
            MessageBox::Show(this, ex->Message, "Database", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
    }

    // ---- actions ----
    void NewOrder()
    {
        String^ name = txtCustomer_->Text->Trim();
        if (name->Length == 0) name = "Customer";
        if (st_->order) {
            // Observer pattern: the order that is finished keeps no observers.
            st_->order->removeObserver(notesObs_);
            st_->order->removeObserver(badgeObs_);
            st_->history.push_back(move(st_->order));
        }
        delete notesObs_;
        delete badgeObs_;
        st_->order.reset(new Order(st_->nextId++, toStd(name), SelectedType()));

        // Observer pattern: the two observers register with the new order, and from
        // here on the order tells them about every status change itself.
        notesObs_ = new ActivityListObserver(st_->order.get(), lstNotes_);
        badgeObs_ = new StatusBadgeObserver(st_->order.get(), lblBadge_);
        st_->order->registerObserver(notesObs_);
        st_->order->registerObserver(badgeObs_);
        st_->order->notifyObservers();

        Save();
        RefreshOrderView();
    }

    void AddToOrder()
    {
        int row = lstDrinks_->SelectedIndex;
        if (!st_->order || row < 0 || row >= drinks_->Count) return;

        // Decorator pattern in use: start with the base drink (concrete component) ...
        BeveragePtr drink = makeDrink(toStd(drinks_[row]->Name), drinks_[row]->Price);
        // ... and wrap it once for every ticked add-on (concrete decorators).
        for (int i = 0; i < lstAddOns_->Items->Count && i < addOns_->Count; ++i)
            if (lstAddOns_->GetItemChecked(i))
                drink = decorate(drink, toStd(addOns_[i]->Name), addOns_[i]->Price);

        st_->order->addItem(drink);
        Save();
        Notify("Added: " + toNet(drink->description()));
        for (int i = 0; i < lstAddOns_->Items->Count; ++i)
            lstAddOns_->SetItemChecked(i, false);
        RefreshOrderView();
    }

    void SetStatus(OrderStatus s)
    {
        if (!st_->order) return;
        bool wasCompleted = st_->order->status() == OrderStatus::Completed;
        st_->order->setStatus(s);
        if (s == OrderStatus::Completed && !wasCompleted) {
            ++st_->completedOrders;
            st_->revenue += st_->order->total();
        } else if (s != OrderStatus::Completed && wasCompleted) {
            --st_->completedOrders;
            st_->revenue -= st_->order->total();
        }
        Save();
        // The observers were told inside setStatus() and updated the badge and the list.
        RefreshOrderView();
    }

    void ApplyTypeToOrder()
    {
        if (!st_->order) return;
        bool wasCompleted = st_->order->status() == OrderStatus::Completed;
        if (wasCompleted) st_->revenue -= st_->order->total();
        st_->order->setCustomerType(SelectedType());
        if (wasCompleted) st_->revenue += st_->order->total();
        Save();
        RefreshOrderView();
    }

    void RefreshOrderView()
    {
        grid_->Items->Clear();
        if (!st_->order) return;
        for (const auto& i : st_->order->items()) {
            ListViewItem^ it = gcnew ListViewItem(toNet(i->description()));
            it->SubItems->Add(egp(i->cost()));
            grid_->Items->Add(it);
        }
        lblSubtotal_->Text = "Subtotal: " + egp(st_->order->subtotal()) + " EGP";
        lblPricing_->Text = "Pricing: " + toNet(st_->order->customerType().name) +
                            " (" + st_->order->customerType().percentOff.ToString() + "% off)";
        lblTotal_->Text = "Total  " + egp(st_->order->total()) + " EGP";
        // The badge is not set here: StatusBadgeObserver does it when the order notifies.
    }

    // ---- event handlers ----
    void OnNewOrder(Object^ sender, EventArgs^ e) { NewOrder(); }
    void OnAddToOrder(Object^ sender, EventArgs^ e) { AddToOrder(); }
    void OnTypeChanged(Object^ sender, EventArgs^ e) { ApplyTypeToOrder(); }

    void OnStatus(Object^ sender, EventArgs^ e)
    {
        int code = safe_cast<int>(safe_cast<Control^>(sender)->Tag);
        SetStatus(static_cast<OrderStatus>(code));
    }

    void OnReceipt(Object^ sender, EventArgs^ e)
    {
        if (!st_->order || st_->order->items().empty()) {
            MessageBox::Show(this, "Nothing on the order yet.", "Receipt", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        System::Text::StringBuilder^ sb = gcnew System::Text::StringBuilder();
        sb->AppendLine("Receipt - order #" + st_->order->id().ToString() + " (" + toNet(st_->order->customer()) + ")");
        sb->AppendLine();
        for (const auto& i : st_->order->items())
            sb->AppendLine(toNet(i->description()) + "   " + egp(i->cost()) + " EGP");
        sb->AppendLine();
        sb->AppendLine("Subtotal: " + egp(st_->order->subtotal()) + " EGP");
        sb->AppendLine("Pricing:  " + toNet(st_->order->customerType().name) +
                       " (" + st_->order->customerType().percentOff.ToString() + "% off)");
        sb->AppendLine("TOTAL:    " + egp(st_->order->total()) + " EGP");
        MessageBox::Show(this, sb->ToString(), "Receipt", MessageBoxButtons::OK, MessageBoxIcon::Information);
    }

    void OnEndOfDay(Object^ sender, EventArgs^ e)
    {
        int saved = 0;
        try { saved = orderRepo_->Count(); } catch (Exception^) {}
        MessageBox::Show(this,
            "Orders saved in the database: " + saved.ToString() +
            "\r\nCompleted orders: " + st_->completedOrders.ToString() +
            "\r\nTotal revenue: " + egp(st_->revenue) + " EGP",
            "End of day report", MessageBoxButtons::OK, MessageBoxIcon::Information);
    }

    void OnAdmin(Object^ sender, EventArgs^ e)
    {
        AdminForm^ dlg = gcnew AdminForm(menuRepo_);
        dlg->ShowDialog(this);
        ReloadMenu();
        Notify("Menu reloaded from the database.");
    }
};
