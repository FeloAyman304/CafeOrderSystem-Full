#pragma once
#include <memory>
#include <vector>
#include "../Interop.h"
#include "../core/MenuBuilder.h"
#include "../core/DrinkFactory.h"
#include "../core/Order.h"
#include "../data/MenuRepository.h"
#include "../data/OrderRepository.h"
#include "AdminForm.h"
#include "OrderObservers.h"
#include "UiKit.h"
using namespace std;

using namespace System::Collections::Generic;

// One line of the current order as the cashier entered it: a drink, how many of it, and
// how many of each add-on go on every one of those drinks. The order is built from these
// lines with the Factory Method and the Decorator, so editing a line just rebuilds the order.
struct AddOnSpec
{
    string name;
    Money price = 0;
    int qty = 1;
};

struct LineSpec
{
    string drink;
    Money price = 0;
    int qty = 1;
    vector<AddOnSpec> addons;   // the extras of this drink line, applied to every unit
};

// One drink of a line: made by the Factory Method, then wrapped once per add-on by the
// Decorator. The extras belong to the drink line itself, so a line of quantity 2 gives two
// decorated drinks and the extras are counted on each unit.
inline BeveragePtr buildLine(const LineSpec& ls)
{
    BeveragePtr drink = makeDrink(ls.drink, ls.price);
    for (const auto& a : ls.addons)
        for (int k = 0; k < a.qty; ++k)
            drink = decorate(drink, a.name, a.price);
    return drink;
}

// Only used when the order has no drink at all: an extras-only line. It is a base component
// ("Extra", price 0) wrapped once per add-on with decorate(), so the decorator still does the
// work. Two of the same add-on give "Extra, Milk, Milk", like the double mocha in the lecture.
inline BeveragePtr buildExtra(const AddOnSpec& a)
{
    BeveragePtr line = SimpleDrinkStore("Extra").orderDrink(0);
    for (int k = 0; k < a.qty; ++k)
        line = decorate(line, a.name, a.price);
    return line;
}

// A small window that lists the extras of one line of the current order, each with its price,
// so the cashier can remove a single extra instead of the whole line. It only reports which row
// was removed; MainForm rebuilds the drink with the decorator chain from the extras that remain.
//
// Layout: one root TableLayoutPanel with two rows, the brown band (fixed 84 px) and the card
// (the rest). Nothing is docked on top of anything else, so the band can never cover the list at
// any window size. The band holds its own grid (title row + line text row) with padding, so the
// text cannot spill over the list either.
ref class ExtrasDialog : public Form
{
public:
    int Removed;   // index in the line's add-ons, -1 when nothing was removed

    ExtrasDialog(String^ lineText, List<String^>^ names, List<String^>^ prices)
    {
        Removed = -1;
        Text = "Extras on this line";
        ClientSize = System::Drawing::Size(580, 470);
        StartPosition = FormStartPosition::CenterParent;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();
        MinimizeBox = false;
        MaximizeBox = false;
        ShowInTaskbar = false;
        // No window caption: the brown band is the title, so there is no second copy of the
        // text and no title bar to sit over the rows.
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;

        TableLayoutPanel^ root = Lay::Grid(UiKit::PageBack());
        root->Padding = System::Windows::Forms::Padding(0);
        Lay::Col(root, true, 100.0f);
        Lay::Row(root, false, 84.0f);    // 0: the brown band
        Lay::Row(root, true, 100.0f);    // 1: the card

        // ---- band ----
        Panel^ band = gcnew Panel();
        band->Dock = DockStyle::Fill;
        band->BackColor = UiKit::Accent();
        band->Margin = System::Windows::Forms::Padding(0);
        TableLayoutPanel^ bt = Lay::Grid(UiKit::Accent());
        Lay::Col(bt, true, 100.0f);
        Lay::Row(bt, false, 38.0f);
        Lay::Row(bt, false, 24.0f);
        bt->Padding = System::Windows::Forms::Padding(22, 12, 22, 10);   // 12 + 38 + 24 + 10 = 84
        Label^ title = UiKit::MakeLabel("Extras on this line", 0, 0, 10, 10, 16.0f, true, UiKit::OnHeader(), UiKit::Accent());
        title->AutoSize = false;
        title->Dock = DockStyle::Fill;
        title->TextAlign = ContentAlignment::MiddleLeft;
        title->Margin = System::Windows::Forms::Padding(0);
        Label^ subtitle = UiKit::MakeLabel(lineText, 0, 0, 10, 10, 9.5f, false, Color::FromArgb(0xE9, 0xD8, 0xC6), UiKit::Accent());
        subtitle->AutoSize = false;
        subtitle->Dock = DockStyle::Fill;
        subtitle->TextAlign = ContentAlignment::MiddleLeft;
        subtitle->Margin = System::Windows::Forms::Padding(0);
        bt->Controls->Add(title, 0, 0);
        bt->Controls->Add(subtitle, 0, 1);
        band->Controls->Add(bt);
        root->Controls->Add(band, 0, 0);

        // ---- card ----
        RoundedPanel^ card = gcnew RoundedPanel();
        card->Dock = DockStyle::Fill;
        card->Margin = System::Windows::Forms::Padding(16, 14, 16, 14);
        card->Padding = System::Windows::Forms::Padding(18, 14, 18, 16);

        TableLayoutPanel^ t = Lay::Grid(UiKit::Card());
        Lay::Col(t, true, 100.0f);
        Lay::Row(t, true, 100.0f);       // 0: the list, takes what is left
        Lay::Row(t, false, 26.0f);       // 1: the hint
        Lay::Row(t, false, 52.0f);       // 2: the buttons

        list_ = gcnew ListView();
        list_->View = View::Details;
        list_->FullRowSelect = true;
        list_->MultiSelect = false;
        list_->HideSelection = false;
        list_->GridLines = false;
        list_->Scrollable = true;
        list_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        list_->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        list_->Font = UiKit::Font(10.5f, false);
        list_->Columns->Add("EXTRA", 330);
        list_->Columns->Add("PRICE (EGP)", 160, HorizontalAlignment::Right);
        list_->Dock = DockStyle::Fill;
        list_->Margin = System::Windows::Forms::Padding(0, 4, 0, 6);
        for (int i = 0; i < names->Count; ++i) {
            ListViewItem^ it = gcnew ListViewItem(names[i]);
            it->SubItems->Add(prices[i]);
            list_->Items->Add(it);
        }
        if (list_->Items->Count > 0) list_->Items[0]->Selected = true;
        t->Controls->Add(list_, 0, 0);

        String^ hint = "No extras on this line yet. Add them from the Extras section.";
        if (names->Count > 0)
            hint = "Pick an extra, then press Remove extra. The line and the total are recalculated.";
        t->Controls->Add(Lay::Hint(hint), 0, 1);

        TableLayoutPanel^ bar = Lay::Grid(UiKit::Card());
        Lay::Row(bar, true, 100.0f);
        Lay::Col(bar, true, 60.0f);
        Lay::Col(bar, true, 40.0f);
        RoundButton^ remove = Buttons::Make("Remove extra", 0, 0, 120, 40);
        Buttons::Colored(remove, 0xB0, 0x48, 0x3C);
        Lay::Stretch(remove, 4);
        remove->Click += gcnew EventHandler(this, &ExtrasDialog::OnRemove);
        RoundButton^ close = Buttons::Make("Close", 0, 0, 100, 40);
        Buttons::Outlined(close);
        Lay::Stretch(close, 4);
        close->Click += gcnew EventHandler(this, &ExtrasDialog::OnClose);
        bar->Controls->Add(remove, 0, 0);
        bar->Controls->Add(close, 1, 0);
        t->Controls->Add(bar, 0, 2);

        card->Controls->Add(t);
        root->Controls->Add(card, 0, 1);

        Controls->Add(root);
        CancelButton = close;
    }

private:
    ListView^ list_;

    void OnRemove(Object^ sender, EventArgs^ e)
    {
        if (list_->SelectedIndices->Count == 0) {
            StyledDialog::Info(this, "Extras", "Pick an extra in the list first.");
            return;
        }
        Removed = list_->SelectedIndices[0];
        DialogResult = System::Windows::Forms::DialogResult::OK;
        Close();
    }

    void OnClose(Object^ sender, EventArgs^ e)
    {
        DialogResult = System::Windows::Forms::DialogResult::Cancel;
        Close();
    }
};

