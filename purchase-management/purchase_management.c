#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <mysql/mysql.h>

#define DEFAULT_CONFIG_FILE "db.cfg"
#define MAX_ITEMS 50

#define FETCH_OK(rc) ((rc) == 0 || (rc) == MYSQL_DATA_TRUNCATED)

typedef struct
{
    char host[128];
    char user[64];
    char password[128];
    char database[64];
    unsigned int port;
} DBConfig;

typedef struct
{
    int purchase_id;
    int supplier_id;
    int product_id;
    int quantity;
    double unit_price;
    double subtotal;
    char product_name[100];
    int previous_stock;
} Purchase;

MYSQL *conn = NULL;

static char *trim(char *s)
{
    char *end;

    while (*s && isspace((unsigned char)*s))
        s++;

    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1]))
        *--end = '\0';

    return s;
}

static void setDefaults(DBConfig *cfg)
{
    strcpy(cfg->host, "localhost");
    strcpy(cfg->user, "root");
    strcpy(cfg->password, "YOUR_PASSWORD");
    strcpy(cfg->database, "db_name");
    cfg->port = 3306;
}

static void writeTemplate(const char *path, const DBConfig *cfg)
{
    FILE *fp = fopen(path, "w");

    if (fp == NULL)
        return;

    fprintf(fp, "# Database configuration\n");
    fprintf(fp, "host=%s\n", cfg->host);
    fprintf(fp, "user=%s\n", cfg->user);
    fprintf(fp, "password=%s\n", cfg->password);
    fprintf(fp, "database=%s\n", cfg->database);
    fprintf(fp, "port=%u\n", cfg->port);

    fclose(fp);
}

static void loadConfig(DBConfig *cfg, const char *path)
{
    FILE *fp;
    char line[512];

    setDefaults(cfg);

    fp = fopen(path, "r");

    if (fp == NULL)
    {
        writeTemplate(path, cfg);
        printf("Config file '%s' not found. A template was created.\n", path);
        printf("Edit it with your real credentials and run again.\n");
        exit(1);
    }

    while (fgets(line, sizeof(line), fp))
    {
        char *key, *value, *eq;
        size_t len;

        key = trim(line);

        if (*key == '\0' || *key == '#' || *key == ';')
            continue;

        eq = strchr(key, '=');
        if (eq == NULL)
            continue;

        *eq = '\0';
        value = trim(eq + 1);
        key = trim(key);

        len = strlen(value);
        if (len >= 2 &&
            ((value[0] == '"' && value[len - 1] == '"') ||
             (value[0] == '\'' && value[len - 1] == '\'')))
        {
            value[len - 1] = '\0';
            value++;
        }

        if (strcmp(key, "host") == 0)
            snprintf(cfg->host, sizeof(cfg->host), "%s", value);
        else if (strcmp(key, "user") == 0)
            snprintf(cfg->user, sizeof(cfg->user), "%s", value);
        else if (strcmp(key, "password") == 0)
            snprintf(cfg->password, sizeof(cfg->password), "%s", value);
        else if (strcmp(key, "database") == 0 || strcmp(key, "db_name") == 0)
            snprintf(cfg->database, sizeof(cfg->database), "%s", value);
        else if (strcmp(key, "port") == 0)
            cfg->port = (unsigned int)atoi(value);
    }

    fclose(fp);
}

static int checkTables(void)
{
    const char *tables[] = {"suppliers", "products", "purchases", "purchase_items"};
    char query[96];

    for (size_t i = 0; i < sizeof(tables) / sizeof(tables[0]); i++)
    {
        snprintf(query, sizeof(query), "SELECT 1 FROM %s LIMIT 1", tables[i]);

        if (mysql_query(conn, query))
        {
            printf("Table '%s' not found: %s\n", tables[i], mysql_error(conn));
            printf("Import inventory.sql into MySQL first.\n");
            return 0;
        }

        mysql_free_result(mysql_store_result(conn));
    }

    return 1;
}

static int dbAlive(void)
{
    if (conn == NULL || mysql_ping(conn) != 0)
    {
        printf("Database connection lost! Nothing was saved.\n");
        return 0;
    }

    return 1;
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

void connectDB(const DBConfig *cfg)
{
    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed!\n");
        exit(1);
    }

    if (mysql_real_connect(conn, cfg->host, cfg->user, cfg->password,
                           cfg->database, cfg->port, NULL, 0) == NULL)
    {
        printf("Connection failed: %s\n", mysql_error(conn));
        printf("Create the database and import inventory.sql, then check db.cfg.\n");
        mysql_close(conn);
        conn = NULL;
        exit(1);
    }

    printf("Database connected successfully!\n");

    if (!checkTables())
    {
        closeDB();
        exit(1);
    }
}

