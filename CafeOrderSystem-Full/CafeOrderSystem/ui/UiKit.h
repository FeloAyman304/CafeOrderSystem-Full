#pragma once
// Small drawing helpers so the Windows Forms controls look like the styled design:
// one palette, rounded cream cards, pill shaped colored buttons, a warm brown header.
using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Collections::Generic;
using namespace System::Windows::Forms;

ref class UiKit abstract sealed
{
public:
    // Warm cafe palette: roasted brown for the header, cream page, soft caramel highlights.
    static Color Accent() { return Color::FromArgb(0x6B, 0x4A, 0x33); }   // mocha brown
    static Color AccentDark() { return Color::FromArgb(0x57, 0x3B, 0x28); }
    static Color AccentDarker() { return Color::FromArgb(0x45, 0x2E, 0x1F); }
    static Color PageBack() { return Color::FromArgb(0xF6, 0xEF, 0xE5); }   // warm cream
    static Color Card() { return Color::FromArgb(0xFF, 0xFC, 0xF7); }   // warm white card
    static Color Border() { return Color::FromArgb(0xE7, 0xDA, 0xCA); }
    static Color Text() { return Color::FromArgb(0x33, 0x27, 0x1E); }
    static Color Muted() { return Color::FromArgb(0x8B, 0x7A, 0x69); }
    static Color Danger() { return Color::FromArgb(0xB0, 0x48, 0x3C); }   // soft brick
    static Color Gold() { return Color::FromArgb(0xC0, 0x8A, 0x4E); }   // caramel
    static Color Sage() { return Color::FromArgb(0x6E, 0x8A, 0x5E); }   // olive green
    static Color Taupe() { return Color::FromArgb(0x9C, 0x8B, 0x7A); }
    static Color SoftFill() { return Color::FromArgb(0xF3, 0xE8, 0xDA); }   // hover / selection
    static Color OnHeader() { return Color::FromArgb(0xFB, 0xF3, 0xE9); }   // cream text on the header

    static GraphicsPath^ RoundRect(RectangleF r, float radius)
    {
        float d = radius * 2.0f;
        GraphicsPath^ p = gcnew GraphicsPath();
        p->AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
        p->AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
        p->AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
        p->AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
        p->CloseFigure();
        return p;
    }

    static System::Drawing::Font^ Font(float size, bool bold)
    {
        return gcnew System::Drawing::Font("Segoe UI", size, bold ? FontStyle::Bold : FontStyle::Regular);
    }

    static Label^ MakeLabel(String^ text, int x, int y, int w, int h, float size, bool bold, Color fore, Color back)
    {
        Label^ l = gcnew Label();
        l->Text = text;
        l->Location = Point(x, y);
        l->Size = System::Drawing::Size(w, h);
        l->Font = Font(size, bold);
        l->ForeColor = fore;
        l->BackColor = back;
        return l;
    }
};

// A white card with rounded corners and a thin border.
ref class RoundedPanel : public Panel
{
public:
    RoundedPanel()
    {
        SetStyle(ControlStyles::UserPaint | ControlStyles::AllPaintingInWmPaint |
            ControlStyles::OptimizedDoubleBuffer | ControlStyles::ResizeRedraw, true);
        BackColor = UiKit::Card();
    }

protected:
    virtual void OnPaint(PaintEventArgs^ e) override
    {
        Graphics^ g = e->Graphics;
        g->Clear(Parent != nullptr ? Parent->BackColor : UiKit::PageBack());
        g->SmoothingMode = SmoothingMode::AntiAlias;
        GraphicsPath^ path = UiKit::RoundRect(RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f), 14.0f);
        SolidBrush fill(UiKit::Card());
        Pen pen(UiKit::Border());
        g->FillPath(% fill, path);
        g->DrawPath(% pen, path);
        delete path;
    }
};

