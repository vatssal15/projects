#ifndef WITHDRAWAL_H
#define WITHDRAWAL_H

#include "transaction.h"

static void withdrawMoney(void)
{
    int acc_no;
    double amt;
    char date[20];

    printf("Account Number: ");
    scanf("%d", &acc_no);
    printf("Withdrawal Amount: ");
    scanf("%lf", &amt);
    printf("Date (YYYY-MM-DD): ");
    scanf(" %19s", date);

    if (amt <= 0.0)
    {
        printf("Invalid amount.\n");
        return;
    }

    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    Account a;
    if (!getAccount(conn, acc_no, &a) || strcmp(a.status, "ACTIVE") != 0)
    {
        printf("Account missing or not active.\n");
        mysql_close(conn);
        return;
    }
    if (amt > a.balance)
    {
        printf("Insufficient balance.\n");
        mysql_close(conn);
        return;
    }

    double updated = a.balance - amt;
    mysql_autocommit(conn, 0);

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "UPDATE accounts SET balance = ? WHERE account_no = ?";
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
        mysql_rollback(conn);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[2];
    memset(bind, 0, sizeof(bind));
    bind[0].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[0].buffer = &updated;
    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &acc_no;
    mysql_stmt_bind_param(stmt, bind);

    if (mysql_stmt_execute(stmt) != 0 || !recordTransactionDB(conn, acc_no, "WITHDRAWAL", amt, updated, date))
    {
        mysql_stmt_close(stmt);
        mysql_rollback(conn);
        printf("Withdrawal failed.\n");
        mysql_close(conn);
        return;
    }

    mysql_stmt_close(stmt);
    mysql_commit(conn);
    printf("Withdrawal successful. New Balance: %.2f\n", updated);
    mysql_close(conn);
}

#endif
