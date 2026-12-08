#pragma once
#include "../AppSettings.h"
#include "../Interop.h"
#include "../data/MenuRepository.h"
#include "../data/OrderRepository.h"
#include "UiKit.h"

using namespace System::Collections::Generic;

// Admin screen: sign in, then add / edit / delete drinks, add-ons and discounts,
// or delete all saved orders. Three panels share the same code; the Tag of each control
// holds the panel number (0 = drinks, 1 = add-ons, 2 = discounts).
// Changes go straight to SQL Server.
ref class AdminForm : public Form
{
public:
    // True when the admin deleted all orders, so the main window can reset its counters.
    bool OrdersCleared;

    AdminForm(MenuRepository^ menu, OrderRepository^ orders)
    {
        menu_ = menu;
        orders_ = orders;
        OrdersCleared = false;

        Text = "Cafe Order System  -  Admin";
        ClientSize = System::Drawing::Size(1100, 700);
        MinimumSize = System::Drawing::Size(980, 640);
        StartPosition = FormStartPosition::CenterParent;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();
        MinimizeBox = false;

        Panel^ header = gcnew Panel();
        header->BackColor = UiKit::Accent();
        header->Dock = DockStyle::Top;
        header->Height = 84;
        header->Width = ClientSize.Width;
        header->Controls->Add(UiKit::MakeLabel("Admin", 24, 12, 420, 40, 22.0f, true, UiKit::OnHeader(), UiKit::Accent()));
        header->Controls->Add(UiKit::MakeLabel(
            "Manage the menu (drinks, add-ons, discounts) and clean up saved data",
            26, 54, 780, 22, 10.0f, false, Color::FromArgb(0xE9, 0xD8, 0xC6), UiKit::Accent()));
        RoundButton^ done = Buttons::Make("Done", 1100 - 24 - 96, 24, 96, 36);
        Buttons::OnHeader(done);
        done->Anchor = AnchorStyles::Top | AnchorStyles::Right;
        done->Click += gcnew EventHandler(this, &AdminForm::OnDone);
        header->Controls->Add(done);

        page_ = gcnew Panel();
        page_->Dock = DockStyle::Fill;
        page_->BackColor = UiKit::PageBack();

        BuildLogin();
        BuildEditor();
        editor_->Visible = false;
        page_->Controls->Add(login_);
        page_->Controls->Add(editor_);

        Controls->Add(page_);
        Controls->Add(header);   // added last so it docks on top
        ActiveControl = pass_;
    }

private:
    MenuRepository^ menu_;
    OrderRepository^ orders_;
    Panel^ page_;
    Control^ login_;
    Control^ editor_;
    TextBox^ user_;
    TextBox^ pass_;
    Label^ error_;
    Label^ status_;
    cli::array<ListView^>^ tables_;
    cli::array<TextBox^>^ names_;
    cli::array<TextBox^>^ values_;

    void BuildLogin()
    {
        // A 3 x 3 grid keeps the sign-in card centered when the window is resized.
        TableLayoutPanel^ grid = Lay::Grid(UiKit::PageBack());
        Lay::Col(grid, true, 50.0f);
        Lay::Col(grid, false, 380.0f);
        Lay::Col(grid, true, 50.0f);
        Lay::Row(grid, true, 30.0f);
        Lay::Row(grid, false, 330.0f);
        Lay::Row(grid, true, 70.0f);

        RoundedPanel^ c = gcnew RoundedPanel();
        c->Dock = DockStyle::Fill;
        c->Margin = System::Windows::Forms::Padding(0);
        c->Controls->Add(UiKit::MakeLabel("Admin sign in", 24, 20, 330, 28, 14.0f, true, UiKit::Text(), UiKit::Card()));
        c->Controls->Add(UiKit::MakeLabel("Only the cafe manager can change the menu or delete data.", 24, 52, 332, 20, 8.5f, false, UiKit::Muted(), UiKit::Card()));
        c->Controls->Add(UiKit::MakeLabel("Username", 24, 92, 300, 18, 9.0f, true, UiKit::Muted(), UiKit::Card()));
        user_ = gcnew TextBox();
        user_->Text = AppSettings::AdminUser;
        user_->Font = UiKit::Font(11.0f, false);
        user_->Location = Point(24, 114);
        user_->Size = System::Drawing::Size(332, 28);
        user_->KeyDown += gcnew KeyEventHandler(this, &AdminForm::OnPassKey);
        c->Controls->Add(user_);
        c->Controls->Add(UiKit::MakeLabel("Password", 24, 152, 300, 18, 9.0f, true, UiKit::Muted(), UiKit::Card()));
        pass_ = gcnew TextBox();
        pass_->UseSystemPasswordChar = true;
        pass_->Font = UiKit::Font(11.0f, false);
        pass_->Location = Point(24, 174);
        pass_->Size = System::Drawing::Size(332, 28);
        pass_->KeyDown += gcnew KeyEventHandler(this, &AdminForm::OnPassKey);
        c->Controls->Add(pass_);
        error_ = UiKit::MakeLabel("", 24, 210, 332, 20, 9.0f, false, UiKit::Danger(), UiKit::Card());
        c->Controls->Add(error_);
        RoundButton^ b = Buttons::Make("Sign in", 24, 242, 332, 44);
        b->Click += gcnew EventHandler(this, &AdminForm::OnSignIn);
        c->Controls->Add(b);

        grid->Controls->Add(c, 1, 1);
        login_ = grid;
    }

    void BuildEditor()
    {
        TableLayoutPanel^ root = Lay::Grid(UiKit::PageBack());
        root->Padding = System::Windows::Forms::Padding(16, 12, 16, 8);
        Lay::Col(root, true, 100.0f);
        Lay::Row(root, true, 100.0f);   // the three lists
        Lay::Row(root, false, 100.0f);  // danger zone
        Lay::Row(root, false, 30.0f);   // status line

        tables_ = gcnew cli::array<ListView^>(3);
        names_ = gcnew cli::array<TextBox^>(3);
        values_ = gcnew cli::array<TextBox^>(3);

        TableLayoutPanel^ cards = Lay::Grid(UiKit::PageBack());
        Lay::Col(cards, true, 33.33f);
        Lay::Col(cards, true, 33.33f);
        Lay::Col(cards, true, 33.34f);
        Lay::Row(cards, true, 100.0f);
        cards->Controls->Add(BuildPanel(0, "Drinks", "The base drinks customers can order", "PRICE (EGP)", "Price (EGP)"), 0, 0);
        cards->Controls->Add(BuildPanel(1, "Add-ons", "Extras that add to a drink's price", "PRICE (EGP)", "Price (EGP)"), 1, 0);
        cards->Controls->Add(BuildPanel(2, "Discounts", "Customer types and their % off", "PERCENT OFF", "Percent off (0 - 100)"), 2, 0);
        root->Controls->Add(cards, 0, 0);

        // ---- danger zone ----
        RoundedPanel^ danger = Lay::Card();
        danger->Padding = System::Windows::Forms::Padding(18, 10, 18, 10);
        TableLayoutPanel^ d = Lay::Grid(UiKit::Card());
        Lay::Col(d, true, 100.0f);
        Lay::Col(d, false, 200.0f);
        Lay::Row(d, true, 50.0f);
        Lay::Row(d, true, 50.0f);
        d->Controls->Add(Lay::Text("Danger zone", 11.0f, true, UiKit::Danger()), 0, 0);
        d->Controls->Add(Lay::Hint("Delete all saved orders and their items from the database. The menu stays as it is. This cannot be undone."), 0, 1);
        RoundButton^ del = Buttons::Make("Delete all orders", 0, 0, 180, 40);
        Buttons::Colored(del, 0xB0, 0x48, 0x3C);
        Lay::Stretch(del, 4);
        del->Click += gcnew EventHandler(this, &AdminForm::OnDeleteOrders);
        d->Controls->Add(del, 1, 0);
        d->SetRowSpan(del, 2);
        danger->Controls->Add(d);
        root->Controls->Add(danger, 0, 1);

        status_ = UiKit::MakeLabel("Tip: click a row to edit it, then press Save changes. Changes are saved to the database immediately.",
            0, 0, 100, 20, 9.0f, false, UiKit::Muted(), UiKit::PageBack());
        status_->AutoSize = false;
        status_->Dock = DockStyle::Fill;
        status_->TextAlign = ContentAlignment::MiddleLeft;
        status_->Margin = System::Windows::Forms::Padding(10, 0, 0, 0);
        root->Controls->Add(status_, 0, 2);

        editor_ = root;
    }

    Control^ BuildPanel(int index, String^ title, String^ hint, String^ valueHeader, String^ valueHint)
    {
        RoundedPanel^ c = Lay::Card();
        TableLayoutPanel^ t = Lay::Grid(UiKit::Card());
        Lay::Col(t, true, 100.0f);
        Lay::Row(t, false, 30.0f);    // 0 title
        Lay::Row(t, false, 24.0f);    // 1 hint
        Lay::Row(t, true, 100.0f);    // 2 list
        Lay::Row(t, false, 24.0f);    // 3 "Name"
        Lay::Row(t, false, 38.0f);    // 4 name box
        Lay::Row(t, false, 24.0f);    // 5 value caption
        Lay::Row(t, false, 38.0f);    // 6 value box
        Lay::Row(t, false, 54.0f);    // 7 buttons

        t->Controls->Add(Lay::Title(title), 0, 0);
        t->Controls->Add(Lay::Hint(hint), 0, 1);

        ListView^ lv = gcnew ListView();
        lv->View = View::Details;
        lv->FullRowSelect = true;
        lv->HideSelection = false;
        lv->MultiSelect = false;
        lv->GridLines = false;
        lv->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lv->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        lv->Font = UiKit::Font(10.5f, false);
        lv->Columns->Add("ID", 46);
        lv->Columns->Add(title->ToUpper(), 150);
        lv->Columns->Add(valueHeader, 110, HorizontalAlignment::Right);
        lv->Dock = DockStyle::Fill;
        lv->Margin = System::Windows::Forms::Padding(0, 4, 0, 8);
        int idx = index;
        lv->Tag = safe_cast<Object^>(idx);
        lv->SelectedIndexChanged += gcnew EventHandler(this, &AdminForm::OnSelect);
        lv->Resize += gcnew EventHandler(this, &AdminForm::OnListResize);
        t->Controls->Add(lv, 0, 2);
        tables_[index] = lv;

        t->Controls->Add(Lay::Text("Name", 9.0f, true, UiKit::Muted()), 0, 3);
        TextBox^ name = gcnew TextBox();
        name->Font = UiKit::Font(11.0f, false);
        name->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        names_[index] = name;
        t->Controls->Add(name, 0, 4);

        t->Controls->Add(Lay::Text(valueHint, 9.0f, true, UiKit::Muted()), 0, 5);
        TextBox^ val = gcnew TextBox();
        val->Font = UiKit::Font(11.0f, false);
        val->Anchor = AnchorStyles::Left | AnchorStyles::Right;
        values_[index] = val;
        t->Controls->Add(val, 0, 6);

        TableLayoutPanel^ bar = Lay::Grid(UiKit::Card());
        Lay::Row(bar, true, 100.0f);
        Lay::Col(bar, true, 33.33f);
        Lay::Col(bar, true, 33.33f);
        Lay::Col(bar, true, 33.34f);
        RoundButton^ a = Buttons::Make("Add new", 0, 0, 80, 36);
        RoundButton^ u = Buttons::Make("Save changes", 0, 0, 80, 36);
        Buttons::Outlined(u);
        RoundButton^ d = Buttons::Make("Delete", 0, 0, 80, 36);
        Buttons::Colored(d, 0xB0, 0x48, 0x3C);
        Lay::Stretch(a, 3);
        Lay::Stretch(u, 3);
        Lay::Stretch(d, 3);
        a->Tag = safe_cast<Object^>(idx);
        u->Tag = safe_cast<Object^>(idx);
        d->Tag = safe_cast<Object^>(idx);
        a->Click += gcnew EventHandler(this, &AdminForm::OnAdd);
        u->Click += gcnew EventHandler(this, &AdminForm::OnUpdate);
        d->Click += gcnew EventHandler(this, &AdminForm::OnDelete);
        bar->Controls->Add(a, 0, 0);
        bar->Controls->Add(u, 1, 0);
        bar->Controls->Add(d, 2, 0);
        t->Controls->Add(bar, 0, 7);

        c->Controls->Add(t);
        return c;
    }

    static int IndexOf(Object^ sender)
    {
        return safe_cast<int>(safe_cast<Control^>(sender)->Tag);
    }

    // Keeps the name column as wide as the list allows.
    void OnListResize(Object^ sender, EventArgs^ e)
    {
        ListView^ lv = safe_cast<ListView^>(sender);
        if (lv->Columns->Count < 3) return;
        int rest = lv->ClientSize.Width - lv->Columns[0]->Width - lv->Columns[2]->Width;
        lv->Columns[1]->Width = Math::Max(60, rest);
    }

    void OnDone(Object^ sender, EventArgs^ e)
    {
        Close();
    }

    void OnPassKey(Object^ sender, KeyEventArgs^ e)
    {
        if (e->KeyCode == Keys::Enter) {
            e->SuppressKeyPress = true;
            SignIn();
        }
    }

    void OnSignIn(Object^ sender, EventArgs^ e) { SignIn(); }

    void SignIn()
    {
        if (user_->Text->Trim() == AppSettings::AdminUser && pass_->Text == AppSettings::AdminPassword) {
            error_->Text = "";
            login_->Visible = false;
            editor_->Visible = true;
            Reload();
        }
        else {
            error_->Text = "Wrong username or password.";
            pass_->SelectAll();
            pass_->Focus();
        }
    }

    void ShowError(Exception^ ex)
    {
        StyledDialog::Info(this, "Admin", ex->Message);
    }

    void Reload()
    {
        try {
            FillMenu(tables_[0], menu_->Drinks());
            FillMenu(tables_[1], menu_->AddOns());
            ListView^ lv = tables_[2];
            lv->Items->Clear();
            for each (DiscountEntry ^ d in menu_->Discounts()) {
                ListViewItem^ it = gcnew ListViewItem(d->Id.ToString());
                it->SubItems->Add(d->Name);
                it->SubItems->Add(d->Percent.ToString() + " %");
                lv->Items->Add(it);
            }
        }
        catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    static void FillMenu(ListView^ lv, List<MenuEntry^>^ items)
    {
        lv->Items->Clear();
        for each (MenuEntry ^ m in items) {
            ListViewItem^ it = gcnew ListViewItem(m->Id.ToString());
            it->SubItems->Add(m->Name);
            it->SubItems->Add(egp(m->Price));
            lv->Items->Add(it);
        }
    }

    void OnSelect(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        ListView^ lv = tables_[i];
        if (lv->SelectedItems->Count == 0) return;
        ListViewItem^ it = lv->SelectedItems[0];
        names_[i]->Text = it->SubItems[1]->Text;
        values_[i]->Text = it->SubItems[2]->Text->Replace(" %", "");
    }

    // Reads the name and the number box of one panel. Prices become piastres,
    // discounts become a whole percentage between 0 and 100.
    bool ReadInput(int i, String^% name, long long% number)
    {
        name = names_[i]->Text->Trim();
        if (name->Length == 0) {
            StyledDialog::Info(this, "Admin", "Please type a name.");
            names_[i]->Focus();
            return false;
        }
        String^ text = values_[i]->Text->Trim()->Replace(L',', L'.');
        double v;
        bool ok = Double::TryParse(text, System::Globalization::NumberStyles::Float,
            System::Globalization::CultureInfo::InvariantCulture, v);
        if (i == 2) {
            if (!ok || v < 0 || v > 100 || v != Math::Floor(v)) {
                StyledDialog::Info(this, "Admin", "Please type a whole percentage from 0 to 100, for example 15.");
                values_[i]->Focus();
                return false;
            }
            number = static_cast<long long>(v);
        }
        else {
            if (!ok || v < 0) {
                StyledDialog::Info(this, "Admin", "Please type a price, for example 12.50.");
                values_[i]->Focus();
                return false;
            }
            number = static_cast<long long>(Math::Round(v * 100.0));
        }
        return true;
    }

    void ClearInputs(int i)
    {
        names_[i]->Text = "";
        values_[i]->Text = "";
    }

    void OnAdd(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        String^ name; long long n = 0;
        if (!ReadInput(i, name, n)) return;
        try {
            if (i == 0) menu_->AddDrink(name, n);
            else if (i == 1) menu_->AddAddOn(name, n);
            else menu_->AddDiscount(name, static_cast<int>(n));
            status_->Text = "Added '" + name + "'.";
            Reload();
            ClearInputs(i);
        }
        catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    void OnUpdate(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        ListView^ lv = tables_[i];
        if (lv->SelectedItems->Count == 0) {
            StyledDialog::Info(this, "Admin", "Click a row in the list first.");
            return;
        }
        String^ name; long long n = 0;
        if (!ReadInput(i, name, n)) return;
        int id = Int32::Parse(lv->SelectedItems[0]->SubItems[0]->Text);
        try {
            if (i == 0) menu_->UpdateDrink(id, name, n);
            else if (i == 1) menu_->UpdateAddOn(id, name, n);
            else menu_->UpdateDiscount(id, name, static_cast<int>(n));
            status_->Text = "Saved changes to '" + name + "'.";
            Reload();
        }
        catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    void OnDelete(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        ListView^ lv = tables_[i];
        if (lv->SelectedItems->Count == 0) {
            StyledDialog::Info(this, "Admin", "Click a row in the list first.");
            return;
        }
        String^ name = lv->SelectedItems[0]->SubItems[1]->Text;
        if (!StyledDialog::Ask(this, "Delete",
            "Delete '" + name + "'?",
            "Delete", "Keep it", true))
            return;
        int id = Int32::Parse(lv->SelectedItems[0]->SubItems[0]->Text);
        try {
            if (i == 0) menu_->RemoveDrink(id);
            else if (i == 1) menu_->RemoveAddOn(id);
            else menu_->RemoveDiscount(id);
            status_->Text = "Deleted '" + name + "'.";
            Reload();
            ClearInputs(i);
        }
        catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    // Deletes every saved order. Asks first, and the default button is "No".
    void OnDeleteOrders(Object^ sender, EventArgs^ e)
    {
        int n = 0;
        try {
            n = orders_->Count();
        }
        catch (Exception^ ex) {
            ShowError(ex);
            return;
        }
        if (n == 0) {
            StyledDialog::Info(this, "Admin", "There are no saved orders to delete.");
            return;
        }
        if (!StyledDialog::Ask(this, "Delete all orders",
            "This will permanently delete all " + n.ToString() + " saved orders and their items.\r\n\r\n"
            "The menu is not touched. This cannot be undone.\r\n\r\nDo you want to continue?",
            "Delete all orders", "Keep the orders", true))
            return;
        try {
            orders_->DeleteAll();
            OrdersCleared = true;
            status_->Text = "Deleted " + n.ToString() + " orders from the database.";
        }
        catch (Exception^ ex) {
            ShowError(ex);
        }
    }
};