// A pill shaped button. Static = true makes it a non clickable badge.
ref class RoundButton : public Button
{
public:
    Color Fill;
    Color HoverFill;
    Color PressFill;
    Color TextColor;
    Color OutlineColor;   // Color::Empty = no outline
    bool  Static;

    RoundButton()
    {
        SetStyle(ControlStyles::UserPaint | ControlStyles::AllPaintingInWmPaint |
            ControlStyles::OptimizedDoubleBuffer | ControlStyles::ResizeRedraw, true);
        FlatStyle = System::Windows::Forms::FlatStyle::Flat;
        FlatAppearance->BorderSize = 0;
        Font = UiKit::Font(10.0f, true);
        Fill = UiKit::Accent();
        HoverFill = UiKit::AccentDark();
        PressFill = UiKit::AccentDarker();
        TextColor = Color::White;
        OutlineColor = Color::Empty;
        Static = false;
        hover_ = false;
        down_ = false;
        Cursor = Cursors::Hand;
    }

    // Colors in one call.
    void Style(Color fill, Color hover, Color press, Color text, Color outline)
    {
        Fill = fill; HoverFill = hover; PressFill = press; TextColor = text; OutlineColor = outline;
        Invalidate();
    }

protected:
    virtual void OnMouseEnter(EventArgs^ e) override { hover_ = true; Invalidate(); Button::OnMouseEnter(e); }
    virtual void OnMouseLeave(EventArgs^ e) override { hover_ = false; down_ = false; Invalidate(); Button::OnMouseLeave(e); }
    virtual void OnMouseDown(MouseEventArgs^ e) override { down_ = true; Invalidate(); Button::OnMouseDown(e); }
    virtual void OnMouseUp(MouseEventArgs^ e) override { down_ = false; Invalidate(); Button::OnMouseUp(e); }

    virtual void OnPaint(PaintEventArgs^ e) override
    {
        Graphics^ g = e->Graphics;
        g->Clear(Parent != nullptr ? Parent->BackColor : UiKit::PageBack());
        g->SmoothingMode = SmoothingMode::AntiAlias;

        Color c = Fill;
        if (!Static) {
            if (down_) c = PressFill;
            else if (hover_) c = HoverFill;
        }
        GraphicsPath^ path = UiKit::RoundRect(RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f), Height / 2.0f - 1.0f);
        SolidBrush fill(c);
        g->FillPath(% fill, path);
        if (OutlineColor != Color::Empty) {
            Pen pen(OutlineColor);
            g->DrawPath(% pen, path);
        }
        delete path;
        TextRenderer::DrawText(g, Text, Font, System::Drawing::Rectangle(0, 0, Width, Height), TextColor,
            TextFormatFlags::HorizontalCenter | TextFormatFlags::VerticalCenter | TextFormatFlags::SingleLine);
    }

private:
    bool hover_;
    bool down_;
};

// Ready made button styles used on the screens.
ref class Buttons abstract sealed
{
public:
    static RoundButton^ Make(String^ text, int x, int y, int w, int h)
    {
        RoundButton^ b = gcnew RoundButton();
        b->Text = text;
        b->Location = Point(x, y);
        b->Size = System::Drawing::Size(w, h);
        return b;
    }
    static void Primary(RoundButton^ b) {}
    static void Outlined(RoundButton^ b)   // quiet button on a card
    {
        b->Style(UiKit::Card(), UiKit::SoftFill(), Color::FromArgb(0xEA, 0xDD, 0xCB), UiKit::Text(), UiKit::Border());
    }
    static void OnHeader(RoundButton^ b)   // cream button on the brown header
    {
        b->Style(UiKit::OnHeader(), Color::FromArgb(0xF4, 0xE9, 0xDA), Color::FromArgb(0xEC, 0xDE, 0xC9), UiKit::Accent(), Color::Empty);
    }
    static void Colored(RoundButton^ b, int r, int g, int bl)
    {
        Color c = Color::FromArgb(r, g, bl);
        b->Style(c, ControlPaint::Dark(c, 0.05f), ControlPaint::Dark(c, 0.12f), Color::White, Color::Empty);
    }
};

