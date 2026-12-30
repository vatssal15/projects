#ifndef TRANSACTION_H
#define TRANSACTION_H

#include "account.h"

static int recordTransactionDB(MYSQL *conn, int acc_no, const char *type, double amount, double balance_after, const char *date)
{
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt)
    {
        return 0;
    }

    const char *sql = "INSERT INTO transactions (account_no, transaction_type, amount, balance_after, tx_date) VALUES (?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        mysql_stmt_close(stmt);
        return 0;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind));
    unsigned long l_type = (unsigned long)strlen(type);
    unsigned long l_date = (unsigned long)strlen(date);

    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &acc_no;

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = (void *)type;
    bind[1].length = &l_type;

    bind[2].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[2].buffer = &amount;

    bind[3].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[3].buffer = &balance_after;

    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = (void *)date;
    bind[4].length = &l_date;

    mysql_stmt_bind_param(stmt, bind);
    int ok = (mysql_stmt_execute(stmt) == 0);
    mysql_stmt_close(stmt);
    return ok;
}

static void viewTransactionHistory(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    int acc_no;
    printf("Enter Account Number: ");
    scanf("%d", &acc_no);

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "SELECT transaction_id, transaction_type, amount, balance_after, tx_date "
                      "FROM transactions WHERE account_no = ? ORDER BY transaction_id ASC";
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
        mysql_close(conn);
        return;
    }

    MYSQL_BIND param[1];
    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &acc_no;
    mysql_stmt_bind_param(stmt, param);

    int tid;
    char ttype[20], tdate[20];
    double amt, bal_after;
    MYSQL_BIND res[5];
    memset(res, 0, sizeof(res));

    res[0].buffer_type = MYSQL_TYPE_LONG;
    res[0].buffer = &tid;
    res[1].buffer_type = MYSQL_TYPE_STRING;
    res[1].buffer = ttype;
    res[1].buffer_length = sizeof(ttype);
    res[2].buffer_type = MYSQL_TYPE_DOUBLE;
    res[2].buffer = &amt;
    res[3].buffer_type = MYSQL_TYPE_DOUBLE;
    res[3].buffer = &bal_after;
    res[4].buffer_type = MYSQL_TYPE_STRING;
    res[4].buffer = tdate;
    res[4].buffer_length = sizeof(tdate);

    mysql_stmt_bind_result(stmt, res);
    int found = 0;
    if (mysql_stmt_execute(stmt) == 0)
    {
        while (mysql_stmt_fetch(stmt) == 0)
        {
            printf("#%d | %s | %.2f | Bal: %.2f | %s\n",
                   tid, ttype, amt, bal_after, tdate);
            found = 1;
        }
    }
    if (!found)
    {
        printf("No transactions for account %d.\n", acc_no);
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

#endif