static int readLine(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buf, (int)size, stdin) == NULL)
        return 0;

    if (strchr(buf, '\n') == NULL)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }

    return 1;
}

static int readInt(const char *prompt, int *out)
{
    char buf[64];
    char *end;
    long v;

    if (!readLine(prompt, buf, sizeof(buf)))
        return 0;

    v = strtol(buf, &end, 10);

    if (end == buf || *trim(end) != '\0' || v < -2147483647L || v > 2147483647L)
        return 0;

    *out = (int)v;
    return 1;
}

static int readDouble(const char *prompt, double *out)
{
    char buf[64];
    char *end;
    double v;

    if (!readLine(prompt, buf, sizeof(buf)))
        return 0;

    v = strtod(buf, &end);

    if (end == buf || *trim(end) != '\0')
        return 0;

    *out = v;
    return 1;
}

static int readPositiveInt(const char *prompt, const char *errmsg, int *out)
{
    for (;;)
    {
        if (readInt(prompt, out) && *out > 0)
            return 1;

        if (feof(stdin))
            return 0;

        printf("%s\n", errmsg);
    }
}

static int readPrice(const char *prompt, const char *errmsg, double *out)
{
    for (;;)
    {
        if (readDouble(prompt, out) && *out > 0 && *out <= 99999999.99)
        {
            *out = (double)((long long)(*out * 100.0 + 0.5)) / 100.0;
            return 1;
        }

        if (feof(stdin))
            return 0;

        printf("%s\n", errmsg);
    }
}

static int listSuppliers(void)
{
    MYSQL_RES *res;
    MYSQL_ROW row;
    int count = 0;

    if (mysql_query(conn,
        "SELECT supplier_id, supplier_name, phone FROM suppliers ORDER BY supplier_id"))
    {
        printf("Error: %s\n", mysql_error(conn));
        return 0;
    }

    res = mysql_store_result(conn);
    if (res == NULL)
    {
        printf("Error: %s\n", mysql_error(conn));
        return 0;
    }

    printf("\n==================== SUPPLIERS ====================\n");
    printf("%-6s %-30s %s\n", "ID", "SUPPLIER NAME", "PHONE");
    printf("---------------------------------------------------\n");

    while ((row = mysql_fetch_row(res)))
    {
        printf("%-6s %-30s %s\n", row[0], row[1] ? row[1] : "", row[2] ? row[2] : "");
        count++;
    }

    if (count == 0)
        printf("(no suppliers found)\n");

    mysql_free_result(res);
    return count;
}

static int listProducts(void)
{
    MYSQL_RES *res;
    MYSQL_ROW row;
    int count = 0;

    if (mysql_query(conn,
        "SELECT product_id, product_name, category, purchase_price, quantity "
        "FROM products ORDER BY product_id"))
    {
        printf("Error: %s\n", mysql_error(conn));
        return 0;
    }

    res = mysql_store_result(conn);
    if (res == NULL)
    {
        printf("Error: %s\n", mysql_error(conn));
        return 0;
    }

    printf("\n=========================================================\n");
    printf("                    PRODUCT INVENTORY\n");
    printf("=========================================================\n");
    printf("%-6s %-24s %-14s %-10s %s\n", "ID", "PRODUCT NAME", "CATEGORY", "PRICE", "STOCK");
    printf("---------------------------------------------------------\n");

    while ((row = mysql_fetch_row(res)))
    {
        printf("%-6s %-24s %-14s %-10s %s\n",
               row[0],
               row[1] ? row[1] : "",
               row[2] ? row[2] : "",
               row[3] ? row[3] : "0",
               row[4] ? row[4] : "0");
        count++;
    }

    if (count == 0)
        printf("(no products found)\n");

    printf("---------------------------------------------------------\n");

    mysql_free_result(res);
    return count;
}

static int supplierExists(int supplier_id, char *name, size_t name_size)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[1];
    MYSQL_BIND result[1];
    const char *sql = "SELECT supplier_name FROM suppliers WHERE supplier_id = ?";
    int rc;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    memset(param, 0, sizeof(param));
    memset(result, 0, sizeof(result));
    memset(name, 0, name_size);

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &supplier_id;

    result[0].buffer_type = MYSQL_TYPE_STRING;
    result[0].buffer = name;
    result[0].buffer_length = (unsigned long)(name_size - 1);

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt) ||
        mysql_stmt_bind_result(stmt, result) ||
        mysql_stmt_store_result(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    rc = mysql_stmt_fetch(stmt);

    mysql_stmt_close(stmt);
    return FETCH_OK(rc);
}