// Where the three patterns are used on this screen:
//   Factory Method (core/DrinkFactory.h + core/MenuBuilder.h): makeDrink() asks the creator of
//     the drink's name for the object, so this screen never names Espresso, Latte or Tea.
//     Used by buildLine() for every drink line and by buildExtra() for the base of an extra.
//   Decorator (core/AddOns.h + core/MenuBuilder.h): decorate() wraps a component in an add-on,
//     and the wrapper adds its own text and its own price. Used by buildLine() for the extras
//     of a drink line (one wrapper per add-on, so "Latte, Milk") and by buildExtra() for the
//     fallback line when the order has no drink.
//   Observer (core/Observer.h + ui/OrderObservers.h): Order is the Subject; the status badge and
//     the activity list are the observers, registered in NewOrder()/RebuildOrderAs() and told
//     about every status change by Order::setStatus().
// Native state of the cashier screen: the current order and the orders already closed.
struct CashierState
{
    unique_ptr<Order> order;
    vector<unique_ptr<Order>> history;
    vector<LineSpec> lines;
    vector<AddOnSpec> extras;   // only for an order with no drink (fallback line)
    bool confirmed = false;     // the order is only saved and tracked after Confirm order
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
    Panel^ addOnPanel_;
    List<NumericUpDown^>^ addOnQty_;
    NumericUpDown^ nudQty_;
    ComboBox^ cmbExtraTarget_;
    CheckBox^ chkAuto_;
    RoundButton^ bConfirm_;
    System::Windows::Forms::Timer^ tick_;
    TextBox^ txtCustomer_;
    ComboBox^ cmbType_;
    ListView^ grid_;
    Label^ lblSubtotal_;
    Label^ lblPricing_;
    Label^ lblTotal_;
    RoundButton^ lblBadge_;
    ListBox^ lstNotes_;
    ToolTip^ tips_;
    cli::array<RoundButton^>^ statusBtns_;

    static Label^ Caption(String^ text, int x, int y, int w, float size, bool bold, Color fore)
    {
        return UiKit::MakeLabel(text, x, y, w, 22, size, bold, fore, UiKit::Card());
    }

    // Card heading: bold title on the left, small caption on the right.
    static void Heading(Control^ card, String^ title, String^ caption, int y)
    {
        card->Controls->Add(Caption(title, 18, y, 150, 10.5f, true, UiKit::Text()));
        Label^ c = UiKit::MakeLabel(caption, card->Width - 18 - 150, y + 4, 150, 18, 8.0f, false, UiKit::Muted(), UiKit::Card());
        c->TextAlign = ContentAlignment::TopRight;
        card->Controls->Add(c);
    }

