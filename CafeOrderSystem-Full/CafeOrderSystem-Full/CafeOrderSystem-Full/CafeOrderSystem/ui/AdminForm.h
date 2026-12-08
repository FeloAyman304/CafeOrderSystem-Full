#pragma once
#include "../AppSettings.h"
#include "../Interop.h"
#include "../data/MenuRepository.h"
#include "UiKit.h"

using namespace System::Collections::Generic;

// Admin screen: sign in, then add / edit / delete drinks, add-ons and discounts.
// Three panels share the same code; the Tag of each control holds the panel number
// (0 = drinks, 1 = add-ons, 2 = discounts). Changes go straight to SQL Server.
ref class AdminForm : public Form
{
public:
    explicit AdminForm(MenuRepository^ menu) : menu_(menu)
    {
        Text = "Cafe Order System  -  Admin";
        ClientSize = System::Drawing::Size(1100, 660);
        StartPosition = FormStartPosition::CenterParent;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();
        MinimizeBox = false;
        MaximizeBox = false;
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;

        Panel^ header = gcnew Panel();
        header->BackColor = UiKit::Accent();
        header->Dock = DockStyle::Top;
        header->Height = 78;
        header->Controls->Add(UiKit::MakeLabel("Admin", 24, 8, 400, 36, 20.0f, true, Color::White, UiKit::Accent()));
        header->Controls->Add(UiKit::MakeLabel(
            "Manage the menu: drinks, add-ons and discounts, and set their prices and percentages",
            26, 48, 760, 22, 9.0f, false, Color::FromArgb(0xD7, 0xE0, 0xFF), UiKit::Accent()));
        RoundButton^ done = Buttons::Make("Done", 1100 - 24 - 96, 20, 96, 36);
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
    }

private:
    MenuRepository^ menu_;
    Panel^ page_;
    Panel^ login_;
    Panel^ editor_;
    TextBox^ user_;
    TextBox^ pass_;
    Label^ error_;
    Label^ status_;
    cli::array<ListView^>^ tables_;
    cli::array<TextBox^>^ names_;
    cli::array<TextBox^>^ values_;

    void BuildLogin()
    {
        login_ = gcnew Panel();
        login_->Dock = DockStyle::Fill;
        login_->BackColor = UiKit::PageBack();

        RoundedPanel^ c = gcnew RoundedPanel();
        c->Size = System::Drawing::Size(360, 300);
        c->Location = Point((1100 - 360) / 2, 20);
        c->Anchor = AnchorStyles::Top;
        c->Controls->Add(UiKit::MakeLabel("Admin sign in", 24, 18, 300, 24, 10.5f, true, UiKit::Text(), Color::White));
        c->Controls->Add(UiKit::MakeLabel("Only the cafe manager can change the menu.", 24, 44, 310, 20, 8.0f, false, UiKit::Muted(), Color::White));
        c->Controls->Add(UiKit::MakeLabel("Username", 24, 80, 300, 18, 8.0f, false, UiKit::Muted(), Color::White));
        user_ = gcnew TextBox();
        user_->Text = AppSettings::AdminUser;
        user_->Location = Point(24, 100);
        user_->Size = System::Drawing::Size(312, 26);
        c->Controls->Add(user_);
        c->Controls->Add(UiKit::MakeLabel("Password", 24, 136, 300, 18, 8.0f, false, UiKit::Muted(), Color::White));
        pass_ = gcnew TextBox();
        pass_->UseSystemPasswordChar = true;
        pass_->Location = Point(24, 156);
        pass_->Size = System::Drawing::Size(312, 26);
        pass_->KeyDown += gcnew KeyEventHandler(this, &AdminForm::OnPassKey);
        c->Controls->Add(pass_);
        error_ = UiKit::MakeLabel("", 24, 190, 312, 20, 8.0f, false, UiKit::Danger(), Color::White);
        c->Controls->Add(error_);
        RoundButton^ b = Buttons::Make("Sign in", 24, 224, 312, 38);
        b->Click += gcnew EventHandler(this, &AdminForm::OnSignIn);
        c->Controls->Add(b);
        login_->Controls->Add(c);
    }

    void BuildEditor()
    {
        editor_ = gcnew Panel();
        editor_->Dock = DockStyle::Fill;
        editor_->BackColor = UiKit::PageBack();

        tables_ = gcnew cli::array<ListView^>(3);
        names_ = gcnew cli::array<TextBox^>(3);
        values_ = gcnew cli::array<TextBox^>(3);

        int w = 337;
        BuildPanel(0, 24, w, "Drinks", "concrete components", "PRICE (EGP)", "Price (EGP)");
        BuildPanel(1, 24 + w + 20, w, "Add-ons", "decorators", "PRICE (EGP)", "Price (EGP)");
        BuildPanel(2, 24 + 2 * (w + 20), w, "Discounts", "customer types", "PERCENT OFF", "Percent");

        status_ = UiKit::MakeLabel("Signed in as admin. Changes are saved to the database immediately.",
            26, 556, 1000, 20, 8.0f, false, UiKit::Muted(), UiKit::PageBack());
        editor_->Controls->Add(status_);
    }

    void BuildPanel(int index, int x, int w, String^ title, String^ caption, String^ valueHeader, String^ valueHint)
    {
        RoundedPanel^ c = gcnew RoundedPanel();
        c->Location = Point(x, 20);
        c->Size = System::Drawing::Size(w, 528);
        c->Controls->Add(UiKit::MakeLabel(title, 18, 14, 150, 22, 10.5f, true, UiKit::Text(), Color::White));
        c->Controls->Add(UiKit::MakeLabel(caption, w - 18 - 140, 18, 140, 18, 8.0f, false, UiKit::Muted(), Color::White));
        safe_cast<Label^>(c->Controls[1])->TextAlign = ContentAlignment::TopRight;

        ListView^ lv = gcnew ListView();
        lv->View = View::Details;
        lv->FullRowSelect = true;
        lv->HideSelection = false;
        lv->MultiSelect = false;
        lv->GridLines = false;
        lv->BorderStyle = System::Windows::Forms::BorderStyle::None;
        lv->HeaderStyle = ColumnHeaderStyle::Nonclickable;
        lv->Columns->Add("ID", 40);
        lv->Columns->Add(title->ToUpper(), w - 36 - 40 - 100);
        lv->Columns->Add(valueHeader, 100, HorizontalAlignment::Right);
        lv->Location = Point(18, 44);
        lv->Size = System::Drawing::Size(w - 36, 360);
        int idx = index;
        lv->Tag = safe_cast<Object^>(idx);
        lv->SelectedIndexChanged += gcnew EventHandler(this, &AdminForm::OnSelect);
        c->Controls->Add(lv);
        tables_[index] = lv;

        TextBox^ name = gcnew TextBox();
        name->Location = Point(18, 418);
        name->Size = System::Drawing::Size(w - 36 - 110 - 8, 26);
        names_[index] = name;
        c->Controls->Add(name);
        c->Controls->Add(UiKit::MakeLabel("Name", 18, 446, 120, 16, 7.5f, false, UiKit::Muted(), Color::White));

        TextBox^ val = gcnew TextBox();
        val->Location = Point(w - 18 - 110, 418);
        val->Size = System::Drawing::Size(110, 26);
        values_[index] = val;
        c->Controls->Add(val);
        c->Controls->Add(UiKit::MakeLabel(valueHint, w - 18 - 110, 446, 110, 16, 7.5f, false, UiKit::Muted(), Color::White));

        int bw = (w - 36 - 16) / 3;
        RoundButton^ a = Buttons::Make("Add", 18, 474, bw, 36);
        RoundButton^ u = Buttons::Make("Update", 18 + bw + 8, 474, bw, 36);
        Buttons::Outlined(u);
        RoundButton^ d = Buttons::Make("Delete", 18 + 2 * (bw + 8), 474, bw, 36);
        Buttons::Colored(d, 0xD6, 0x45, 0x45);
        a->Tag = safe_cast<Object^>(idx);
        u->Tag = safe_cast<Object^>(idx);
        d->Tag = safe_cast<Object^>(idx);
        a->Click += gcnew EventHandler(this, &AdminForm::OnAdd);
        u->Click += gcnew EventHandler(this, &AdminForm::OnUpdate);
        d->Click += gcnew EventHandler(this, &AdminForm::OnDelete);
        c->Controls->Add(a);
        c->Controls->Add(u);
        c->Controls->Add(d);
        editor_->Controls->Add(c);
    }

    static int IndexOf(Object^ sender)
    {
        return safe_cast<int>(safe_cast<Control^>(sender)->Tag);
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
        } else {
            error_->Text = "Wrong username or password.";
        }
    }

    void ShowError(Exception^ ex)
    {
        MessageBox::Show(this, ex->Message, "Admin", MessageBoxButtons::OK, MessageBoxIcon::Warning);
    }

    void Reload()
    {
        try {
            FillMenu(tables_[0], menu_->Drinks());
            FillMenu(tables_[1], menu_->AddOns());
            ListView^ lv = tables_[2];
            lv->Items->Clear();
            for each (DiscountEntry^ d in menu_->Discounts()) {
                ListViewItem^ it = gcnew ListViewItem(d->Id.ToString());
                it->SubItems->Add(d->Name);
                it->SubItems->Add(d->Percent.ToString() + " %");
                lv->Items->Add(it);
            }
        } catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    static void FillMenu(ListView^ lv, List<MenuEntry^>^ items)
    {
        lv->Items->Clear();
        for each (MenuEntry^ m in items) {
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
            MessageBox::Show(this, "Please type a name.", "Admin", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return false;
        }
        String^ text = values_[i]->Text->Trim()->Replace(L',', L'.');
        double v;
        bool ok = Double::TryParse(text, System::Globalization::NumberStyles::Float,
                                   System::Globalization::CultureInfo::InvariantCulture, v);
        if (i == 2) {
            if (!ok || v < 0 || v > 100 || v != Math::Floor(v)) {
                MessageBox::Show(this, "Please type a whole percentage from 0 to 100, for example 15.",
                                 "Admin", MessageBoxButtons::OK, MessageBoxIcon::Information);
                return false;
            }
            number = static_cast<long long>(v);
        } else {
            if (!ok || v < 0) {
                MessageBox::Show(this, "Please type a price, for example 12.50.",
                                 "Admin", MessageBoxButtons::OK, MessageBoxIcon::Information);
                return false;
            }
            number = static_cast<long long>(Math::Round(v * 100.0));
        }
        return true;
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
        } catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    void OnUpdate(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        ListView^ lv = tables_[i];
        if (lv->SelectedItems->Count == 0) {
            MessageBox::Show(this, "Select a row in the list first.", "Admin", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        String^ name; long long n = 0;
        if (!ReadInput(i, name, n)) return;
        int id = Int32::Parse(lv->SelectedItems[0]->SubItems[0]->Text);
        try {
            if (i == 0) menu_->UpdateDrink(id, name, n);
            else if (i == 1) menu_->UpdateAddOn(id, name, n);
            else menu_->UpdateDiscount(id, name, static_cast<int>(n));
            status_->Text = "Updated '" + name + "'.";
            Reload();
        } catch (Exception^ ex) {
            ShowError(ex);
        }
    }

    void OnDelete(Object^ sender, EventArgs^ e)
    {
        int i = IndexOf(sender);
        ListView^ lv = tables_[i];
        if (lv->SelectedItems->Count == 0) {
            MessageBox::Show(this, "Select a row in the list first.", "Admin", MessageBoxButtons::OK, MessageBoxIcon::Information);
            return;
        }
        String^ name = lv->SelectedItems[0]->SubItems[1]->Text;
        if (MessageBox::Show(this, "Delete '" + name + "'?", "Admin", MessageBoxButtons::YesNo, MessageBoxIcon::Question)
            != System::Windows::Forms::DialogResult::Yes)
            return;
        int id = Int32::Parse(lv->SelectedItems[0]->SubItems[0]->Text);
        try {
            if (i == 0) menu_->RemoveDrink(id);
            else if (i == 1) menu_->RemoveAddOn(id);
            else menu_->RemoveDiscount(id);
            status_->Text = "Deleted '" + name + "'.";
            Reload();
        } catch (Exception^ ex) {
            ShowError(ex);
        }
    }
};
