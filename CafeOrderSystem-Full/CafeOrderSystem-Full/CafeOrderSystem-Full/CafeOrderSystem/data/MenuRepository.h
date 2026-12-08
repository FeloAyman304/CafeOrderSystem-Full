#pragma once
#include "Database.h"
#include "../Interop.h"

using namespace System::Collections::Generic;

// One row of the Drinks or AddOns table. (Named MenuEntry because
// System.Windows.Forms already has a class called MenuItem.)
ref class MenuEntry
{
public:
    int Id;
    String^ Name;
    long long Price;   // piastres
    MenuEntry(int id, String^ name, long long price) : Id(id), Name(name), Price(price) {}
};

// One row of the Discounts table: a customer type and its percentage off.
ref class DiscountEntry
{
public:
    int Id;
    String^ Name;
    int Percent;
    DiscountEntry(int id, String^ name, int percent) : Id(id), Name(name), Percent(percent) {}
};

// Reads and writes the drinks, add-ons and discounts tables. The main window reads the menu
// through this class, and the admin screen writes to it. Errors (for example a
// duplicate name) come out as .NET exceptions with the SQL Server message.
ref class MenuRepository
{
public:
    explicit MenuRepository(Database^ db) : db_(db) {}

    List<MenuEntry^>^ Drinks() { return All("dbo.Drinks"); }
    List<MenuEntry^>^ AddOns() { return All("dbo.AddOns"); }

    void AddDrink(String^ name, long long price) { Insert("dbo.Drinks", name, price); }
    void UpdateDrink(int id, String^ name, long long price) { Update("dbo.Drinks", id, name, price); }
    void RemoveDrink(int id) { Remove("dbo.Drinks", id); }

    void AddAddOn(String^ name, long long price) { Insert("dbo.AddOns", name, price); }
    void UpdateAddOn(int id, String^ name, long long price) { Update("dbo.AddOns", id, name, price); }
    void RemoveAddOn(int id) { Remove("dbo.AddOns", id); }

    // Discounts (customer types). Plain data: a name and a percentage.
    List<DiscountEntry^>^ Discounts()
    {
        List<DiscountEntry^>^ items = gcnew List<DiscountEntry^>();
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("SELECT Id, Name, [Percent] FROM dbo.Discounts ORDER BY [Percent], Name;", % conn);
        SqlDataReader^ rd = cmd.ExecuteReader();
        try {
            while (rd->Read())
                items->Add(gcnew DiscountEntry(rd->GetInt32(0), rd->GetString(1), rd->GetInt32(2)));
        }
        finally {
            rd->Close();
        }
        return items;
    }

    void AddDiscount(String^ name, int percent)
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("INSERT INTO dbo.Discounts (Name, [Percent]) VALUES (@n, @p);", % conn);
        cmd.Parameters->AddWithValue("@n", name->Trim());
        cmd.Parameters->AddWithValue("@p", percent);
        cmd.ExecuteNonQuery();
    }

    void UpdateDiscount(int id, String^ name, int percent)
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("UPDATE dbo.Discounts SET Name = @n, [Percent] = @p WHERE Id = @id;", % conn);
        cmd.Parameters->AddWithValue("@n", name->Trim());
        cmd.Parameters->AddWithValue("@p", percent);
        cmd.Parameters->AddWithValue("@id", id);
        cmd.ExecuteNonQuery();
    }

    void RemoveDiscount(int id) { Remove("dbo.Discounts", id); }

private:
    Database^ db_;

    List<MenuEntry^>^ All(String^ table)
    {
        List<MenuEntry^>^ items = gcnew List<MenuEntry^>();
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("SELECT Id, Name, Price FROM " + table + " ORDER BY Name;", % conn);
        SqlDataReader^ rd = cmd.ExecuteReader();
        try {
            while (rd->Read())
                items->Add(gcnew MenuEntry(rd->GetInt32(0), rd->GetString(1), Database::ToPiastres(rd->GetValue(2))));
        }
        finally {
            rd->Close();
        }
        return items;
    }

    void Insert(String^ table, String^ name, long long price)
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("INSERT INTO " + table + " (Name, Price) VALUES (@n, @p);", % conn);
        cmd.Parameters->AddWithValue("@n", name->Trim());
        cmd.Parameters->AddWithValue("@p", Database::FromPiastres(price));
        cmd.ExecuteNonQuery();
    }

    void Update(String^ table, int id, String^ name, long long price)
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("UPDATE " + table + " SET Name = @n, Price = @p WHERE Id = @id;", % conn);
        cmd.Parameters->AddWithValue("@n", name->Trim());
        cmd.Parameters->AddWithValue("@p", Database::FromPiastres(price));
        cmd.Parameters->AddWithValue("@id", id);
        cmd.ExecuteNonQuery();
    }

    void Remove(String^ table, int id)
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("DELETE FROM " + table + " WHERE Id = @id;", % conn);
        cmd.Parameters->AddWithValue("@id", id);
        cmd.ExecuteNonQuery();
    }
};