static int getProduct(int product_id, char *name, size_t name_size, int *stock, int lock)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[1];
    MYSQL_BIND result[2];
    const char *sql = lock
        ? "SELECT product_name, quantity FROM products WHERE product_id = ? FOR UPDATE"
        : "SELECT product_name, quantity FROM products WHERE product_id = ?";
    int rc;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    memset(param, 0, sizeof(param));
    memset(result, 0, sizeof(result));
    memset(name, 0, name_size);
    *stock = 0;

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &product_id;

    result[0].buffer_type = MYSQL_TYPE_STRING;
    result[0].buffer = name;
    result[0].buffer_length = (unsigned long)(name_size - 1);

    result[1].buffer_type = MYSQL_TYPE_LONG;
    result[1].buffer = stock;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt) ||
        mysql_stmt_bind_result(stmt, result) ||
        mysql_stmt_store_result(stmt))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    rc = mysql_stmt_fetch(stmt);

    mysql_stmt_close(stmt);
    return FETCH_OK(rc);
}

static int insertPurchaseHeader(int supplier_id, double total)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[2];
    const char *sql =
        "INSERT INTO purchases (supplier_id, purchase_date, total_amount) "
        "VALUES (?, CURDATE(), ?)";
    int id;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return -1;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return -1;
    }

    memset(param, 0, sizeof(param));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &supplier_id;

    param[1].buffer_type = MYSQL_TYPE_DOUBLE;
    param[1].buffer = &total;

    if (mysql_stmt_bind_param(stmt, param) ||
        mysql_stmt_execute(stmt))
    {
        printf("Purchase insert failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return -1;
    }

    id = (int)mysql_stmt_insert_id(stmt);

    mysql_stmt_close(stmt);
    return id;
}

static int insertPurchaseItem(const Purchase *p)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[5];
    const char *sql =
        "INSERT INTO purchase_items "
        "(purchase_id, product_id, quantity, unit_price, subtotal) "
        "VALUES (?, ?, ?, ?, ?)";
    int purchase_id = p->purchase_id;
    int product_id = p->product_id;
    int quantity = p->quantity;
    double unit_price = p->unit_price;
    double subtotal = p->subtotal;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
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
        printf("Purchase item insert failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    mysql_stmt_close(stmt);
    return 1;
}

static int increaseStock(int product_id, int quantity)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[2];
    const char *sql = "UPDATE products SET quantity = quantity + ? WHERE product_id = ?";

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)))
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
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
        return 0;
    }

    mysql_stmt_close(stmt);
    return 1;
}

static int readItem(Purchase *it, const Purchase *items, int count)
{
    int product_id, stock;

    for (;;)
    {
        if (listProducts() == 0)
        {
            printf("Add a product first.\n");
            return 0;
        }

        if (!readInt("\nEnter Product ID (0 to cancel): ", &product_id) || product_id < 0)
        {
            if (feof(stdin))
                return 0;

            printf("Invalid Product ID!\n");
            continue;
        }

        if (product_id == 0)
            return 0;

        int duplicate = 0;
        for (int i = 0; i < count; i++)
        {
            if (items[i].product_id == product_id)
                duplicate = 1;
        }

        if (duplicate)
        {
            printf("Product already added to this purchase!\n");
            continue;
        }

        if (!getProduct(product_id, it->product_name, sizeof(it->product_name), &stock, 0))
        {
            printf("Product not found!\n");
            continue;
        }

        break;
    }

    it->product_id = product_id;
    it->previous_stock = stock;

    if (!readPositiveInt("Enter Quantity: ", "Quantity must be greater than zero!", &it->quantity))
        return 0;

    if (!readPrice("Enter Purchase Price: ", "Invalid Purchase Price!", &it->unit_price))
        return 0;

    it->subtotal = it->quantity * it->unit_price;
    return 1;
}

