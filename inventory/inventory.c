#ifndef INVENTORY_H
#define INVENTORY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <mysql/mysql.h>

extern MYSQL *conn;

void connectDB(void);
void closeDB(void);

void addPurchase(void);

MYSQL *conn = NULL;

void connectDB(void)
{
    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed!\n");
        exit(1);
    }

    if (mysql_real_connect(
            conn,
            "localhost",
            "root",
            "1312",
            "myproject",
            3306,
            NULL,
            0) == NULL)
    {
        printf("Connection failed: %s\n", mysql_error(conn));

        mysql_close(conn);
        conn = NULL;

        exit(1);
    }

    printf("Database connected successfully!\n");
}

void closeDB(void)
{
    if (conn != NULL)
    {
        mysql_close(conn);
        conn = NULL;

        printf("Database connection closed.\n");
    }
}

static void flushInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void addPurchase(void)
{
    int supplier_id, product_id, quantity;
    int previous_stock = 0;
    int new_stock;
    int purchase_id;
    int rc;

    double unit_price, subtotal;

    char product_name[100] = {0};

    MYSQL_STMT *stmt;
    MYSQL_BIND param[5];
    MYSQL_BIND result[2];

    int found_supplier = 0;

    printf("\n====================================\n");
    printf("          PURCHASE ENTRY\n");
    printf("====================================\n");

    printf("Enter Supplier ID: ");

    if (scanf("%d", &supplier_id) != 1 || supplier_id <= 0)
    {
        printf("Invalid Supplier ID!\n");
        flushInput();
        return;
    }

    stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return;
    }

    if (mysql_stmt_prepare(stmt,
        "SELECT supplier_id FROM suppliers WHERE supplier_id = ?", -1))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    memset(param, 0, sizeof(param));
    memset(result, 0, sizeof(result));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &supplier_id;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    result[0].buffer_type = MYSQL_TYPE_LONG;
    result[0].buffer = &found_supplier;

    if (mysql_stmt_bind_result(stmt, result) ||
        mysql_stmt_store_result(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    rc = mysql_stmt_fetch(stmt);

    if (rc == 1)
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    if (rc == MYSQL_NO_DATA)
    {
        printf("Supplier not found!\n");
        mysql_stmt_close(stmt);
        return;
    }

    mysql_stmt_close(stmt);

    printf("Enter Product ID: ");

    if (scanf("%d", &product_id) != 1 || product_id <= 0)
    {
        printf("Invalid Product ID!\n");
        flushInput();
        return;
    }

    stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return;
    }

    if (mysql_stmt_prepare(stmt,
        "SELECT product_name, quantity FROM products WHERE product_id = ?",
        -1))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    memset(param, 0, sizeof(param));
    memset(result, 0, sizeof(result));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &product_id;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    result[0].buffer_type = MYSQL_TYPE_STRING;
    result[0].buffer = product_name;
    result[0].buffer_length = sizeof(product_name) - 1;

    result[1].buffer_type = MYSQL_TYPE_LONG;
    result[1].buffer = &previous_stock;

    if (mysql_stmt_bind_result(stmt, result) ||
        mysql_stmt_store_result(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    rc = mysql_stmt_fetch(stmt);

    if (rc == 1)
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    if (rc == MYSQL_NO_DATA)
    {
        printf("Product not found!\n");
        mysql_stmt_close(stmt);
        return;
    }

    mysql_stmt_close(stmt);

    printf("Enter Quantity: ");

    if (scanf("%d", &quantity) != 1 || quantity <= 0)
    {
        printf("Quantity must be greater than zero!\n");
        flushInput();
        return;
    }

    if (quantity > INT_MAX - previous_stock)
    {
        printf("Quantity too large!\n");
        flushInput();
        return;
    }

    printf("Enter Purchase Price: ");

    if (scanf("%lf", &unit_price) != 1 || !(unit_price > 0) ||
        unit_price > 1e12)
    {
        printf("Invalid Purchase Price!\n");
        flushInput();
        return;
    }

    subtotal = quantity * unit_price;
    new_stock = previous_stock + quantity;

    printf("\nPurchase Details\n");
    printf("------------------------------------\n");
    printf("Product       : %s\n", product_name);
    printf("Quantity      : %d\n", quantity);
    printf("Unit Price    : %.2lf\n", unit_price);
    printf("Total Amount  : %.2lf\n", subtotal);

    if (mysql_query(conn, "START TRANSACTION"))
    {
        printf("Transaction error: %s\n", mysql_error(conn));
        return;
    }

    stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        mysql_query(conn, "ROLLBACK");
        return;
    }

    if (mysql_stmt_prepare(stmt,
        "INSERT INTO purchases "
        "(supplier_id, purchase_date, total_amount) "
        "VALUES (?, CURDATE(), ?)", -1))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    memset(param, 0, sizeof(param));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &supplier_id;

    param[1].buffer_type = MYSQL_TYPE_DOUBLE;
    param[1].buffer = &subtotal;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt))
    {
        printf("Purchase insert failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    purchase_id = (int)mysql_stmt_insert_id(stmt);

    mysql_stmt_close(stmt);

    stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        mysql_query(conn, "ROLLBACK");
        return;
    }

    if (mysql_stmt_prepare(stmt,
        "INSERT INTO purchase_items "
        "(purchase_id, product_id, quantity, unit_price, subtotal) "
        "VALUES (?, ?, ?, ?, ?)", -1))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    memset(param, 0, sizeof(param));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &purchase_id;

    param[1].buffer_type = MYSQL_TYPE_LONG;
    param[1].buffer = &product_id;

    param[2].buffer_type = MYSQL_TYPE_LONG;
    param[2].buffer = &quantity;

    param[3].buffer_type = MYSQL_TYPE_DOUBLE;
    param[3].buffer = &unit_price;

    param[4].buffer_type = MYSQL_TYPE_DOUBLE;
    param[4].buffer = &subtotal;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt))
    {
        printf("Purchase item insert failed: %s\n",
               mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    mysql_stmt_close(stmt);

    stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        mysql_query(conn, "ROLLBACK");
        return;
    }

    if (mysql_stmt_prepare(stmt,
        "UPDATE products SET quantity = quantity + ? "
        "WHERE product_id = ?", -1))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    memset(param, 0, sizeof(param));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &quantity;

    param[1].buffer_type = MYSQL_TYPE_LONG;
    param[1].buffer = &product_id;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt) ||
        mysql_stmt_affected_rows(stmt) != 1)
    {
        printf("Stock update failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        return;
    }

    mysql_stmt_close(stmt);

    if (mysql_query(conn, "COMMIT"))
    {
        printf("Commit failed: %s\n", mysql_error(conn));
        mysql_query(conn, "ROLLBACK");
        return;
    }

    printf("\n====================================\n");
    printf("       PURCHASE SAVED SUCCESSFULLY\n");
    printf("====================================\n");

    printf("Purchase ID    : %d\n", purchase_id);
    printf("Product        : %s\n", product_name);
    printf("Previous Stock : %d\n", previous_stock);
    printf("Purchased Qty  : %d\n", quantity);
    printf("Available Stock: %d\n", new_stock);
    printf("Unit Price     : %.2lf\n", unit_price);
    printf("Total Amount   : %.2lf\n", subtotal);

    printf("====================================\n");
}

int main(void)
{
    connectDB();

    addPurchase();

    closeDB();

    return 0;
}

#endif