    void Build()
    {
        Text = "Cafe Order System";
        ClientSize = System::Drawing::Size(1240, 780);
        MinimumSize = System::Drawing::Size(1040, 720);
        StartPosition = FormStartPosition::CenterScreen;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();
        tips_ = gcnew ToolTip();

        // ---- header ----
        Panel^ header = gcnew Panel();
        header->BackColor = UiKit::Accent();
        header->Dock = DockStyle::Top;
        header->Height = 84;
        header->Width = ClientSize.Width;

        header->Controls->Add(UiKit::MakeLabel("Cafe Order System", 24, 12, 520, 40, 22.0f, true, UiKit::OnHeader(), UiKit::Accent()));
        header->Controls->Add(UiKit::MakeLabel(
            L"1. Pick a drink   \u00b7   2. Add extras   \u00b7   3. Enter the customer   \u00b7   4. Track the order",
            26, 54, 720, 22, 10.0f, false, Color::FromArgb(0xE9, 0xD8, 0xC6), UiKit::Accent()));

        RoundButton^ admin = Buttons::Make("Admin", ClientSize.Width - 24 - 220 - 12 - 96, 24, 96, 36);
        Buttons::OnHeader(admin);
        admin->Anchor = AnchorStyles::Top | AnchorStyles::Right;
        admin->Click += gcnew EventHandler(this, &MainForm::OnAdmin);
        tips_->SetToolTip(admin, "Edit the menu, prices and discounts, or delete saved orders");
        header->Controls->Add(admin);

        lblBadge_ = Buttons::Make("", ClientSize.Width - 24 - 220, 24, 220, 36);
        Buttons::OnHeader(lblBadge_);
        lblBadge_->Static = true;
        lblBadge_->Cursor = Cursors::Default;
        lblBadge_->TabStop = false;
        lblBadge_->Anchor = AnchorStyles::Top | AnchorStyles::Right;
        header->Controls->Add(lblBadge_);

        // ---- three cards in a grid: they grow and shrink with the window ----
        TableLayoutPanel^ root = Lay::Grid(UiKit::PageBack());
        root->Padding = System::Windows::Forms::Padding(16, 12, 16, 12);
        Lay::Col(root, true, 38.0f);
        Lay::Col(root, true, 30.0f);
        Lay::Col(root, true, 32.0f);
        Lay::Row(root, true, 100.0f);

        // ---- card 1: order entry ----
        RoundedPanel^ c1 = Lay::Card();
        TableLayoutPanel^ t1 = Lay::Grid(UiKit::Card());
        Lay::Col(t1, true, 100.0f);
        Lay::Row(t1, false, 30.0f);    // 0 title
        Lay::Row(t1, false, 22.0f);    // 1 hint
        Lay::Row(t1, true, 56.0f);     // 2 drinks
        Lay::Row(t1, false, 46.0f);    // 3 quantity + Add drink
        Lay::Row(t1, false, 34.0f);    // 4 extras title
        Lay::Row(t1, true, 44.0f);     // 5 extras
        Lay::Row(t1, false, 46.0f);    // 6 Add extras
        Lay::Row(t1, false, 34.0f);    // 7 customer title
        Lay::Row(t1, false, 40.0f);    // 8 name
        Lay::Row(t1, false, 40.0f);    // 9 type
        t1->Controls->Add(Lay::Title("1   Pick a drink"), 0, 0);
        t1->Controls->Add(Lay::Hint("Click a drink, set how many, then press Add drink"), 0, 1);

        lstDrinks_ = gcnew ListBox();
        lstDrinks_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lstDrinks_->Font = UiKit::Font(11.0f, false);
        lstDrinks_->DrawMode = DrawMode::OwnerDrawFixed;
        lstDrinks_->ItemHeight = 34;
        lstDrinks_->IntegralHeight = false;
        lstDrinks_->Dock = DockStyle::Fill;
        lstDrinks_->Margin = System::Windows::Forms::Padding(0, 4, 0, 4);
        lstDrinks_->DrawItem += gcnew DrawItemEventHandler(this, &MainForm::OnDrawDrink);
        t1->Controls->Add(lstDrinks_, 0, 2);

        TableLayoutPanel^ q = Lay::Grid(UiKit::Card());
        Lay::Row(q, true, 100.0f);
        Lay::Col(q, true, 100.0f);
        Lay::Col(q, false, 84.0f);
        Lay::Col(q, false, 120.0f);
        q->Controls->Add(Lay::Text("How many?", 10.5f, false, UiKit::Text()), 0, 0);
        nudQty_ = gcnew NumericUpDown();
        nudQty_->Minimum = Decimal(1);
        nudQty_->Maximum = Decimal(50);
        nudQty_->Value = Decimal(1);
        nudQty_->Font = UiKit::Font(11.0f, false);
        nudQty_->TextAlign = HorizontalAlignment::Center;
        nudQty_->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        q->Controls->Add(nudQty_, 1, 0);
        RoundButton^ bAddDrink = Buttons::Make("Add drink", 0, 0, 100, 36);
        Lay::Stretch(bAddDrink, 4);
        bAddDrink->Click += gcnew EventHandler(this, &MainForm::OnAddDrink);
        tips_->SetToolTip(bAddDrink, "Add the selected drink to the order");
        q->Controls->Add(bAddDrink, 2, 0);
        t1->Controls->Add(q, 0, 3);

        t1->Controls->Add(Lay::Title("2   Extras (they wrap the drink you pick)"), 0, 4);
        addOnPanel_ = gcnew Panel();
        addOnPanel_->AutoScroll = true;
        addOnPanel_->BackColor = UiKit::Card();
        addOnPanel_->Dock = DockStyle::Fill;
        addOnPanel_->Margin = System::Windows::Forms::Padding(0, 4, 0, 4);
        t1->Controls->Add(addOnPanel_, 0, 5);
        TableLayoutPanel^ ex = Lay::Grid(UiKit::Card());
        Lay::Row(ex, true, 100.0f);
        Lay::Col(ex, true, 100.0f);
        Lay::Col(ex, false, 130.0f);
        cmbExtraTarget_ = gcnew ComboBox();
        cmbExtraTarget_->DropDownStyle = ComboBoxStyle::DropDownList;
        cmbExtraTarget_->Font = UiKit::Font(10.5f, false);
        cmbExtraTarget_->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        tips_->SetToolTip(cmbExtraTarget_, "The drink line these extras go on (per unit)");
        ex->Controls->Add(cmbExtraTarget_, 0, 0);
        RoundButton^ bAddExtras = Buttons::Make("Add extras", 0, 0, 120, 36);
        Buttons::Outlined(bAddExtras);
        Lay::Stretch(bAddExtras, 4);
        bAddExtras->Click += gcnew EventHandler(this, &MainForm::OnAddExtras);
        tips_->SetToolTip(bAddExtras, "Wrap the drink line above in the extras with a number above 0");
        ex->Controls->Add(bAddExtras, 1, 0);
        t1->Controls->Add(ex, 0, 6);

        t1->Controls->Add(Lay::Title("3   Customer"), 0, 7);
        txtCustomer_ = gcnew TextBox();
        txtCustomer_->Text = "Ahmed";
        txtCustomer_->Font = UiKit::Font(11.0f, false);
        txtCustomer_->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        tips_->SetToolTip(txtCustomer_, "Customer name");
        t1->Controls->Add(txtCustomer_, 0, 8);
        cmbType_ = gcnew ComboBox();
        cmbType_->DropDownStyle = ComboBoxStyle::DropDownList;
        cmbType_->Font = UiKit::Font(11.0f, false);
        cmbType_->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        tips_->SetToolTip(cmbType_, "Customer type (sets the discount)");
        t1->Controls->Add(cmbType_, 0, 9);
        c1->Controls->Add(t1);
        root->Controls->Add(c1, 0, 0);

        // ---- card 2: current order ----
        RoundedPanel^ c2 = Lay::Card();
        TableLayoutPanel^ t2 = Lay::Grid(UiKit::Card());
        Lay::Col(t2, true, 100.0f);
        Lay::Row(t2, false, 30.0f);    // 0 title
        Lay::Row(t2, false, 22.0f);    // 1 hint
        Lay::Row(t2, true, 100.0f);    // 2 items
        Lay::Row(t2, false, 46.0f);    // 3 edit buttons
        Lay::Row(t2, false, 28.0f);    // 4 subtotal
        Lay::Row(t2, false, 28.0f);    // 5 pricing
        Lay::Row(t2, false, 50.0f);    // 6 total
        Lay::Row(t2, false, 58.0f);    // 7 New order + Confirm order
        t2->Controls->Add(Lay::Title("Current order"), 0, 0);
        t2->Controls->Add(Lay::Hint("Click a line to see its extras. Use -1 / +1 / Remove line, then Confirm order."), 0, 1);
        grid_ = gcnew ListView();
        grid_->View = View::Details;
        grid_->FullRowSelect = true;
        grid_->GridLines = false;
        grid_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        grid_->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        grid_->Font = UiKit::Font(10.5f, false);
        grid_->Columns->Add("ITEM", 230);
        grid_->Columns->Add("PRICE (EGP)", 100, HorizontalAlignment::Right);
        grid_->Dock = DockStyle::Fill;
        grid_->Margin = System::Windows::Forms::Padding(0, 4, 0, 8);
        grid_->Resize += gcnew EventHandler(this, &MainForm::OnGridResize);
        grid_->MouseClick += gcnew MouseEventHandler(this, &MainForm::OnGridClick);
        t2->Controls->Add(grid_, 0, 2);
        lblSubtotal_ = Lay::Text("", 10.5f, false, UiKit::Muted());
        lblPricing_ = Lay::Text("", 10.5f, false, UiKit::Muted());
        lblTotal_ = Lay::Text("", 20.0f, true, UiKit::Accent());
        TableLayoutPanel^ eb = Lay::Grid(UiKit::Card());
        Lay::Row(eb, true, 100.0f);
        Lay::Col(eb, true, 30.0f);
        Lay::Col(eb, true, 30.0f);
        Lay::Col(eb, true, 40.0f);
        RoundButton^ bMinus = Buttons::Make(L"\u2212 1", 0, 0, 60, 34);
        Buttons::Outlined(bMinus);
        bMinus->Click += gcnew EventHandler(this, &MainForm::OnQtyMinus);
        tips_->SetToolTip(bMinus, "One less of the selected line");
        RoundButton^ bPlus = Buttons::Make("+ 1", 0, 0, 60, 34);
        Buttons::Outlined(bPlus);
        bPlus->Click += gcnew EventHandler(this, &MainForm::OnQtyPlus);
        tips_->SetToolTip(bPlus, "One more of the selected line");
        RoundButton^ bRemove = Buttons::Make("Remove line", 0, 0, 80, 34);
        Buttons::Colored(bRemove, 0xD6, 0x45, 0x45);
        bRemove->Click += gcnew EventHandler(this, &MainForm::OnRemoveLine);
        tips_->SetToolTip(bRemove, "Delete the selected line from the order");
        Lay::Stretch(bMinus, 4);
        Lay::Stretch(bPlus, 4);
        Lay::Stretch(bRemove, 4);
        eb->Controls->Add(bMinus, 0, 0);
        eb->Controls->Add(bPlus, 1, 0);
        eb->Controls->Add(bRemove, 2, 0);
        t2->Controls->Add(eb, 0, 3);
        t2->Controls->Add(lblSubtotal_, 0, 4);
        t2->Controls->Add(lblPricing_, 0, 5);
        t2->Controls->Add(lblTotal_, 0, 6);
        TableLayoutPanel^ cb = Lay::Grid(UiKit::Card());
        Lay::Row(cb, true, 100.0f);
        Lay::Col(cb, true, 38.0f);
        Lay::Col(cb, true, 62.0f);
        RoundButton^ bNew = Buttons::Make("New order", 0, 0, 80, 44);
        Buttons::Outlined(bNew);
        bNew->Click += gcnew EventHandler(this, &MainForm::OnNewOrder);
        tips_->SetToolTip(bNew, "Throw away this order and start a new one");
        bConfirm_ = Buttons::Make("Confirm order", 0, 0, 80, 44);
        bConfirm_->Click += gcnew EventHandler(this, &MainForm::OnConfirm);
        tips_->SetToolTip(bConfirm_, "Create the order. The status then moves on by itself.");
        Lay::Stretch(bNew, 4);
        Lay::Stretch(bConfirm_, 4);
        cb->Controls->Add(bNew, 0, 0);
        cb->Controls->Add(bConfirm_, 1, 0);
        t2->Controls->Add(cb, 0, 7);
        c2->Controls->Add(t2);
        root->Controls->Add(c2, 1, 0);

        // ---- card 3: status, notifications, actions ----
        RoundedPanel^ c3 = Lay::Card();
        TableLayoutPanel^ t3 = Lay::Grid(UiKit::Card());
        Lay::Col(t3, true, 100.0f);
        Lay::Row(t3, false, 30.0f);    // 0 title
        Lay::Row(t3, false, 22.0f);    // 1 hint
        Lay::Row(t3, false, 104.0f);   // 2 status buttons
        Lay::Row(t3, false, 30.0f);    // 3 auto checkbox
        Lay::Row(t3, false, 34.0f);    // 4 activity title
        Lay::Row(t3, true, 100.0f);    // 5 activity list
        Lay::Row(t3, false, 56.0f);    // 6 buttons
        t3->Controls->Add(Lay::Title("4   Order status"), 0, 0);
        t3->Controls->Add(Lay::Hint("The ticked one is the current status"), 0, 1);

        TableLayoutPanel^ sg = Lay::Grid(UiKit::Card());
        Lay::Col(sg, true, 50.0f);
        Lay::Col(sg, true, 50.0f);
        Lay::Row(sg, true, 50.0f);
        Lay::Row(sg, true, 50.0f);
        statusBtns_ = gcnew cli::array<RoundButton^>(4);
        statusBtns_[0] = StatusButton("Placed", OrderStatus::Placed, 0x9C, 0x8B, 0x7A);
        statusBtns_[1] = StatusButton("Preparing", OrderStatus::Preparing, 0xC0, 0x8A, 0x4E);
        statusBtns_[2] = StatusButton("Ready", OrderStatus::Ready, 0x6E, 0x8A, 0x5E);
        statusBtns_[3] = StatusButton("Completed", OrderStatus::Completed, 0x4F, 0x6B, 0x46);
        sg->Controls->Add(statusBtns_[0], 0, 0);
        sg->Controls->Add(statusBtns_[1], 1, 0);
        sg->Controls->Add(statusBtns_[2], 0, 1);
        sg->Controls->Add(statusBtns_[3], 1, 1);
        t3->Controls->Add(sg, 0, 2);

        chkAuto_ = gcnew CheckBox();
        chkAuto_->Text = "Change status automatically every 5 seconds";
        chkAuto_->Checked = true;
        chkAuto_->Font = UiKit::Font(9.5f, false);
        chkAuto_->ForeColor = UiKit::Muted();
        chkAuto_->BackColor = UiKit::Card();
        chkAuto_->Dock = DockStyle::Fill;
        chkAuto_->Margin = System::Windows::Forms::Padding(0);
        t3->Controls->Add(chkAuto_, 0, 3);
        t3->Controls->Add(Lay::Title("Activity"), 0, 4);
        lstNotes_ = gcnew ListBox();
        lstNotes_->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lstNotes_->Font = UiKit::Font(10.0f, false);
        lstNotes_->HorizontalScrollbar = true;
        lstNotes_->IntegralHeight = false;
        lstNotes_->Dock = DockStyle::Fill;
        lstNotes_->Margin = System::Windows::Forms::Padding(0, 4, 0, 4);
        t3->Controls->Add(lstNotes_, 0, 5);

        TableLayoutPanel^ b3 = Lay::Grid(UiKit::Card());
        Lay::Row(b3, true, 100.0f);
        Lay::Col(b3, true, 50.0f);
        Lay::Col(b3, true, 50.0f);
        RoundButton^ bR = Buttons::Make("Print receipt", 0, 0, 80, 40);
        Buttons::Outlined(bR);
        bR->Click += gcnew EventHandler(this, &MainForm::OnReceipt);
        tips_->SetToolTip(bR, "Show the receipt of the current order");
        RoundButton^ bE = Buttons::Make("End of day", 0, 0, 80, 40);
        bE->Click += gcnew EventHandler(this, &MainForm::OnEndOfDay);
        tips_->SetToolTip(bE, "Show today's totals: completed orders and revenue");
        Lay::Stretch(bR, 4);
        Lay::Stretch(bE, 4);
        b3->Controls->Add(bR, 0, 0);
        b3->Controls->Add(bE, 1, 0);
        t3->Controls->Add(b3, 0, 6);
        c3->Controls->Add(t3);
        root->Controls->Add(c3, 2, 0);

        Controls->Add(root);
        Controls->Add(header);   // added last so it docks on top

        // The status of the current order moves on by itself every 5 seconds.
        tick_ = gcnew System::Windows::Forms::Timer();
        tick_->Interval = 5000;
        tick_->Tick += gcnew EventHandler(this, &MainForm::OnTick);   // started by Confirm order
    }

