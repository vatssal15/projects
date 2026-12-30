#ifndef STATEMENT_H
#define STATEMENT_H

#include "transaction.h"

static void generateAccountStatement(void)
{
    int acc_no;
    char period[30];
    printf("Account Number: ");
    scanf("%d", &acc_no);
    clearInputBuffer();
    printf("Statement Period (e.g. 2026-12): ");
    scanf(" %29[^\n]", period);

    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    Account a;
    if (!getAccount(conn, acc_no, &a))
    {
        printf("Account not found.\n");
        mysql_close(conn);
        return;
    }

    char cname[100] = "Unknown";
    MYSQL_STMT *cstmt = mysql_stmt_init(conn);
    const char *csql = "SELECT name FROM customers WHERE customer_id = ?";
    if (cstmt && mysql_stmt_prepare(cstmt, csql, (unsigned long)strlen(csql)) == 0)
    {
        MYSQL_BIND p[1];
        memset(p, 0, sizeof(p));
        p[0].buffer_type = MYSQL_TYPE_LONG;
        p[0].buffer = &a.customer_id;
        mysql_stmt_bind_param(cstmt, p);

        MYSQL_BIND r[1];
        memset(r, 0, sizeof(r));
        r[0].buffer_type = MYSQL_TYPE_STRING;
        r[0].buffer = cname;
        r[0].buffer_length = sizeof(cname);
        mysql_stmt_bind_result(cstmt, r);
        if (mysql_stmt_execute(cstmt) == 0)
        {
            mysql_stmt_fetch(cstmt);
        }
    }
    if (cstmt)
    {
        mysql_stmt_close(cstmt);
    }

    printf("\n--- STATEMENT (%s) ---\n", period);
    printf("Account: %d | Customer: %s\n", a.account_no, cname);

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    const char *sql = "SELECT transaction_id, transaction_type, amount, balance_after, tx_date "
                      "FROM transactions WHERE account_no = ? ORDER BY transaction_id ASC";
    double deposits = 0.0, withdrawals = 0.0;
    double opening_balance = a.balance;
    int has_tx = 0;

    if (stmt && mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) == 0)
    {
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

        if (mysql_stmt_execute(stmt) == 0)
        {
            while (mysql_stmt_fetch(stmt) == 0)
            {
                if (!has_tx)
                {
                    if (strcmp(ttype, "DEPOSIT") == 0 ||
                        strcmp(ttype, "TRANSFER IN") == 0 ||
                        strcmp(ttype, "INTEREST CREDIT") == 0)
                    {
                        opening_balance = bal_after - amt;
                    }
                    else
                    {
                        opening_balance = bal_after + amt;
                    }
                    has_tx = 1;
                }

                if (strcmp(ttype, "DEPOSIT") == 0 ||
                    strcmp(ttype, "TRANSFER IN") == 0 ||
                    strcmp(ttype, "INTEREST CREDIT") == 0)
                {
                    deposits += amt;
                }
                else if (strcmp(ttype, "WITHDRAWAL") == 0 ||
                         strcmp(ttype, "TRANSFER OUT") == 0)
                {
                    withdrawals += amt;
                }
                printf("#%d | %s | %.2f | Bal: %.2f | %s\n", tid, ttype, amt, bal_after, tdate);
            }
        }
    }
    if (stmt)
    {
        mysql_stmt_close(stmt);
    }

    printf("Opening: %.2f | Deposits/Credits: %.2f | Withdrawals/Debits: %.2f | Closing Balance: %.2f\n",
           opening_balance, deposits, withdrawals, a.balance);
    mysql_close(conn);
}

static void displayBankReports(void)
{
    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    long acc_count = 0;
    double total_balance = 0.0, total_deposits = 0.0, total_withdrawals = 0.0;

    if (mysql_query(conn, "SELECT COUNT(*), IFNULL(SUM(balance), 0) FROM accounts") == 0)
    {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row)
            {
                acc_count = atol(row[0]);
                total_balance = atof(row[1]);
            }
            mysql_free_result(res);
        }
    }

    if (mysql_query(conn, "SELECT IFNULL(SUM(amount), 0) FROM transactions WHERE transaction_type IN ('DEPOSIT', 'TRANSFER IN')") == 0)
    {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row)
            {
                total_deposits = atof(row[0]);
            }
            mysql_free_result(res);
        }
    }

    if (mysql_query(conn, "SELECT IFNULL(SUM(amount), 0) FROM transactions WHERE transaction_type IN ('WITHDRAWAL', 'TRANSFER OUT')") == 0)
    {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row)
            {
                total_withdrawals = atof(row[0]);
            }
            mysql_free_result(res);
        }
    }

    printf("\n--- BANK REPORTS ---\n");
    printf("Accounts: %ld | Total Balance: %.2f\n", acc_count, total_balance);
    printf("Total Deposits/Inflows: %.2f | Total Withdrawals/Outflows: %.2f\n",
           total_deposits, total_withdrawals);

    mysql_close(conn);
}

#endif
