#ifndef DB_H
#define DB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>

typedef struct
{
    char host[64];
    char user[64];
    char password[64];
    char database[64];
    unsigned int port;
} DBConfig;

static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

static int loadDBConfig(const char *filename, DBConfig *cfg)
{
    strcpy(cfg->host, "localhost");
    strcpy(cfg->user, "root");
    strcpy(cfg->password, "");
    strcpy(cfg->database, "banking_simulator");
    cfg->port = 3306;

    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        return 0;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp))
    {
        line[strcspn(line, "\r\n")] = '\0';
        char *eq = strchr(line, '=');
        if (!eq)
        {
            continue;
        }
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;

        if (strcmp(key, "host") == 0)
        {
            strncpy(cfg->host, val, sizeof(cfg->host) - 1);
            cfg->host[sizeof(cfg->host) - 1] = '\0';
        }
        else if (strcmp(key, "user") == 0)
        {
            strncpy(cfg->user, val, sizeof(cfg->user) - 1);
            cfg->user[sizeof(cfg->user) - 1] = '\0';
        }
        else if (strcmp(key, "password") == 0)
        {
            strncpy(cfg->password, val, sizeof(cfg->password) - 1);
            cfg->password[sizeof(cfg->password) - 1] = '\0';
        }
        else if (strcmp(key, "database") == 0)
        {
            strncpy(cfg->database, val, sizeof(cfg->database) - 1);
            cfg->database[sizeof(cfg->database) - 1] = '\0';
        }
        else if (strcmp(key, "port") == 0)
        {
            cfg->port = (unsigned int)atoi(val);
        }
    }

    fclose(fp);
    return 1;
}

static MYSQL *connectDB(void)
{
    DBConfig cfg;
    if (!loadDBConfig("db.cfg", &cfg))
    {
        printf("Failed to open db.cfg\n");
        return NULL;
    }

    MYSQL *conn = mysql_init(NULL);
    if (!conn)
    {
        printf("mysql_init failed\n");
        return NULL;
    }

    if (!mysql_real_connect(conn, cfg.host, cfg.user, cfg.password, cfg.database, cfg.port, NULL, 0))
    {
        printf("DB connection error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }

    return conn;
}

#endif