void addPurchase(void)
{
    Purchase items[MAX_ITEMS];
    int count = 0;
    int supplier_id;
    int purchase_id;
    int new_stock;
    int stock;
    double total = 0.0;
    char supplier_name[100];
    char answer[16];

    printf("\n=========================================================\n");
    printf("                     PURCHASE ENTRY\n");
    printf("=========================================================\n");

    if (!dbAlive())
        return;

    if (listSuppliers() == 0)
    {
        printf("Add a supplier first.\n");
        return;
    }

    if (!readInt("\nEnter Supplier ID: ", &supplier_id) || supplier_id <= 0)
    {
        printf("Invalid Supplier ID!\n");
        return;
    }

    if (!supplierExists(supplier_id, supplier_name, sizeof(supplier_name)))
    {
        printf("Supplier not found!\n");
        return;
    }

    while (count < MAX_ITEMS)
    {
        memset(&items[count], 0, sizeof(Purchase));

        if (!readItem(&items[count], items, count))
            break;

        items[count].supplier_id = supplier_id;
        total += items[count].subtotal;
        count++;

        if (count >= MAX_ITEMS)
            break;

        if (!readLine("Add another product? (y/n): ", answer, sizeof(answer)) ||
            tolower((unsigned char)*trim(answer)) != 'y')
            break;
    }

    if (count == 0)
    {
        printf("Purchase cancelled.\n");
        return;
    }

    printf("\nPurchase Details\n");
    printf("-----------------------------\n");
    printf("Supplier     : %s\n", supplier_name);

    for (int i = 0; i < count; i++)
    {
        printf("Product      : %s\n", items[i].product_name);
        printf("Quantity     : %d\n", items[i].quantity);
        printf("Unit Price   : %.2f\n", items[i].unit_price);
        printf("Subtotal     : %.2f\n", items[i].subtotal);
        printf("-----------------------------\n");
    }

    printf("Total Amount : %.2f\n", total);

    if (!dbAlive())
        return;

    if (mysql_query(conn, "START TRANSACTION"))
    {
        printf("Transaction error: %s\n", mysql_error(conn));
        return;
    }

    purchase_id = insertPurchaseHeader(supplier_id, total);

    if (purchase_id <= 0)
    {
        mysql_query(conn, "ROLLBACK");
        printf("Purchase failed. Transaction rolled back.\n");
        return;
    }

    for (int i = 0; i < count; i++)
    {
        if (!getProduct(items[i].product_id, items[i].product_name,
                        sizeof(items[i].product_name), &stock, 1))
        {
            printf("Product not found!\n");
            mysql_query(conn, "ROLLBACK");
            printf("Purchase failed. Transaction rolled back.\n");
            return;
        }

        items[i].previous_stock = stock;

        if (stock > INT_MAX - items[i].quantity)
        {
            printf("Stock limit exceeded for %s!\n", items[i].product_name);
            mysql_query(conn, "ROLLBACK");
            printf("Purchase failed. Transaction rolled back.\n");
            return;
        }

        items[i].purchase_id = purchase_id;

        if (!insertPurchaseItem(&items[i]) ||
            !increaseStock(items[i].product_id, items[i].quantity))
        {
            mysql_query(conn, "ROLLBACK");
            printf("Purchase failed. Transaction rolled back.\n");
            return;
        }
    }

    if (mysql_query(conn, "COMMIT"))
    {
        printf("Commit failed: %s\n", mysql_error(conn));
        mysql_query(conn, "ROLLBACK");
        printf("Purchase failed. Transaction rolled back.\n");
        return;
    }

    printf("\n=========================================================\n");
    printf("                PURCHASE SAVED SUCCESSFULLY\n");
    printf("=========================================================\n");
    printf("Purchase ID     : %d\n", purchase_id);
    printf("Supplier        : %s\n", supplier_name);

    for (int i = 0; i < count; i++)
    {
        new_stock = items[i].previous_stock + items[i].quantity;

        printf("---------------------------------------------------------\n");
        printf("Product         : %s\n", items[i].product_name);
        printf("Previous Stock  : %d\n", items[i].previous_stock);
        printf("Purchased Qty   : %d\n", items[i].quantity);
        printf("Available Stock : %d\n", new_stock);
        printf("Unit Price      : %.2f\n", items[i].unit_price);
        printf("Subtotal        : %.2f\n", items[i].subtotal);
    }

    printf("---------------------------------------------------------\n");
    printf("Total Amount    : %.2f\n", total);
    printf("=========================================================\n");
}