    void OnTick(Object^ sender, EventArgs^ e)
    {
        if (!chkAuto_->Checked || !st_->order || !st_->confirmed) return;
        OrderStatus s = st_->order->status();
        if (s == OrderStatus::Placed) SetStatus(OrderStatus::Preparing);
        else if (s == OrderStatus::Preparing) SetStatus(OrderStatus::Ready);
        else if (s == OrderStatus::Ready) SetStatus(OrderStatus::Completed);
    }

    RoundButton^ StatusButton(String^ text, OrderStatus s, int r, int g, int b)
    {
        RoundButton^ btn = Buttons::Make(text, 0, 0, 100, 40);
        Buttons::Colored(btn, r, g, b);
        Lay::Stretch(btn, 4);
        btn->Name = text;   // the plain name; a tick is put in front of the current status
        int code = static_cast<int>(s);
        btn->Tag = safe_cast<Object^>(code);
        btn->Click += gcnew EventHandler(this, &MainForm::OnStatus);
        return btn;
    }

    // Owner drawn row of the drink list: taller rows and a light blue highlight.
    void OnDrawDrink(Object^ sender, DrawItemEventArgs^ e)
    {
        if (e->Index < 0) return;
        ListBox^ lb = safe_cast<ListBox^>(sender);
        bool sel = (e->State & DrawItemState::Selected) == DrawItemState::Selected;
        SolidBrush back(sel ? UiKit::SoftFill() : UiKit::Card());
        e->Graphics->FillRectangle(% back, e->Bounds);
        String^ s = safe_cast<String^>(lb->Items[e->Index]);
        System::Drawing::Rectangle r(e->Bounds.X + 10, e->Bounds.Y, e->Bounds.Width - 10, e->Bounds.Height);
        TextRenderer::DrawText(e->Graphics, s, lb->Font, r, sel ? UiKit::Accent() : UiKit::Text(),
            TextFormatFlags::Left | TextFormatFlags::VerticalCenter | TextFormatFlags::SingleLine | TextFormatFlags::EndEllipsis);
    }