// Layout helpers: cards are built from TableLayoutPanels so everything stretches with the window
// (no fixed pixel positions inside a card).
ref class Lay abstract sealed
{
public:
    static TableLayoutPanel^ Grid(Color back)
    {
        TableLayoutPanel^ t = gcnew TableLayoutPanel();
        t->Dock = DockStyle::Fill;
        t->BackColor = back;
        t->Margin = System::Windows::Forms::Padding(0);
        return t;
    }
    // Adds a row (or column) style. Percent = share of the free space, otherwise a fixed size in pixels.
    static void Row(TableLayoutPanel^ t, bool percent, float v)
    {
        t->RowStyles->Add(gcnew RowStyle(percent ? SizeType::Percent : SizeType::Absolute, v));
        t->RowCount = t->RowStyles->Count;
    }
    static void Col(TableLayoutPanel^ t, bool percent, float v)
    {
        t->ColumnStyles->Add(gcnew ColumnStyle(percent ? SizeType::Percent : SizeType::Absolute, v));
        t->ColumnCount = t->ColumnStyles->Count;
    }
    static RoundedPanel^ Card()
    {
        RoundedPanel^ c = gcnew RoundedPanel();
        c->Dock = DockStyle::Fill;
        c->Margin = System::Windows::Forms::Padding(8);
        c->Padding = System::Windows::Forms::Padding(18, 14, 18, 16);
        return c;
    }
    static Label^ Text(String^ text, float size, bool bold, Color fore)
    {
        Label^ l = gcnew Label();
        l->Text = text;
        l->AutoSize = false;
        l->Dock = DockStyle::Fill;
        l->TextAlign = ContentAlignment::MiddleLeft;
        l->Font = UiKit::Font(size, bold);
        l->ForeColor = fore;
        l->BackColor = UiKit::Card();
        l->Margin = System::Windows::Forms::Padding(0);
        return l;
    }
    static Label^ Align(String^ text, float size, bool bold, Color fore, ContentAlignment align)
    {
        Label^ l = Text(text, size, bold, fore);
        l->TextAlign = align;
        return l;
    }
    static Label^ Title(String^ text) { return Text(text, 12.5f, true, UiKit::Text()); }
    static Label^ Hint(String^ text) { return Text(text, 9.5f, false, UiKit::Muted()); }
    static void Stretch(Control^ c, int margin)
    {
        c->Dock = DockStyle::Fill;
        c->Margin = System::Windows::Forms::Padding(margin);
    }
};

// One row of a receipt: a line of the order (Sub = false) or one priced part of it (Sub = true).
ref class ReceiptRow
{
public:
    String^ Text;
    String^ Price;
    bool Sub;
    ReceiptRow(String^ text, String^ price, bool sub) : Text(text), Price(price), Sub(sub) {}
};

