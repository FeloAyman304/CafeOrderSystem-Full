#pragma once
// Small drawing helpers so the Windows Forms controls look like the styled design:
// one palette, rounded white cards, pill shaped colored buttons, a blue header.
using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Windows::Forms;

ref class UiKit abstract sealed
{
public:
    static Color Accent()    { return Color::FromArgb(0x4C, 0x6F, 0xFF); }
    static Color AccentDark(){ return Color::FromArgb(0x3F, 0x5C, 0xE6); }
    static Color AccentDarker(){ return Color::FromArgb(0x35, 0x50, 0xCC); }
    static Color PageBack()  { return Color::FromArgb(0xF4, 0xF6, 0xFB); }
    static Color Border()    { return Color::FromArgb(0xE3, 0xE8, 0xF0); }
    static Color Text()      { return Color::FromArgb(0x1F, 0x29, 0x37); }
    static Color Muted()     { return Color::FromArgb(0x6B, 0x72, 0x80); }
    static Color Danger()    { return Color::FromArgb(0xD6, 0x45, 0x45); }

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
        BackColor = Color::White;
    }

protected:
    virtual void OnPaint(PaintEventArgs^ e) override
    {
        Graphics^ g = e->Graphics;
        g->Clear(Parent != nullptr ? Parent->BackColor : UiKit::PageBack());
        g->SmoothingMode = SmoothingMode::AntiAlias;
        GraphicsPath^ path = UiKit::RoundRect(RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f), 12.0f);
        SolidBrush fill(Color::White);
        Pen pen(UiKit::Border());
        g->FillPath(%fill, path);
        g->DrawPath(%pen, path);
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
        Font = UiKit::Font(9.5f, true);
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
        g->FillPath(%fill, path);
        if (OutlineColor != Color::Empty) {
            Pen pen(OutlineColor);
            g->DrawPath(%pen, path);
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
    static void Primary(RoundButton^ b) { }
    static void Outlined(RoundButton^ b)
    {
        b->Style(Color::White, UiKit::PageBack(), Color::FromArgb(0xE9, 0xED, 0xF5), UiKit::Text(), UiKit::Border());
    }
    static void OnHeader(RoundButton^ b)   // white button on the blue header
    {
        b->Style(Color::White, Color::FromArgb(0xEE, 0xF2, 0xFF), Color::FromArgb(0xDD, 0xE5, 0xFF), UiKit::Accent(), Color::Empty);
    }
    static void Colored(RoundButton^ b, int r, int g, int bl)
    {
        Color c = Color::FromArgb(r, g, bl);
        b->Style(c, ControlPaint::Dark(c, 0.05f), ControlPaint::Dark(c, 0.12f), Color::White, Color::Empty);
    }
};