    // Clicking a line of the current order opens the list of that line's extras, so a single
    // extra can be removed. The line is rebuilt from the extras that remain, through the
    // decorator chain, so the price and the total follow.
    void OnGridClick(Object^ sender, MouseEventArgs^ e)
    {
        if (!st_->order) return;
        ListViewHitTestInfo^ hit = grid_->HitTest(e->Location);
        if (hit->Item == nullptr) return;
        int i = hit->Item->Index;
        if (i < 0 || i >= static_cast<int>(st_->lines.size())) return;   // an extras-only line: use Remove line
        if (!CanEdit()) return;

        LineSpec& ls = st_->lines[i];
        List<String^>^ names = gcnew List<String^>();
        List<String^>^ prices = gcnew List<String^>();
        for (const auto& a : ls.addons) {
            String^ name = toNet(a.name);
            if (a.qty > 1) name += "  x" + Convert::ToString(a.qty);
            names->Add(name);
            prices->Add(egp(a.price * a.qty));
        }

        BeveragePtr one = buildLine(ls);
        ExtrasDialog^ dlg = gcnew ExtrasDialog(toNet(one->getDescription()), names, prices);
        if (dlg->ShowDialog(this) == System::Windows::Forms::DialogResult::OK && dlg->Removed >= 0
            && dlg->Removed < static_cast<int>(ls.addons.size())) {
            String^ removed = toNet(ls.addons[dlg->Removed].name);
            String^ drink = toNet(ls.drink);
            ls.addons.erase(ls.addons.begin() + dlg->Removed);
            RebuildOrder();
            Notify("Removed " + removed + " from " + drink + ".");
        }
    }

    void OnGridResize(Object^ sender, EventArgs^ e)
    {
        if (grid_->Columns->Count < 2) return;
        int rest = grid_->ClientSize.Width - grid_->Columns[1]->Width;
        grid_->Columns[0]->Width = Math::Max(80, rest);
    }