void viewPurchases(void)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND result[8];

    int purchase_id = 0, quantity = 0;
    char purchase_date[30];
    char supplier_name[100];
    char product_name[100];
    double unit_price = 0, subtotal = 0, total_amount = 0;
    int rc;

    const char *query =
        "SELECT p.purchase_id, CAST(p.purchase_date AS CHAR), "
        "s.supplier_name, pr.product_name, "
        "pi.quantity, pi.unit_price, "
        "pi.subtotal, p.total_amount "
        "FROM purchases p "
        "JOIN suppliers s ON p.supplier_id = s.supplier_id "
        "JOIN purchase_items pi ON p.purchase_id = pi.purchase_id "
        "JOIN products pr ON pi.product_id = pr.product_id "
        "ORDER BY p.purchase_id DESC, pi.purchase_item_id";

    printf("\n=========================================================\n");
    printf("                   PURCHASE HISTORY\n");
    printf("=========================================================\n");

    if (!dbAlive())
        return;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL)
    {
        printf("Statement initialization failed!\n");
        return;
    }

    if (mysql_stmt_prepare(stmt, query, strlen(query)))
    {
        printf("Prepare failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt))
    {
        printf("Execution failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    memset(result, 0, sizeof(result));
    memset(purchase_date, 0, sizeof(purchase_date));
    memset(supplier_name, 0, sizeof(supplier_name));
    memset(product_name, 0, sizeof(product_name));

    result[0].buffer_type = MYSQL_TYPE_LONG;
    result[0].buffer = &purchase_id;

    result[1].buffer_type = MYSQL_TYPE_STRING;
    result[1].buffer = purchase_date;
    result[1].buffer_length = sizeof(purchase_date) - 1;

    result[2].buffer_type = MYSQL_TYPE_STRING;
    result[2].buffer = supplier_name;
    result[2].buffer_length = sizeof(supplier_name) - 1;

    result[3].buffer_type = MYSQL_TYPE_STRING;
    result[3].buffer = product_name;
    result[3].buffer_length = sizeof(product_name) - 1;

    result[4].buffer_type = MYSQL_TYPE_LONG;
    result[4].buffer = &quantity;

    result[5].buffer_type = MYSQL_TYPE_DOUBLE;
    result[5].buffer = &unit_price;

    result[6].buffer_type = MYSQL_TYPE_DOUBLE;
    result[6].buffer = &subtotal;

    result[7].buffer_type = MYSQL_TYPE_DOUBLE;
    result[7].buffer = &total_amount;

    if (mysql_stmt_bind_result(stmt, result) ||
        mysql_stmt_store_result(stmt))
    {
        printf("Binding failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_num_rows(stmt) == 0)
    {
        printf("\nNo purchase history found!\n");
        mysql_stmt_close(stmt);
        return;
    }

    while (FETCH_OK(rc = mysql_stmt_fetch(stmt)))
    {
        printf("\nPurchase ID  : %d\n", purchase_id);
        printf("Date         : %s\n", purchase_date);
        printf("Supplier     : %s\n", supplier_name);
        printf("Product      : %s\n", product_name);
        printf("Quantity     : %d\n", quantity);
        printf("Unit Price   : %.2f\n", unit_price);
        printf("Subtotal     : %.2f\n", subtotal);
        printf("Total Amount : %.2f\n", total_amount);
        printf("---------------------------------------------------------\n");

        memset(purchase_date, 0, sizeof(purchase_date));
        memset(supplier_name, 0, sizeof(supplier_name));
        memset(product_name, 0, sizeof(product_name));
    }

    mysql_stmt_close(stmt);

    printf("\nEnd of Purchase History.\n");
}

void purchaseMenu(void)
{
    int choice;

    for (;;)
    {
        printf("\n=========================================================\n");
        printf("                     ABC ELECTRONICS\n");
        printf("               INVENTORY MANAGEMENT SYSTEM\n");
        printf("               C Programming + MySQL Database\n");
        printf("=========================================================\n");
        printf("                   PURCHASE MANAGEMENT\n");
        printf("1. Add Purchase\n");
        printf("2. View Purchase History\n");
        printf("3. Back to Main Menu\n");

        if (!readInt("Enter your choice: ", &choice))
        {
            if (feof(stdin))
                return;

            printf("Invalid choice!\n");
            continue;
        }

        switch (choice)
        {
            case 1: addPurchase();   break;
            case 2: viewPurchases(); break;
            case 3: return;
            default: printf("Invalid choice!\n");
        }
    }
}

int main(int argc, char *argv[])
{
    DBConfig cfg;
    const char *cfg_path = (argc > 1) ? argv[1] : DEFAULT_CONFIG_FILE;

    loadConfig(&cfg, cfg_path);
    connectDB(&cfg);

    purchaseMenu();

    closeDB();
    return 0;
}