// A styled replacement for the plain Windows MessageBox, so every popup matches the screens:
// borderless window, brown band with the title, cream card, pill buttons.
//   Info()    a message with one Close button.
//   Ask()     a Yes/No question; the safe answer is the default button.
//   Receipt() a receipt: one row per order line, then subtotal, pricing, and the total in big type.
// Layout is a two-row grid (band 84 px, card below), the same shape as the other dialogs, so the
// band can never cover the content.
ref class StyledDialog : public Form
{
public:
    static void Info(IWin32Window^ owner, String^ title, String^ message)
    {
        StyledDialog^ d = gcnew StyledDialog(title, nullptr, 540, 320);
        d->SetBody(MessageBody(message), true);
        d->AddButton("Close", 1, System::Windows::Forms::DialogResult::OK, true);
        d->ShowDialog(owner);
    }

    static bool Ask(IWin32Window^ owner, String^ title, String^ message,
        String^ yesText, String^ noText, bool danger)
    {
        StyledDialog^ d = gcnew StyledDialog(title, nullptr, 560, 340);
        d->SetBody(MessageBody(message), true);
        d->AddButton(noText, 0, System::Windows::Forms::DialogResult::Cancel, true);
        d->AddButton(yesText, danger ? 2 : 1, System::Windows::Forms::DialogResult::OK, false);
        return d->ShowDialog(owner) == System::Windows::Forms::DialogResult::OK;
    }

    static void Receipt(IWin32Window^ owner, String^ title, String^ subtitle,
        List<ReceiptRow^>^ rows,
        String^ subtotal, String^ pricing, String^ total)
    {
        int body = 0;
        for each (ReceiptRow ^ rr in rows)
            body += rr->Sub ? 22 : 28;
        int h = 212 + body + 120;   // band + card padding + rows + gap + subtotal + pricing + total + buttons
        if (h > 760) h = 760;
        StyledDialog^ d = gcnew StyledDialog(title, subtitle, 580, h);

        TableLayoutPanel^ g = Lay::Grid(UiKit::Card());
        Lay::Col(g, true, 100.0f);
        Lay::Col(g, false, 150.0f);
        int r = 0;
        for each (ReceiptRow ^ rr in rows) {
            Lay::Row(g, false, rr->Sub ? 22.0f : 28.0f);
            Label^ left = Lay::Align(rr->Text, rr->Sub ? 9.5f : 10.5f, !rr->Sub,
                rr->Sub ? UiKit::Muted() : UiKit::Text(), ContentAlignment::MiddleLeft);
            if (rr->Sub) left->Padding = System::Windows::Forms::Padding(18, 0, 0, 0);
            g->Controls->Add(left, 0, r);
            g->Controls->Add(Lay::Align(rr->Price, rr->Sub ? 9.5f : 10.5f, false,
                rr->Sub ? UiKit::Muted() : UiKit::Text(), ContentAlignment::MiddleRight), 1, r);
            ++r;
        }
        Lay::Row(g, false, 12.0f);   // breathing space between the lines and the figures
        ++r;
        Lay::Row(g, false, 28.0f);
        Label^ sub = Lay::Align(subtotal, 10.0f, false, UiKit::Muted(), ContentAlignment::MiddleLeft);
        g->Controls->Add(sub, 0, r);
        g->SetColumnSpan(sub, 2);
        ++r;
        Lay::Row(g, false, 28.0f);
        Label^ pr = Lay::Align(pricing, 10.0f, false, UiKit::Muted(), ContentAlignment::MiddleLeft);
        g->Controls->Add(pr, 0, r);
        g->SetColumnSpan(pr, 2);
        ++r;
        Lay::Row(g, false, 52.0f);
        g->Controls->Add(Lay::Align("Total", 12.5f, true, UiKit::Text(), ContentAlignment::MiddleLeft), 0, r);
        g->Controls->Add(Lay::Align(total, 18.0f, true, UiKit::Accent(), ContentAlignment::MiddleRight), 1, r);

        // The grid keeps its own height and sits at the top of the body, so a receipt with many
        // lines scrolls inside the body instead of squeezing the total off the bottom.
        g->Dock = DockStyle::Top;
        g->Height = body + 12 + 28 + 28 + 52;
        d->SetBody(g, false);
        d->AddButton("Close", 1, System::Windows::Forms::DialogResult::OK, true);
        d->ShowDialog(owner);
    }

private:
    Panel^ body_;
    TableLayoutPanel^ bar_;

    StyledDialog(String^ title, String^ subtitle, int width, int height)
    {
        Text = title;
        ClientSize = System::Drawing::Size(width, height);
        StartPosition = FormStartPosition::CenterParent;
        BackColor = UiKit::PageBack();
        Font = UiKit::Font(10.0f, false);
        ForeColor = UiKit::Text();
        MinimizeBox = false;
        MaximizeBox = false;
        ShowInTaskbar = false;
        // No window caption: the brown band is the title, so nothing sits over the content.
        FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;

        TableLayoutPanel^ root = Lay::Grid(UiKit::PageBack());
        root->Padding = System::Windows::Forms::Padding(0);
        Lay::Col(root, true, 100.0f);
        Lay::Row(root, false, 84.0f);    // 0: the brown band
        Lay::Row(root, true, 100.0f);    // 1: the card

        Panel^ band = gcnew Panel();
        band->Dock = DockStyle::Fill;
        band->BackColor = UiKit::Accent();
        band->Margin = System::Windows::Forms::Padding(0);
        TableLayoutPanel^ bt = Lay::Grid(UiKit::Accent());
        Lay::Col(bt, true, 100.0f);
        Lay::Row(bt, false, 38.0f);
        Lay::Row(bt, false, 24.0f);
        bt->Padding = System::Windows::Forms::Padding(22, 12, 22, 10);   // 12 + 38 + 24 + 10 = 84
        Label^ t1 = Lay::Align(title, 16.0f, true, UiKit::OnHeader(), ContentAlignment::MiddleLeft);
        t1->BackColor = UiKit::Accent();
        bt->Controls->Add(t1, 0, 0);
        if (subtitle != nullptr && subtitle->Length > 0) {
            Label^ t2 = Lay::Align(subtitle, 9.5f, false, Color::FromArgb(0xE9, 0xD8, 0xC6), ContentAlignment::MiddleLeft);
            t2->BackColor = UiKit::Accent();
            bt->Controls->Add(t2, 0, 1);
        }
        band->Controls->Add(bt);
        root->Controls->Add(band, 0, 0);

        RoundedPanel^ card = gcnew RoundedPanel();
        card->Dock = DockStyle::Fill;
        card->Margin = System::Windows::Forms::Padding(16, 14, 16, 14);
        card->Padding = System::Windows::Forms::Padding(18, 14, 18, 16);

        TableLayoutPanel^ inner = Lay::Grid(UiKit::Card());
        Lay::Col(inner, true, 100.0f);
        Lay::Row(inner, true, 100.0f);   // 0: the content
        Lay::Row(inner, false, 52.0f);   // 1: the buttons

        body_ = gcnew Panel();
        body_->Dock = DockStyle::Fill;
        body_->BackColor = UiKit::Card();
        body_->AutoScroll = true;
        body_->Margin = System::Windows::Forms::Padding(0, 0, 0, 8);
        inner->Controls->Add(body_, 0, 0);

        bar_ = Lay::Grid(UiKit::Card());
        Lay::Row(bar_, true, 100.0f);
        inner->Controls->Add(bar_, 0, 1);

        card->Controls->Add(inner);
        root->Controls->Add(card, 0, 1);
        Controls->Add(root);
    }

    void SetBody(Control^ c, bool fill)
    {
        if (fill) c->Dock = DockStyle::Fill;
        body_->Controls->Add(c);
    }

    // kind: 0 outlined, 1 filled accent, 2 filled danger.
    void AddButton(String^ text, int kind, System::Windows::Forms::DialogResult result, bool isDefault)
    {
        // One filler column on the left, then a fixed slot per button, so the buttons sit on the
        // right and a single button does not stretch across the whole dialog.
        if (bar_->ColumnCount == 0)
            Lay::Col(bar_, true, 100.0f);
        Lay::Col(bar_, false, 150.0f);
        int col = bar_->ColumnCount - 1;
        RoundButton^ b = Buttons::Make(text, 0, 0, 140, 40);
        if (kind == 0) Buttons::Outlined(b);
        else if (kind == 2) Buttons::Colored(b, 0xB0, 0x48, 0x3C);
        Lay::Stretch(b, 4);
        b->DialogResult = result;
        bar_->Controls->Add(b, col, 0);
        if (isDefault) AcceptButton = b;
        if (result == System::Windows::Forms::DialogResult::Cancel) CancelButton = b;
    }

    // Short text is a wrapping label; long text (a database error) gets a read-only box so it
    // can be scrolled and copied.
    static Control^ MessageBody(String^ message)
    {
        if (message->Length <= 240) {
            Label^ l = Lay::Align(message, 10.5f, false, UiKit::Text(), ContentAlignment::TopLeft);
            l->Padding = System::Windows::Forms::Padding(2, 4, 2, 4);
            return l;
        }
        TextBox^ t = gcnew TextBox();
        t->Multiline = true;
        t->ReadOnly = true;
        t->WordWrap = true;
        t->ScrollBars = System::Windows::Forms::ScrollBars::Vertical;
        t->BorderStyle = System::Windows::Forms::BorderStyle::None;
        t->BackColor = UiKit::Card();
        t->ForeColor = UiKit::Text();
        t->Font = UiKit::Font(10.0f, false);
        t->TabStop = false;
        t->Text = message;
        return t;
    }
};
