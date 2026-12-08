#pragma once
// Everything that a person may need to change is kept here, in one place.
ref class AppSettings abstract sealed
{
public:
    // ---- Database ----
    // The program finds the SQL Server by itself: it tries this setting first when it is
    // filled in, then ".", ".\\SQLEXPRESS", "(localdb)\\MSSQLLocalDB", "localhost" and
    // "127.0.0.1,1433", and keeps the first one that answers.
    // Leave it empty to let the program decide. To force one server, type its name here,
    // for example ".\\SQLEXPRESS" or "(localdb)\\MSSQLLocalDB".
    literal System::String^ DbServer   = "";
    literal System::String^ DbName     = "CafeOrderSystem";
    literal System::String^ DbUser     = "";   // empty = Windows login
    literal System::String^ DbPassword = "";

    // The connection string the program builds, in this form:
    // Data Source=<server>;Integrated Security=True;Connect Timeout=30;Encrypt=True;
    // Trust Server Certificate=True;Application Intent=ReadWrite;Multi Subnet Failover=False;
    // Initial Catalog=CafeOrderSystem
    // While it looks for the server it uses the same form with Connect Timeout=5 (20 for
    // LocalDB, which has to start), so a name that does not exist does not hang the program.

    // ---- Admin login ----
    // Shown in the report on purpose: this is a course project, not a production system.
    literal System::String^ AdminUser     = "admin";
    literal System::String^ AdminPassword = "admin123";
};
