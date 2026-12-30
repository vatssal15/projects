#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "customer.h"

typedef struct
{
    int account_no;
    int customer_id;
    char account_type[20];
    double balance;
    char status[20];
} Account;

static int getAccount(MYSQL *conn, int acc_no, Account *out)
{
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt)
    {
        return 0;
    }

    const char *sql = "SELECT account_no, customer_id, account_type, balance, status FROM accounts WHERE account_no = ?";
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        mysql_stmt_close(stmt);
        return 0;
    }

    MYSQL_BIND param[1];
    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &acc_no;
    mysql_stmt_bind_param(stmt, param);

    MYSQL_BIND res[5];
    memset(res, 0, sizeof(res));
    unsigned long l_type = 0, l_status = 0;

    res[0].buffer_type = MYSQL_TYPE_LONG;
    res[0].buffer = &out->account_no;

    res[1].buffer_type = MYSQL_TYPE_LONG;
    res[1].buffer = &out->customer_id;

    res[2].buffer_type = MYSQL_TYPE_STRING;
    res[2].buffer = out->account_type;
    res[2].buffer_length = sizeof(out->account_type);
    res[2].length = &l_type;

    res[3].buffer_type = MYSQL_TYPE_DOUBLE;
    res[3].buffer = &out->balance;

    res[4].buffer_type = MYSQL_TYPE_STRING;
    res[4].buffer = out->status;
    res[4].buffer_length = sizeof(out->status);
    res[4].length = &l_status;

    mysql_stmt_bind_result(stmt, res);
    if (mysql_stmt_execute(stmt) != 0 || mysql_stmt_fetch(stmt) != 0)
    {
        mysql_stmt_close(stmt);
        return 0;
    }

    mysql_stmt_close(stmt);
    return 1;
}

static void createAccount(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int cid;
    printf("Enter Customer ID: ");
    scanf("%d", &cid);

    if (!customerExists(conn, cid))
    {
        printf("Customer ID does not exist.\n");
        mysql_close(conn);
        return;
    }

    Account a;
    a.customer_id = cid;
    printf("Account Type (SAVINGS / CURRENT): ");
    scanf(" %19s", a.account_type);
    printf("Initial Deposit: ");
    scanf("%lf", &a.balance);
    if (a.balance < 0.0)
    {
        a.balance = 0.0;
    }
    strcpy(a.status, "ACTIVE");

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "INSERT INTO accounts (customer_id, account_type, balance, status) VALUES (?, ?, ?, ?)";
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[4];
    memset(bind, 0, sizeof(bind));
    unsigned long l_type = (unsigned long)strlen(a.account_type);
    unsigned long l_status = (unsigned long)strlen(a.status);

    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &a.customer_id;

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = a.account_type;
    bind[1].length = &l_type;

    bind[2].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[2].buffer = &a.balance;

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = a.status;
    bind[3].length = &l_status;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) != 0)
    {
        printf("Create failed: %s\n", mysql_stmt_error(stmt));
    }
    else
    {
        printf("Account created. Account No: %llu\n", (unsigned long long)mysql_stmt_insert_id(stmt));
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

static void viewAccounts(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    if (mysql_query(conn, "SELECT account_no, customer_id, account_type, balance, status FROM accounts") != 0)
    {
        printf("Query error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0)
    {
        printf("No accounts found.\n");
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
        printf("Acc: %s | Cust ID: %s | Type: %s | Balance: %.2f | Status: %s\n",
               row[0], row[1], row[2], atof(row[3]), row[4]);
    }

    mysql_free_result(res);
    mysql_close(conn);
}

static void checkBalance(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int acc_no;
    printf("Enter Account Number: ");
    scanf("%d", &acc_no);

    Account a;
    if (!getAccount(conn, acc_no, &a))
    {
        printf("Account not found.\n");
    }
    else
    {
        printf("Account %d (%s) Balance: %.2f [%s]\n",
               a.account_no, a.account_type, a.balance, a.status);
    }

    mysql_close(conn);
}

static void searchAccount(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int mode;
    printf("1. Search by Account Number\n2. Search by Customer Name\nChoice: ");
    scanf("%d", &mode);

    if (mode == 1)
    {
        int acc_no;
        printf("Account Number: ");
        scanf("%d", &acc_no);
        Account a;
        if (getAccount(conn, acc_no, &a))
        {
            printf("Found Account %d | Cust ID: %d | Type: %s | Balance: %.2f | %s\n",
                   a.account_no, a.customer_id, a.account_type, a.balance, a.status);
        }
        else
        {
            printf("Not found.\n");
        }
    }
    else
    {
        char query[100];
        char pattern[104];
        clearInputBuffer();
        printf("Customer Name: ");
        scanf(" %99[^\n]", query);
        snprintf(pattern, sizeof(pattern), "%%%s%%", query);

        MYSQL_STMT *stmt = mysql_stmt_init(conn);
        const char *sql = "SELECT c.name, a.account_no, a.account_type, a.balance "
                          "FROM accounts a JOIN customers c ON a.customer_id = c.customer_id "
                          "WHERE c.name LIKE ?";
        if (stmt && mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) == 0)
        {
            MYSQL_BIND param[1];
            memset(param, 0, sizeof(param));
            unsigned long lp = (unsigned long)strlen(pattern);
            param[0].buffer_type = MYSQL_TYPE_STRING;
            param[0].buffer = pattern;
            param[0].length = &lp;
            mysql_stmt_bind_param(stmt, param);

            char cname[100], atype[20];
            int ano;
            double bal;
            MYSQL_BIND res[4];
            memset(res, 0, sizeof(res));
            res[0].buffer_type = MYSQL_TYPE_STRING;
            res[0].buffer = cname;
            res[0].buffer_length = sizeof(cname);
            res[1].buffer_type = MYSQL_TYPE_LONG;
            res[1].buffer = &ano;
            res[2].buffer_type = MYSQL_TYPE_STRING;
            res[2].buffer = atype;
            res[2].buffer_length = sizeof(atype);
            res[3].buffer_type = MYSQL_TYPE_DOUBLE;
            res[3].buffer = &bal;
            mysql_stmt_bind_result(stmt, res);

            if (mysql_stmt_execute(stmt) == 0)
            {
                while (mysql_stmt_fetch(stmt) == 0)
                {
                    printf("Customer: %s | Acc: %d | Type: %s | Balance: %.2f\n",
                           cname, ano, atype, bal);
                }
            }
        }
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
    }

    mysql_close(conn);
}

static void closeAccount(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int acc_no;
    printf("Enter Account Number to close: ");
    scanf("%d", &acc_no);

    Account a;
    if (!getAccount(conn, acc_no, &a))
    {
        printf("Account not found.\n");
        mysql_close(conn);
        return;
    }
    if (a.balance > 0.0)
    {
        printf("Withdraw remaining balance (%.2f) before closing.\n", a.balance);
        mysql_close(conn);
        return;
    }

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "UPDATE accounts SET status = 'CLOSED' WHERE account_no = ?";
    if (stmt && mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) == 0)
    {
        MYSQL_BIND param[1];
        memset(param, 0, sizeof(param));
        param[0].buffer_type = MYSQL_TYPE_LONG;
        param[0].buffer = &acc_no;
        mysql_stmt_bind_param(stmt, param);
        if (mysql_stmt_execute(stmt) == 0)
        {
            printf("Account %d closed.\n", acc_no);
        }
    }
    if (stmt)
    {
        mysql_stmt_close(stmt);
    }
    mysql_close(conn);
}

#endif
