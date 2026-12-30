#ifndef CUSTOMER_H
#define CUSTOMER_H

#include "db.h"

typedef struct
{
    int customer_id;
    char name[100];
    char mobile[15];
    char email[100];
    char address[200];
    char dob[15];
    char reg_date[15];
} Customer;

static int customerExists(MYSQL *conn, int id)
{
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt)
    {
        return 0;
    }

    const char *sql = "SELECT COUNT(*) FROM customers WHERE customer_id = ?";
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        mysql_stmt_close(stmt);
        return 0;
    }

    MYSQL_BIND param[1];
    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &id;
    mysql_stmt_bind_param(stmt, param);

    long long cnt = 0;
    MYSQL_BIND res[1];
    memset(res, 0, sizeof(res));
    res[0].buffer_type = MYSQL_TYPE_LONGLONG;
    res[0].buffer = &cnt;
    mysql_stmt_bind_result(stmt, res);

    if (mysql_stmt_execute(stmt) != 0 || mysql_stmt_fetch(stmt) != 0)
    {
        mysql_stmt_close(stmt);
        return 0;
    }

    mysql_stmt_close(stmt);
    return cnt > 0;
}

static void addCustomer(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    Customer c;
    clearInputBuffer();
    printf("Name: ");
    scanf(" %99[^\n]", c.name);
    printf("Mobile: ");
    scanf(" %14s", c.mobile);
    printf("Email: ");
    scanf(" %99s", c.email);
    clearInputBuffer();
    printf("Address: ");
    scanf(" %199[^\n]", c.address);
    printf("DOB (YYYY-MM-DD): ");
    scanf(" %14s", c.dob);
    printf("Registration Date (YYYY-MM-DD): ");
    scanf(" %14s", c.reg_date);

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "INSERT INTO customers (name, mobile, email, address, dob, reg_date) VALUES (?, ?, ?, ?, ?, ?)";
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        printf("Error: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind));
    unsigned long l0 = (unsigned long)strlen(c.name);
    unsigned long l1 = (unsigned long)strlen(c.mobile);
    unsigned long l2 = (unsigned long)strlen(c.email);
    unsigned long l3 = (unsigned long)strlen(c.address);
    unsigned long l4 = (unsigned long)strlen(c.dob);
    unsigned long l5 = (unsigned long)strlen(c.reg_date);

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = c.name;
    bind[0].length = &l0;

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = c.mobile;
    bind[1].length = &l1;

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = c.email;
    bind[2].length = &l2;

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = c.address;
    bind[3].length = &l3;

    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = c.dob;
    bind[4].length = &l4;

    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer = c.reg_date;
    bind[5].length = &l5;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) != 0)
    {
        printf("Insert failed: %s\n", mysql_stmt_error(stmt));
    }
    else
    {
        printf("Customer created with ID: %llu\n", (unsigned long long)mysql_stmt_insert_id(stmt));
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

static void viewCustomers(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    if (mysql_query(conn, "SELECT customer_id, name, mobile, email, dob, reg_date FROM customers") != 0)
    {
        printf("Query error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0)
    {
        printf("No customers found.\n");
        if (res)
        {
            mysql_free_result(res);
        }
        mysql_close(conn);
        return;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)))
    {
        printf("ID: %s | Name: %s | Mobile: %s | Email: %s | DOB: %s | Reg: %s\n",
               row[0], row[1], row[2], row[3], row[4], row[5]);
    }

    mysql_free_result(res);
    mysql_close(conn);
}

static void updateCustomer(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int id;
    printf("Enter Customer ID to update: ");
    scanf("%d", &id);

    if (!customerExists(conn, id))
    {
        printf("Customer not found.\n");
        mysql_close(conn);
        return;
    }

    Customer c;
    clearInputBuffer();
    printf("New Name: ");
    scanf(" %99[^\n]", c.name);
    printf("New Mobile: ");
    scanf(" %14s", c.mobile);
    printf("New Email: ");
    scanf(" %99s", c.email);
    clearInputBuffer();
    printf("New Address: ");
    scanf(" %199[^\n]", c.address);

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "UPDATE customers SET name = ?, mobile = ?, email = ?, address = ? WHERE customer_id = ?";
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind));
    unsigned long l0 = (unsigned long)strlen(c.name);
    unsigned long l1 = (unsigned long)strlen(c.mobile);
    unsigned long l2 = (unsigned long)strlen(c.email);
    unsigned long l3 = (unsigned long)strlen(c.address);

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = c.name;
    bind[0].length = &l0;

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = c.mobile;
    bind[1].length = &l1;

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = c.email;
    bind[2].length = &l2;

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = c.address;
    bind[3].length = &l3;

    bind[4].buffer_type = MYSQL_TYPE_LONG;
    bind[4].buffer = &id;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) != 0)
    {
        printf("Update failed: %s\n", mysql_stmt_error(stmt));
    }
    else
    {
        printf("Customer updated.\n");
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

#endif