    // ---- data -> screen ----
    void ReloadMenu()
    {
        try {
            drinks_ = menuRepo_->Drinks();
            addOns_ = menuRepo_->AddOns();
            types_ = menuRepo_->Discounts();
        }
        catch (Exception^ ex) {
            StyledDialog::Info(this, "Menu", ex->Message);
            return;
        }
        lstDrinks_->Items->Clear();
        for each (MenuEntry ^ d in drinks_)
            lstDrinks_->Items->Add(d->Name + L"   \u00b7   " + egp(d->Price) + " EGP");
        if (lstDrinks_->Items->Count > 0) lstDrinks_->SelectedIndex = 0;

        BuildAddOnRows();

        // Customer types come from the Discounts table. Keep the selection by name.
        String^ keep = nullptr;
        if (st_->order && cmbType_->SelectedIndex >= 0)
            keep = toNet(st_->order->customerType().name);
        cmbType_->SelectedIndexChanged -= gcnew EventHandler(this, &MainForm::OnTypeChanged);
        cmbType_->Items->Clear();
        for each (DiscountEntry ^ t in types_) {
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

    // One row per add-on: its name and price, and a number box (0 = not wanted).
    void BuildAddOnRows()
    {
        addOnPanel_->Controls->Clear();
        addOnQty_ = gcnew List<NumericUpDown^>();
        TableLayoutPanel^ t = Lay::Grid(UiKit::Card());
        t->Dock = DockStyle::Top;
        t->AutoSize = true;
        Lay::Col(t, true, 100.0f);
        Lay::Col(t, false, 80.0f);
        int r = 0;
        for each (MenuEntry ^ a in addOns_) {
            Lay::Row(t, false, 34.0f);
            t->Controls->Add(Lay::Text(a->Name + "   (+" + egp(a->Price) + " EGP)", 10.5f, false, UiKit::Text()), 0, r);
            NumericUpDown^ n = gcnew NumericUpDown();
            n->Minimum = Decimal(0);
            n->Maximum = Decimal(20);
            n->Value = Decimal(0);
            n->Font = UiKit::Font(10.5f, false);
            n->TextAlign = HorizontalAlignment::Center;
            n->Anchor = AnchorStyles::Left | AnchorStyles::Right;
            addOnQty_->Add(n);
            t->Controls->Add(n, 1, r);
            ++r;
        }
        addOnPanel_->Controls->Add(t);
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
        }
        else {
            t.name = "Regular";
            t.percentOff = 0;
        }
        return t;
    }

    void Save()
    {
        try {
            if (st_->order && st_->confirmed) orderRepo_->Save(st_->order.get());
        }
        catch (Exception^ ex) {
            StyledDialog::Info(this, "Database", ex->Message);
        }
    }

    // ---- actions ----
    // A new order starts as a draft in memory only. It is created (saved, numbered for good,
    // tracked) when Confirm order is pressed.
    void NewOrder()
    {
        String^ name = txtCustomer_->Text->Trim();
        if (name->Length == 0) name = "Customer";
        int id;
        if (st_->order && !st_->confirmed) id = st_->order->id();   // a draft never used its number
        else id = st_->nextId++;
        if (st_->order) {
            // Observer pattern: the order that is finished keeps no observers.
            st_->order->removeObserver(notesObs_);
            st_->order->removeObserver(badgeObs_);
            st_->history.push_back(move(st_->order));
        }
        delete notesObs_;
        delete badgeObs_;
        st_->lines.clear();
        st_->extras.clear();
        st_->confirmed = false;
        tick_->Stop();
        st_->order.reset(new Order(id, toStd(name), SelectedType()));

        // Observer pattern: the two observers register with the new order.
        notesObs_ = new ActivityListObserver(st_->order.get(), lstNotes_);
        badgeObs_ = new StatusBadgeObserver(st_->order.get(), lblBadge_);
        st_->order->registerObserver(notesObs_);
        st_->order->registerObserver(badgeObs_);
        badgeObs_->update();
        RefreshOrderView();
    }

    void AddDrink()
    {
        int row = lstDrinks_->SelectedIndex;
        if (!st_->order || row < 0 || row >= drinks_->Count) return;
        if (!CanEdit()) return;
        string name = toStd(drinks_[row]->Name);
        int qty = Decimal::ToInt32(nudQty_->Value);
        bool merged = false;
        for (auto& l : st_->lines) {
            if (l.drink == name && l.addons.empty()) {   // a plain line only: a decorated one stays separate
                l.qty = (l.qty + qty > 50) ? 50 : l.qty + qty;
                merged = true;
                break;
            }
        }
        if (!merged) {
            LineSpec ls;
            ls.drink = name;
            ls.price = drinks_[row]->Price;
            ls.qty = qty;
            st_->lines.push_back(ls);
        }
        RebuildOrder();
        Notify("Added: " + Convert::ToString(qty) + " x " + drinks_[row]->Name);
        nudQty_->Value = Decimal(1);
    }

    // The extras wrap one drink line of the order (the one picked in the list), on every unit
    // of that line. With no drink in the order they keep their own line, built on the fallback
    // component "Extra" (price 0) so an extras-only order still works.
    void AddExtras()
    {
        if (!st_->order || !CanEdit()) return;

        vector<AddOnSpec> chosen;
        for (int i = 0; i < addOnQty_->Count && i < addOns_->Count; ++i) {
            int q = Decimal::ToInt32(addOnQty_[i]->Value);
            if (q <= 0) continue;
            AddOnSpec a;
            a.name = toStd(addOns_[i]->Name);
            a.price = addOns_[i]->Price;
            a.qty = q;
            chosen.push_back(a);
        }
        if (chosen.empty()) {
            StyledDialog::Info(this, "Extras", "Set a number above 0 next to an extra first.");
            return;
        }

        String^ message;
        if (st_->lines.empty()) {
            for (const auto& a : chosen) {
                bool merged = false;
                for (auto& e : st_->extras) {
                    if (e.name == a.name) {
                        e.qty = (e.qty + a.qty > 20) ? 20 : e.qty + a.qty;
                        merged = true;
                        break;
                    }
                }
                if (!merged) st_->extras.push_back(a);
            }
            message = "No drink in the order yet, so the extras were added on their own line.";
        }
        else {
            int target = cmbExtraTarget_->SelectedIndex;
            if (target < 0 || target >= static_cast<int>(st_->lines.size())) {
                StyledDialog::Info(this, "Extras", "Pick the drink these extras go on in the list first.");
                return;
            }
            LineSpec& ls = st_->lines[target];
            for (const auto& a : chosen) {
                bool merged = false;
                for (auto& x : ls.addons) {
                    if (x.name == a.name) {
                        x.qty = (x.qty + a.qty > 20) ? 20 : x.qty + a.qty;
                        merged = true;
                        break;
                    }
                }
                if (!merged) ls.addons.push_back(a);
            }
            message = "Extras added to " + toNet(ls.drink) + ".";
        }

        for (int i = 0; i < addOnQty_->Count; ++i)
            addOnQty_[i]->Value = Decimal(0);
        RebuildOrder();
        Notify(message);
    }

    // Fills the "extras go on" list with the drink lines of the current order.
    void RefreshExtraTargets()
    {
        if (cmbExtraTarget_ == nullptr) return;
        int keep = cmbExtraTarget_->SelectedIndex;
        cmbExtraTarget_->Items->Clear();
        if (st_->lines.empty()) {
            cmbExtraTarget_->Items->Add("(no drink yet - extras get their own line)");
            cmbExtraTarget_->SelectedIndex = 0;
            cmbExtraTarget_->Enabled = false;
            return;
        }
        cmbExtraTarget_->Enabled = true;
        for (size_t i = 0; i < st_->lines.size(); ++i) {
            const LineSpec& ls = st_->lines[i];
            String^ text = Convert::ToString(static_cast<int>(i) + 1) + ". " + toNet(ls.drink);
            if (ls.qty > 1) text += "  x" + Convert::ToString(ls.qty);
            if (!ls.addons.empty()) {
                String^ extra = String::Empty;
                for (const auto& a : ls.addons)
                    extra += ", " + toNet(a.name);
                text += "   (" + extra->Substring(2) + ")";
            }
            cmbExtraTarget_->Items->Add(text);
        }
        cmbExtraTarget_->SelectedIndex = (keep >= 0 && keep < cmbExtraTarget_->Items->Count) ? keep : 0;
    }

    // A completed order cannot be changed any more.
    bool CanEdit()
    {
        if (st_->order && st_->order->status() == OrderStatus::Completed) {
            StyledDialog::Info(this, "Order", "This order is completed. Press New order to start another one.");
            return false;
        }
        return true;
    }

    void RebuildOrder() { RebuildOrderAs(nullptr); }

    // Builds the current order again from its lines and extras (same id, pricing and status).
    // customer = nullptr keeps the name. The Factory Method makes the drinks and extras.
    void RebuildOrderAs(String^ customerName)
    {
        Order* old = st_->order.get();
        int id = old->id();
        string customer = (customerName != nullptr) ? toStd(customerName) : old->customer();
        CustomerType type = old->customerType();
        OrderStatus status = old->status();
        old->removeObserver(notesObs_);
        old->removeObserver(badgeObs_);
        delete notesObs_;
        delete badgeObs_;
        st_->order.reset(new Order(id, customer, type));
        for (const auto& ls : st_->lines)
            for (int k = 0; k < ls.qty; ++k)
                st_->order->addItem(buildLine(ls));
        for (const auto& a : st_->extras)
            st_->order->addItem(buildExtra(a));   // buildExtra() stacks one decorator per add-on
        st_->order->setStatus(status);   // before the observers register, so no new activity line
        notesObs_ = new ActivityListObserver(st_->order.get(), lstNotes_);
        badgeObs_ = new StatusBadgeObserver(st_->order.get(), lblBadge_);
        st_->order->registerObserver(notesObs_);
        st_->order->registerObserver(badgeObs_);
        badgeObs_->update();
        Save();
        RefreshOrderView();
    }

    // Confirm order: the order is created now (saved to the database) and the status timer starts.
    void Confirm()
    {
        if (!st_->order || st_->confirmed) return;
        if (st_->lines.empty() && st_->extras.empty()) {
            StyledDialog::Info(this, "Confirm order", "Add at least one drink first.");
            return;
        }
        String^ name = txtCustomer_->Text->Trim();
        if (name->Length == 0) name = "Customer";
        st_->confirmed = true;
        RebuildOrderAs(name);          // takes the customer name from the box and saves the order
        st_->order->notifyObservers(); // activity line: Order #n - Placed
        RefreshOrderView();
        tick_->Stop();
        tick_->Start();
    }

    // Index of the selected line of the current order (drinks first, then extras), or -1.
    int SelectedLine()
    {
        if (grid_->SelectedIndices->Count == 0) {
            StyledDialog::Info(this, "Order", "Click a line in the current order first.");
            return -1;
        }
        int i = grid_->SelectedIndices[0];
        if (i < 0 || i >= static_cast<int>(st_->lines.size() + st_->extras.size())) return -1;
        return i;
    }

    void OnQtyPlus(Object^ sender, EventArgs^ e)
    {
        if (!st_->order || !CanEdit()) return;
        int i = SelectedLine();
        if (i < 0) return;
        int nl = static_cast<int>(st_->lines.size());
        if (i < nl) { if (st_->lines[i].qty < 50) st_->lines[i].qty++; }
        else { if (st_->extras[i - nl].qty < 20) st_->extras[i - nl].qty++; }
        RebuildOrder();
    }

    void OnQtyMinus(Object^ sender, EventArgs^ e)
    {
        if (!st_->order || !CanEdit()) return;
        int i = SelectedLine();
        if (i < 0) return;
        int nl = static_cast<int>(st_->lines.size());
        if (i < nl) {
            if (st_->lines[i].qty > 1) st_->lines[i].qty--;
            else st_->lines.erase(st_->lines.begin() + i);
        }
        else {
            int j = i - nl;
            if (st_->extras[j].qty > 1) st_->extras[j].qty--;
            else st_->extras.erase(st_->extras.begin() + j);
        }
        RebuildOrder();
    }

    void OnRemoveLine(Object^ sender, EventArgs^ e)
    {
        if (!st_->order || !CanEdit()) return;
        int i = SelectedLine();
        if (i < 0) return;
        int nl = static_cast<int>(st_->lines.size());
        if (i < nl) st_->lines.erase(st_->lines.begin() + i);
        else st_->extras.erase(st_->extras.begin() + (i - nl));
        RebuildOrder();
    }

    void SetStatus(OrderStatus s)
    {
        if (!st_->order || !st_->confirmed) return;
        bool wasCompleted = st_->order->status() == OrderStatus::Completed;
        st_->order->setStatus(s);
        if (s == OrderStatus::Completed && !wasCompleted) {
            ++st_->completedOrders;
            st_->revenue += st_->order->total();
        }
        else if (s != OrderStatus::Completed && wasCompleted) {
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
        int keep = grid_->SelectedIndices->Count > 0 ? grid_->SelectedIndices[0] : -1;
        grid_->Items->Clear();
        if (!st_->order) return;
        for (size_t k = 0; k < st_->lines.size(); ++k) {
            const LineSpec& ls = st_->lines[k];
            BeveragePtr one = buildLine(ls);
            String^ text = toNet(one->getDescription());
            if (ls.qty > 1) text = Convert::ToString(ls.qty) + L" \u00d7 " + text;
            ListViewItem^ it = gcnew ListViewItem(text);
            it->SubItems->Add(egp(one->cost() * ls.qty));
            grid_->Items->Add(it);
        }
        for (const auto& a : st_->extras) {
            // Decorator pattern: the description and the price come from the wrapped line.
            BeveragePtr one = buildExtra(a);
            ListViewItem^ it = gcnew ListViewItem(toNet(one->getDescription()) + "  (extra)");
            it->SubItems->Add(egp(one->cost()));
            grid_->Items->Add(it);
        }
        if (keep >= 0 && keep < grid_->Items->Count) grid_->Items[keep]->Selected = true;
        RefreshExtraTargets();
        for each (RoundButton ^ sb in statusBtns_) {
            bool cur = st_->confirmed && st_->order->status() == static_cast<OrderStatus>(safe_cast<int>(sb->Tag));
            String^ mark = String::Empty;
            if (cur) mark = L"\u2713  ";
            sb->Text = mark + sb->Name;
            sb->Invalidate();
        }
        lblSubtotal_->Text = "Subtotal: " + egp(st_->order->subtotal()) + " EGP";
        lblPricing_->Text = "Pricing: " + toNet(st_->order->customerType().name) +
            " (" + st_->order->customerType().percentOff.ToString() + "% off)";
        lblTotal_->Text = "Total  " + egp(st_->order->total()) + " EGP";
        // The badge text comes from StatusBadgeObserver; before Confirm the order is only a draft.
        if (!st_->confirmed) lblBadge_->Text = L"Draft  -  not confirmed";
        if (st_->confirmed) {
            bConfirm_->Text = L"Order confirmed \u2713";
            Buttons::Colored(bConfirm_, 0x6E, 0x8A, 0x5E);
        }
        else {
            bConfirm_->Text = "Confirm order";
            Buttons::Colored(bConfirm_, 0x6B, 0x4A, 0x33);
        }
        bConfirm_->Invalidate();
    }

    // ---- event handlers ----
    void OnNewOrder(Object^ sender, EventArgs^ e)
    {
        if (!st_->confirmed && (!st_->lines.empty() || !st_->extras.empty())) {
            if (!StyledDialog::Ask(this, "New order",
                "The current order is not confirmed. Throw it away and start a new one?",
                "Start a new order", "Keep this one", false))
                return;
        }
        NewOrder();
    }
    void OnAddDrink(Object^ sender, EventArgs^ e) { AddDrink(); }
    void OnAddExtras(Object^ sender, EventArgs^ e) { AddExtras(); }
    void OnConfirm(Object^ sender, EventArgs^ e) { Confirm(); }
    void OnTypeChanged(Object^ sender, EventArgs^ e) { ApplyTypeToOrder(); }

    void OnStatus(Object^ sender, EventArgs^ e)
    {
        int code = safe_cast<int>(safe_cast<Control^>(sender)->Tag);
        if (!st_->confirmed) {
            StyledDialog::Info(this, "Order status", "Press Confirm order first. The status can only change after the order is confirmed.");
            return;
        }
        SetStatus(static_cast<OrderStatus>(code));
        tick_->Stop();
        tick_->Start();   // the next automatic step comes 5 seconds after a manual click
    }

    // "   (2 x 90.00)" when a part is multiplied, empty for a single unit, so a x2 line is clear.
    static String^ Times(Money unit, int n)
    {
        if (n <= 1) return String::Empty;
        return L"   (" + Convert::ToString(n) + L" \u00d7 " + egp(unit) + L")";
    }

    void OnReceipt(Object^ sender, EventArgs^ e)
    {
        if (!st_->order || st_->order->items().empty()) {
            StyledDialog::Info(this, "Receipt", "Nothing on the order yet.");
            return;
        }
        // One block per line of the order: the line with its total from the decorator chain, then
        // one row per priced part (the drink itself, then each extra). The parts are multiplied by
        // the line quantity, so they add up exactly to the line total shown above them.
        List<ReceiptRow^>^ rows = gcnew List<ReceiptRow^>();
        for (const auto& ls : st_->lines) {
            BeveragePtr one = buildLine(ls);
            Money chain = one->cost() * ls.qty;          // the same number the screen shows
            Money parts = ls.price * ls.qty;
            for (const auto& a : ls.addons)
                parts += a.price * a.qty * ls.qty;
            System::Diagnostics::Debug::Assert(parts == chain, "receipt: the parts do not add up to the line total");

            String^ head = toNet(one->getDescription());
            if (ls.qty > 1) head = Convert::ToString(ls.qty) + L" \u00d7 " + head;
            rows->Add(gcnew ReceiptRow(head, egp(chain) + " EGP", false));
            rows->Add(gcnew ReceiptRow(toNet(ls.drink) + Times(ls.price, ls.qty), egp(ls.price * ls.qty), true));
            for (const auto& a : ls.addons) {
                String^ name = toNet(a.name);
                if (a.qty > 1) name += "  x" + Convert::ToString(a.qty);
                rows->Add(gcnew ReceiptRow(name + Times(a.price, a.qty * ls.qty),
                    egp(a.price * a.qty * ls.qty), true));
            }
        }
        // The fallback line of an order with no drink: the zero-price base and the extras on it.
        for (const auto& a : st_->extras) {
            BeveragePtr one = buildExtra(a);
            rows->Add(gcnew ReceiptRow(toNet(one->getDescription()), egp(one->cost()) + " EGP", false));
            rows->Add(gcnew ReceiptRow("Extra", egp(0), true));
            String^ name = toNet(a.name);
            if (a.qty > 1) name += "  x" + Convert::ToString(a.qty);
            rows->Add(gcnew ReceiptRow(name + Times(a.price, a.qty), egp(a.price * a.qty), true));
        }

        String^ pricing = "Pricing: " + toNet(st_->order->customerType().name) +
            " (" + st_->order->customerType().percentOff.ToString() + "% off)";
        StyledDialog::Receipt(this, "Receipt",
            "Order #" + st_->order->id().ToString() + "  -  " + toNet(st_->order->customer()),
            rows,
            "Subtotal: " + egp(st_->order->subtotal()) + " EGP",
            pricing,
            egp(st_->order->total()) + " EGP");
    }

    void OnEndOfDay(Object^ sender, EventArgs^ e)
    {
        int saved = 0;
        try { saved = orderRepo_->Count(); }
        catch (Exception^) {}
        StyledDialog::Info(this, "End of day report",
            "Orders saved in the database: " + saved.ToString() +
            "\r\nCompleted orders: " + st_->completedOrders.ToString() +
            "\r\nTotal revenue: " + egp(st_->revenue) + " EGP");
    }

    void OnAdmin(Object^ sender, EventArgs^ e)
    {
        tick_->Stop();   // no automatic status changes while the admin screen is open
        AdminForm^ dlg = gcnew AdminForm(menuRepo_, orderRepo_);
        dlg->ShowDialog(this);
        ReloadMenu();
        Notify("Menu reloaded from the database.");
        if (dlg->OrdersCleared) {
            // All saved orders were deleted in the admin screen: start again from order #1.
            st_->completedOrders = 0;
            st_->revenue = 0;
            st_->nextId = orderRepo_->NextOrderId();
            lstNotes_->Items->Clear();
            st_->confirmed = true;   // makes NewOrder take the next number (#1) instead of reusing a draft number
            NewOrder();
            Notify("All saved orders were deleted. Starting again from order #1.");
        }
        if (st_->confirmed) tick_->Start();
    }
};
