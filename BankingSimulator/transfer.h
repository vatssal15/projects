#ifndef TRANSFER_H
#define TRANSFER_H

#include "transaction.h"

static void transferFunds(void)
{
    int from_no, to_no;
    double amt;
    char date[20];

    printf("From Account: ");
    scanf("%d", &from_no);
    printf("To Account: ");
    scanf("%d", &to_no);
    printf("Amount: ");
    scanf("%lf", &amt);
    printf("Date (YYYY-MM-DD): ");
    scanf(" %19s", date);

    if (from_no == to_no || amt <= 0.0)
    {
        printf("Invalid transfer details.\n");
        return;
    }

    MYSQL *conn = connectDB();
    if (!conn)
    {
        return;
    }

    Account src, dst;
    if (!getAccount(conn, from_no, &src) || !getAccount(conn, to_no, &dst) ||
        strcmp(src.status, "ACTIVE") != 0 || strcmp(dst.status, "ACTIVE") != 0)
    {
        printf("Both accounts must exist and be ACTIVE.\n");
        mysql_close(conn);
        return;
    }
    if (src.balance < amt)
    {
        printf("Insufficient balance in sender account.\n");
        mysql_close(conn);
        return;
    }

    double src_new = src.balance - amt;
    double dst_new = dst.balance + amt;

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
    double cur_bal = src_new;
    int cur_acc = from_no;
    bind[0].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[0].buffer = &cur_bal;
    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &cur_acc;
    mysql_stmt_bind_param(stmt, bind);

    if (mysql_stmt_execute(stmt) != 0)
    {
        mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_close(conn);
        return;
    }

    cur_bal = dst_new;
    cur_acc = to_no;
    if (mysql_stmt_execute(stmt) != 0)
    {
        mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_close(conn);
        return;
    }
    mysql_stmt_close(stmt);

    MYSQL_STMT *tstmt = mysql_stmt_init(conn);
    const char *tsql = "INSERT INTO transfers (from_account, to_account, amount, tx_date) VALUES (?, ?, ?, ?)";
    if (!tstmt || mysql_stmt_prepare(tstmt, tsql, (unsigned long)strlen(tsql)) != 0)
    {
        if (tstmt)
        {
            mysql_stmt_close(tstmt);
        }
        mysql_rollback(conn);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND tbind[4];
    memset(tbind, 0, sizeof(tbind));
    unsigned long ldate = (unsigned long)strlen(date);
    tbind[0].buffer_type = MYSQL_TYPE_LONG;
    tbind[0].buffer = &from_no;
    tbind[1].buffer_type = MYSQL_TYPE_LONG;
    tbind[1].buffer = &to_no;
    tbind[2].buffer_type = MYSQL_TYPE_DOUBLE;
    tbind[2].buffer = &amt;
    tbind[3].buffer_type = MYSQL_TYPE_STRING;
    tbind[3].buffer = date;
    tbind[3].length = &ldate;
    mysql_stmt_bind_param(tstmt, tbind);

    if (mysql_stmt_execute(tstmt) != 0 ||
        !recordTransactionDB(conn, from_no, "TRANSFER OUT", amt, src_new, date) ||
        !recordTransactionDB(conn, to_no, "TRANSFER IN", amt, dst_new, date))
    {
        mysql_stmt_close(tstmt);
        mysql_rollback(conn);
        printf("Transfer failed.\n");
        mysql_close(conn);
        return;
    }

    mysql_stmt_close(tstmt);
    mysql_commit(conn);
    printf("Transfer complete. Sender: %.2f | Receiver: %.2f\n", src_new, dst_new);
    mysql_close(conn);
}

#endif
