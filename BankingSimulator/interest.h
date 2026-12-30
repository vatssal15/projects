#ifndef INTEREST_H
#define INTEREST_H

#include "transaction.h"

static void calculateSavingsInterest(void)
{
    int acc_no, apply;
    double rate, years;
    char date[20];

    printf("Account Number: ");
    scanf("%d", &acc_no);
    printf("Annual Interest Rate (%%): ");
    scanf("%lf", &rate);
    printf("Time (years): ");
    scanf("%lf", &years);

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

    double si = (a.balance * rate * years) / 100.0;
    printf("Simple Interest: %.2f\n", si);

    printf("Credit interest to account? (1=Yes, 0=No): ");
    scanf("%d", &apply);
    if (apply == 1)
    {
        printf("Date (YYYY-MM-DD): ");
        scanf(" %19s", date);
        double updated = a.balance + si;

        mysql_autocommit(conn, 0);
        MYSQL_STMT *stmt = mysql_stmt_init(conn);
        const char *sql = "UPDATE accounts SET balance = ? WHERE account_no = ?";
        if (stmt && mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) == 0)
        {
            MYSQL_BIND bind[2];
            memset(bind, 0, sizeof(bind));
            bind[0].buffer_type = MYSQL_TYPE_DOUBLE;
            bind[0].buffer = &updated;
            bind[1].buffer_type = MYSQL_TYPE_LONG;
            bind[1].buffer = &acc_no;
            mysql_stmt_bind_param(stmt, bind);

            if (mysql_stmt_execute(stmt) == 0 && recordTransactionDB(conn, acc_no, "INTEREST CREDIT", si, updated, date))
            {
                mysql_commit(conn);
                printf("Updated Balance: %.2f\n", updated);
            }
            else
            {
                mysql_rollback(conn);
            }
        }
        if (stmt)
        {
            mysql_stmt_close(stmt);
        }
    }

    mysql_close(conn);
}

#endif
