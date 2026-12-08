#pragma once
// Conversion helpers between managed System::String and native string (UTF-8).
// The Decorator classes in core/ are plain native C++ and use string,
// the Windows Forms and SQL Server code is managed C++/CLI and uses System::String.
#include <string>
using namespace std;

inline string toStd(System::String^ s)
{
    if (s == nullptr || s->Length == 0) return string();
    cli::array<System::Byte>^ bytes = System::Text::Encoding::UTF8->GetBytes(s);
    pin_ptr<System::Byte> p = &bytes[0];
    return string(reinterpret_cast<const char*>(static_cast<System::Byte*>(p)),
                       static_cast<size_t>(bytes->Length));
}

inline System::String^ toNet(const string& s)
{
    if (s.empty()) return System::String::Empty;
    cli::array<System::Byte>^ bytes = gcnew cli::array<System::Byte>(static_cast<int>(s.size()));
    System::Runtime::InteropServices::Marshal::Copy(
        System::IntPtr(const_cast<char*>(s.data())), bytes, 0, bytes->Length);
    return System::Text::Encoding::UTF8->GetString(bytes);
}

// Money (whole piastres) as text, for example 6000 -> "60.00".
#include "core/Money.h"
inline System::String^ egp(Money piastres)
{
    return toNet(formatMoney(piastres));
}
