#pragma once
#include "Database.h"
#include "../Interop.h"
#include "../core/Order.h"

// Saves orders and their lines, and reads the figures the end of day report needs,
// so the numbers survive closing and reopening the application.
ref class OrderRepository
{
public:
    explicit OrderRepository(Database^ db) : db_(db) {}

    int NextOrderId()
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("SELECT ISNULL(MAX(Id), 0) + 1 FROM dbo.Orders;", % conn);
        return Convert::ToInt32(cmd.ExecuteScalar());
    }

    int Count()
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("SELECT COUNT(*) FROM dbo.Orders;", % conn);
        return Convert::ToInt32(cmd.ExecuteScalar());
    }

    // Number of completed orders and their total revenue in piastres.
    void Summary(int% completedOrders, long long% revenue)
    {
        completedOrders = 0;
        revenue = 0;
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlCommand cmd("SELECT COUNT(*), ISNULL(SUM(Total), 0) FROM dbo.Orders WHERE Status = @s;", % conn);
        cmd.Parameters->AddWithValue("@s", toNet(statusName(OrderStatus::Completed)));
        SqlDataReader^ rd = cmd.ExecuteReader();
        try {
            if (rd->Read()) {
                completedOrders = rd->GetInt32(0);
                revenue = Database::ToPiastres(rd->GetValue(1));
            }
        }
        finally {
            rd->Close();
        }
    }

    // Inserts the order header or updates it, then rewrites its lines (one transaction).
    void Save(const Order* order)
    {
        String^ customer = toNet(order->customer());
        String^ pricing = toNet(order->customerType().name);
        String^ status = toNet(statusName(order->status()));
        Decimal subtotal = Database::FromPiastres(order->subtotal());
        Decimal total = Database::FromPiastres(order->total());

        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlTransaction^ tx = conn.BeginTransaction();
        try {
            int changed = 0;
            {
                SqlCommand up(
                    "UPDATE dbo.Orders SET Customer = @c, Pricing = @pr, Subtotal = @sub, Total = @tot, Status = @st WHERE Id = @id;",
                    % conn, tx);
                up.Parameters->AddWithValue("@c", customer);
                up.Parameters->AddWithValue("@pr", pricing);
                up.Parameters->AddWithValue("@sub", subtotal);
                up.Parameters->AddWithValue("@tot", total);
                up.Parameters->AddWithValue("@st", status);
                up.Parameters->AddWithValue("@id", order->id());
                changed = up.ExecuteNonQuery();
            }
            if (changed == 0) {
                SqlCommand ins(
                    "INSERT INTO dbo.Orders (Id, Customer, Pricing, Subtotal, Total, Status, CreatedAt) "
                    "VALUES (@id, @c, @pr, @sub, @tot, @st, SYSUTCDATETIME());",
                    % conn, tx);
                ins.Parameters->AddWithValue("@id", order->id());
                ins.Parameters->AddWithValue("@c", customer);
                ins.Parameters->AddWithValue("@pr", pricing);
                ins.Parameters->AddWithValue("@sub", subtotal);
                ins.Parameters->AddWithValue("@tot", total);
                ins.Parameters->AddWithValue("@st", status);
                ins.ExecuteNonQuery();
            }
            {
                SqlCommand clear("DELETE FROM dbo.OrderLines WHERE OrderId = @id;", % conn, tx);
                clear.Parameters->AddWithValue("@id", order->id());
                clear.ExecuteNonQuery();
            }
            for (const auto& item : order->items()) {
                SqlCommand line(
                    "INSERT INTO dbo.OrderLines (OrderId, Description, Price) VALUES (@id, @d, @p);",
                    % conn, tx);
                line.Parameters->AddWithValue("@id", order->id());
                line.Parameters->AddWithValue("@d", toNet(item->getDescription()));
                line.Parameters->AddWithValue("@p", Database::FromPiastres(item->cost()));
                line.ExecuteNonQuery();
            }
            tx->Commit();
        }
        catch (Exception^) {
            tx->Rollback();
            throw;
        }
    }

    // Admin: removes every saved order and its lines (one transaction).
    void DeleteAll()
    {
        SqlConnection conn(db_->Cs());
        conn.Open();
        SqlTransaction^ tx = conn.BeginTransaction();
        try {
            SqlCommand a("DELETE FROM dbo.OrderLines;", % conn, tx);
            a.ExecuteNonQuery();
            SqlCommand b("DELETE FROM dbo.Orders;", % conn, tx);
            b.ExecuteNonQuery();
            tx->Commit();
        }
        catch (Exception^) {
            tx->Rollback();
            throw;
        }
    }

private:
    Database^ db_;
};
