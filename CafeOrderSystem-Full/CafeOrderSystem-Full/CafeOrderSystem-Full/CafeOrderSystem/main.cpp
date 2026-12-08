// Cafe Order System - C++/CLI Windows Forms. Decorator, Factory Method and Observer.
#using <System.dll>
#using <System.Data.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>

#include "Interop.h"
#include "data/Database.h"
#include "data/MenuRepository.h"
#include "data/OrderRepository.h"
#include "ui/MainForm.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThread]
int main(cli::array<String^>^ args)
{
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    try {
        // Database first: connect, create it and the tables, seed the menu if empty.
        Database^ database = gcnew Database();
        database->EnsureCreated();

        MenuRepository^ menu = gcnew MenuRepository(database);
        OrderRepository^ orders = gcnew OrderRepository(database);

        Application::Run(gcnew MainForm(menu, orders));
        return 0;
    } catch (Exception^ ex) {
        // A readable window instead of a silent exit.
        MessageBox::Show(ex->Message, "Cafe Order System", MessageBoxButtons::OK, MessageBoxIcon::Error);
        return 1;
    }
}
