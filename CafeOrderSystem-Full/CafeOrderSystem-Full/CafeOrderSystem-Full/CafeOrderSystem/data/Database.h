#pragma once
#include "../AppSettings.h"

using namespace System;
using namespace System::Data;
using namespace System::Data::SqlClient;

// Opens connections to SQL Server (System.Data.SqlClient) and creates the database,
// the tables and the first menu rows when they are missing.
//
// The server is found automatically: AppSettings::DbServer is tried first when it is
// filled in, then the usual local names, and the first server that answers is kept for
// the rest of the session. Every connection string has the same form:
//   Data Source=<server>;Integrated Security=True;Connect Timeout=30;Encrypt=True;
//   TrustServerCertificate=True;ApplicationIntent=ReadWrite;MultiSubnetFailover=False;
//   Initial Catalog=CafeOrderSystem
ref class Database
{
public:
    Database() : server_(nullptr) {}

    // The server that answered, for example "." or "(localdb)\MSSQLLocalDB".
    property String^ Server
    {
        String ^ get() { return ServerOrSetting(); }
    }

        // One connection string, always in the same form.
        String^ ConnectionString(String^ database)
    {
        return BuildConnectionString(ServerOrSetting(), database, 30);
    }

    // The connection string of the cafe database. Each repository call opens its own
    // short connection (ADO.NET pools them).
    String^ Cs() { return ConnectionString(AppSettings::DbName); }

    // Money helpers: the database stores DECIMAL(9,2) in EGP, the program counts piastres.
    static long long ToPiastres(Object^ value)
    {
        Decimal d = Convert::ToDecimal(value);
        return Decimal::ToInt64(Decimal::Round(Decimal::Multiply(d, Decimal(100)), 0));
    }
    static Decimal FromPiastres(long long piastres)
    {
        return Decimal::Divide(Decimal(piastres), Decimal(100));
    }

    void EnsureCreated()
    {
        // 0. Find the server that answers on this computer and keep it for the session.
        DetectServer();

        // 1. Connect to master and create the database if it is missing.
        SqlConnection^ master = gcnew SqlConnection(ConnectionString("master"));
        try {
            try {
                master->Open();
            }
            catch (Exception^ ex) {
                throw gcnew Exception(
                    "Cannot connect to SQL Server (" + ServerOrSetting() + ").\r\n\r\n" + ex->Message +
                    "\r\n\r\nThe server name is chosen in AppSettings.h.");
            }
            try {
                String^ safeName = AppSettings::DbName->Replace("]", "]]");
                String^ literalName = AppSettings::DbName->Replace("'", "''");
                Exec(master, "IF DB_ID(N'" + literalName + "') IS NULL CREATE DATABASE [" + safeName + "];");
            }
            catch (Exception^ ex) {
                throw gcnew Exception(
                    "Connected to SQL Server (" + ServerOrSetting() + ") but could not create the database \"" +
                    AppSettings::DbName + "\".\r\n\r\n" + ex->Message);
            }
        }
        finally {
            master->Close();
        }

        // 2. Open the real database, create the tables and seed the menu.
        SqlConnection^ db = gcnew SqlConnection(Cs());
        try {
            db->Open();
            Exec(db,
                "IF OBJECT_ID(N'dbo.Drinks', N'U') IS NULL "
                "CREATE TABLE dbo.Drinks (Id INT IDENTITY(1,1) PRIMARY KEY, "
                "Name NVARCHAR(60) NOT NULL UNIQUE, Price DECIMAL(9,2) NOT NULL);");
            Exec(db,
                "IF OBJECT_ID(N'dbo.AddOns', N'U') IS NULL "
                "CREATE TABLE dbo.AddOns (Id INT IDENTITY(1,1) PRIMARY KEY, "
                "Name NVARCHAR(60) NOT NULL UNIQUE, Price DECIMAL(9,2) NOT NULL);");
            Exec(db,
                "IF OBJECT_ID(N'dbo.Discounts', N'U') IS NULL "
                "CREATE TABLE dbo.Discounts (Id INT IDENTITY(1,1) PRIMARY KEY, "
                "Name NVARCHAR(60) NOT NULL UNIQUE, [Percent] INT NOT NULL CHECK ([Percent] BETWEEN 0 AND 100));");
            Exec(db,
                "IF OBJECT_ID(N'dbo.Orders', N'U') IS NULL "
                "CREATE TABLE dbo.Orders (Id INT NOT NULL PRIMARY KEY, Customer NVARCHAR(60) NOT NULL, "
                "Pricing NVARCHAR(80) NOT NULL, Subtotal DECIMAL(9,2) NOT NULL, Total DECIMAL(9,2) NOT NULL, "
                "Status NVARCHAR(20) NOT NULL, CreatedAt DATETIME2 NOT NULL);");
            Exec(db,
                "IF OBJECT_ID(N'dbo.OrderLines', N'U') IS NULL "
                "CREATE TABLE dbo.OrderLines (Id INT IDENTITY(1,1) PRIMARY KEY, "
                "OrderId INT NOT NULL REFERENCES dbo.Orders(Id) ON DELETE CASCADE, "
                "Description NVARCHAR(200) NOT NULL, Price DECIMAL(9,2) NOT NULL);");
            SeedIfEmpty(db);
        }
        finally {
            db->Close();
        }
    }

private:
    // The server that answered, or the setting while the search is still running.
    String^ server_;

    String^ ServerOrSetting()
    {
        if (server_ != nullptr) return server_;
        return String::IsNullOrEmpty(AppSettings::DbServer) ? "." : AppSettings::DbServer;
    }

    // Data Source=<server>;Integrated Security=True;Connect Timeout=<timeout>;Encrypt=True;
    // TrustServerCertificate=True;ApplicationIntent=ReadWrite;MultiSubnetFailover=False;
    // Initial Catalog=<database>
    static String^ BuildConnectionString(String^ server, String^ database, int timeout)
    {
        String^ text = "Data Source=" + server + ";";
        if (String::IsNullOrEmpty(AppSettings::DbUser)) {
            text += "Integrated Security=True;";          // Windows login
        }
        else {
            text += "User ID=" + AppSettings::DbUser + ";Password=" + AppSettings::DbPassword + ";";
        }
        text += "Connect Timeout=" + timeout.ToString() + ";";
        text += "Encrypt=True;";
        text += "TrustServerCertificate=True;";
        text += "ApplicationIntent=ReadWrite;";
        text += "MultiSubnetFailover=False;";
        text += "Initial Catalog=" + database + ";";
        return text;
    }

    // Tries the candidates in order with a short timeout, and keeps the first that answers.
    void DetectServer()
    {
        if (server_ != nullptr) return;

        cli::array<String^>^ candidates = gcnew cli::array<String^>(6);
        candidates[0] = AppSettings::DbServer;      // may be empty: then only the defaults are tried
        candidates[1] = ".";
        candidates[2] = ".\\SQLEXPRESS";
        candidates[3] = "(localdb)\\MSSQLLocalDB";
        candidates[4] = "localhost";
        candidates[5] = "127.0.0.1,1433";

        System::Text::StringBuilder^ tried = gcnew System::Text::StringBuilder();
        for (int i = 0; i < candidates->Length; i++) {
            String^ name = candidates[i];
            if (String::IsNullOrEmpty(name)) continue;
            if (AlreadyListed(candidates, i)) continue;      // the setting may repeat a default
            String^ error = "";
            if (CanConnect(name, error)) {
                server_ = name;
                return;
            }
            tried->Append("  ")->Append(name)->Append("   ->   ")->Append(FirstLine(error))->Append("\r\n");
        }
        throw gcnew Exception(NoServerMessage(tried->ToString()));
    }

    static bool AlreadyListed(cli::array<String^>^ names, int upTo)
    {
        for (int j = 0; j < upTo; j++) {
            if (String::Equals(names[j], names[upTo], StringComparison::OrdinalIgnoreCase)) return true;
        }
        return false;
    }

    static bool CanConnect(String^ server, String^% error)
    {
        error = "";
        try {
            // LocalDB starts on the first connection, so it gets a longer timeout.
            int timeout = IsLocalDb(server) ? 20 : 5;
            SqlConnection^ probe = gcnew SqlConnection(BuildConnectionString(server, "master", timeout));
            try {
                probe->Open();
            }
            finally {
                probe->Close();
            }
            return true;
        }
        catch (Exception^ ex) {
            error = ex->Message;
            return false;
        }
    }

    static bool IsLocalDb(String^ server)
    {
        return server->StartsWith("(localdb)", StringComparison::OrdinalIgnoreCase);
    }

    // One short line per server in the message, instead of the whole SQL Server error.
    static String^ FirstLine(String^ text)
    {
        if (String::IsNullOrEmpty(text)) return "no answer";
        int cut = text->IndexOf("\r\n", StringComparison::Ordinal);
        if (cut < 0) cut = text->IndexOf('\n');
        String^ line = (cut < 0) ? text : text->Substring(0, cut);
        if (line->Length > 160) line = line->Substring(0, 160) + "...";
        return line;
    }

    static String^ NoServerMessage(String^ tried)
    {
        System::Text::StringBuilder^ m = gcnew System::Text::StringBuilder();
        m->Append("No SQL Server answered on this computer.\r\n\r\nTried:\r\n");
        m->Append(tried);
        m->Append("\r\nThree ways to fix it:\r\n");
        m->Append("1. Start the SQL Server service: press Win+R, type services.msc, find \"SQL Server (MSSQLSERVER)\" "
            "or \"SQL Server (SQLEXPRESS)\", right click it and choose Start.\r\n");
        m->Append("2. Install LocalDB: open Visual Studio Installer, press Modify, tick \"Data storage and processing\", "
            "install it, then run the program again.\r\n");
        m->Append("3. Type the server name yourself: open AppSettings.h and set DbServer to your server, "
            "for example \".\\SQLEXPRESS\" or \"(localdb)\\MSSQLLocalDB\".\r\n");
        return m->ToString();
    }

    static void Exec(SqlConnection^ c, String^ sql)
    {
        SqlCommand cmd(sql, c);
        cmd.ExecuteNonQuery();
    }

    static bool IsEmpty(SqlConnection^ c, String^ table)
    {
        SqlCommand cmd("SELECT COUNT(*) FROM " + table + ";", c);
        return Convert::ToInt32(cmd.ExecuteScalar()) == 0;
    }

    static void Insert(SqlConnection^ c, String^ table, String^ name, long long piastres)
    {
        SqlCommand cmd("INSERT INTO " + table + " (Name, Price) VALUES (@n, @p);", c);
        cmd.Parameters->AddWithValue("@n", name);
        cmd.Parameters->AddWithValue("@p", FromPiastres(piastres));
        cmd.ExecuteNonQuery();
    }

    static void InsertDiscount(SqlConnection^ c, String^ name, int percent)
    {
        SqlCommand cmd("INSERT INTO dbo.Discounts (Name, [Percent]) VALUES (@n, @p);", c);
        cmd.Parameters->AddWithValue("@n", name);
        cmd.Parameters->AddWithValue("@p", percent);
        cmd.ExecuteNonQuery();
    }

    static void SeedIfEmpty(SqlConnection^ c)
    {
        if (IsEmpty(c, "dbo.Drinks")) {
            Insert(c, "dbo.Drinks", "Espresso", 3000);
            Insert(c, "dbo.Drinks", "Latte", 4500);
            Insert(c, "dbo.Drinks", "Tea", 2000);
        }
        if (IsEmpty(c, "dbo.AddOns")) {
            Insert(c, "dbo.AddOns", "Milk", 500);
            Insert(c, "dbo.AddOns", "Sugar", 200);
            Insert(c, "dbo.AddOns", "Caramel", 1000);
            Insert(c, "dbo.AddOns", "Extra Shot", 1500);
        }
        if (IsEmpty(c, "dbo.Discounts")) {
            InsertDiscount(c, "Regular (no discount)", 0);
            InsertDiscount(c, "Student", 15);
            InsertDiscount(c, "Loyalty member", 10);
            InsertDiscount(c, "Happy Hour", 20);
        }
    }
};
