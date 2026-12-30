#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql/mysql.h>

void addMovie(MYSQL *conn)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[8];
    int movieid, releaseyear;
    char title[100], category[100], genre[100], interest[100], actors[100], producer[100];

    printf("\nMovie ID: ");
    scanf("%d", &movieid);
    while (getchar() != '\n')
        ;

    printf("Title: ");
    scanf("%99[^\n]", title);
    while (getchar() != '\n')
        ;

    printf("Category: ");
    scanf("%99[^\n]", category);
    while (getchar() != '\n')
        ;

    printf("Genre: ");
    scanf("%99[^\n]", genre);
    while (getchar() != '\n')
        ;

    printf("Interest: ");
    scanf("%99[^\n]", interest);
    while (getchar() != '\n')
        ;

    printf("Actors: ");
    scanf("%99[^\n]", actors);
    while (getchar() != '\n')
        ;

    printf("Producer: ");
    scanf("%99[^\n]", producer);
    while (getchar() != '\n')
        ;

    printf("Release Year: ");
    scanf("%d", &releaseyear);
    while (getchar() != '\n')
        ;

    stmt = mysql_stmt_init(conn);
    const char *sql = "INSERT INTO movies (movieid, title, category, genre, interest, actors, producer, releaseyear) VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
    mysql_stmt_prepare(stmt, sql, strlen(sql));

    memset(bind, 0, sizeof(bind));
    unsigned long l1 = strlen(title), l2 = strlen(category), l3 = strlen(genre), l4 = strlen(interest), l5 = strlen(actors), l6 = strlen(producer);

    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &movieid;
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = title;
    bind[1].length = &l1;
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = category;
    bind[2].length = &l2;
    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = genre;
    bind[3].length = &l3;
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = interest;
    bind[4].length = &l4;
    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer = actors;
    bind[5].length = &l5;
    bind[6].buffer_type = MYSQL_TYPE_STRING;
    bind[6].buffer = producer;
    bind[6].length = &l6;
    bind[7].buffer_type = MYSQL_TYPE_LONG;
    bind[7].buffer = &releaseyear;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) == 0)
        printf("\nMovie inserted successfully!\n");
    else
        printf("\nInsert failed: %s\n", mysql_stmt_error(stmt));

    mysql_stmt_close(stmt);
}

void viewMovies(MYSQL *conn)
{
    MYSQL_RES *res;
    MYSQL_ROW row;

    if (mysql_query(conn, "SELECT * FROM movies") != 0)
    {
        printf("Query failed: %s\n", mysql_error(conn));
        return;
    }

    res = mysql_store_result(conn);
    while ((row = mysql_fetch_row(res)) != NULL)
    {
        printf("\nID: %s | Title: %s | Category: %s | Genre: %s | Interest: %s | Actors: %s | Producer: %s | Year: %s\n",
               row[0], row[1], row[2], row[3], row[4], row[5], row[6], row[7]);
    }
    mysql_free_result(res);
}

void updateMovie(MYSQL *conn)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[8];
    int movieid, releaseyear;
    char title[100], category[100], genre[100], interest[100], actors[100], producer[100];

    printf("\nEnter Movie ID to update: ");
    scanf("%d", &movieid);
    while (getchar() != '\n')
        ;

    printf("New Title: ");
    scanf("%99[^\n]", title);
    while (getchar() != '\n')
        ;

    printf("New Category: ");
    scanf("%99[^\n]", category);
    while (getchar() != '\n')
        ;

    printf("New Genre: ");
    scanf("%99[^\n]", genre);
    while (getchar() != '\n')
        ;

    printf("New Interest: ");
    scanf("%99[^\n]", interest);
    while (getchar() != '\n')
        ;

    printf("New Actors: ");
    scanf("%99[^\n]", actors);
    while (getchar() != '\n')
        ;

    printf("New Producer: ");
    scanf("%99[^\n]", producer);
    while (getchar() != '\n')
        ;

    printf("New Release Year: ");
    scanf("%d", &releaseyear);
    while (getchar() != '\n')
        ;

    stmt = mysql_stmt_init(conn);
    const char *sql = "UPDATE movies SET title=?, category=?, genre=?, interest=?, actors=?, producer=?, releaseyear=? WHERE movieid=?";
    mysql_stmt_prepare(stmt, sql, strlen(sql));

    memset(bind, 0, sizeof(bind));
    unsigned long l1 = strlen(title), l2 = strlen(category), l3 = strlen(genre), l4 = strlen(interest), l5 = strlen(actors), l6 = strlen(producer);

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = title;
    bind[0].length = &l1;
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = category;
    bind[1].length = &l2;
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = genre;
    bind[2].length = &l3;
    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = interest;
    bind[3].length = &l4;
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = actors;
    bind[4].length = &l5;
    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer = producer;
    bind[5].length = &l6;
    bind[6].buffer_type = MYSQL_TYPE_LONG;
    bind[6].buffer = &releaseyear;
    bind[7].buffer_type = MYSQL_TYPE_LONG;
    bind[7].buffer = &movieid;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) == 0 && mysql_stmt_affected_rows(stmt) > 0)
        printf("\nMovie updated successfully!\n");
    else
        printf("\nMovie ID not found!\n");

    mysql_stmt_close(stmt);
}

void deleteMovie(MYSQL *conn)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[1];
    int id;

    printf("\nEnter Movie ID to delete: ");
    scanf("%d", &id);
    while (getchar() != '\n')
        ;

    stmt = mysql_stmt_init(conn);
    const char *sql = "DELETE FROM movies WHERE movieid = ?";
    mysql_stmt_prepare(stmt, sql, strlen(sql));

    memset(bind, 0, sizeof(bind));
    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &id;

    mysql_stmt_bind_param(stmt, bind);
    if (mysql_stmt_execute(stmt) == 0 && mysql_stmt_affected_rows(stmt) > 0)
        printf("\nMovie deleted successfully!\n");
    else
        printf("\nMovie ID not found!\n");

    mysql_stmt_close(stmt);
}

void searchMovies(MYSQL *conn)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[1];
    MYSQL_BIND result[8];
    int choice, year, movieid, releaseyear, found = 0;
    char value[100], query[300];
    char title[100], category[100], genre[100], interest[100], actors[100], producer[100];
    const char *cols[7] = {"title", "category", "genre", "interest", "actors", "producer", "releaseyear"};

    printf("\n1.Title  2.Category  3.Genre  4.Interest  5.Actor  6.Producer  7.Year\nChoice: ");
    scanf("%d", &choice);
    while (getchar() != '\n')
        ;

    if (choice < 1 || choice > 7)
    {
        printf("Invalid Choice!\n");
        return;
    }

    memset(bind, 0, sizeof(bind));
    if (choice == 7)
    {
        printf("Enter Year: ");
        scanf("%d", &year);
        while (getchar() != '\n')
            ;
        sprintf(query, "SELECT * FROM movies WHERE releaseyear = ?");
        bind[0].buffer_type = MYSQL_TYPE_LONG;
        bind[0].buffer = &year;
    }
    else
    {
        printf("Enter Search Text: ");
        scanf("%99[^\n]", value);
        while (getchar() != '\n')
            ;
        sprintf(query, "SELECT * FROM movies WHERE %s LIKE CONCAT('%%', ?, '%%')", cols[choice - 1]);
        unsigned long len = strlen(value);
        bind[0].buffer_type = MYSQL_TYPE_STRING;
        bind[0].buffer = value;
        bind[0].length = &len;
    }

    stmt = mysql_stmt_init(conn);
    mysql_stmt_prepare(stmt, query, strlen(query));
    mysql_stmt_bind_param(stmt, bind);
    mysql_stmt_execute(stmt);

    memset(result, 0, sizeof(result));
    result[0].buffer_type = MYSQL_TYPE_LONG;
    result[0].buffer = &movieid;
    result[1].buffer_type = MYSQL_TYPE_STRING;
    result[1].buffer = title;
    result[1].buffer_length = sizeof(title);
    result[2].buffer_type = MYSQL_TYPE_STRING;
    result[2].buffer = category;
    result[2].buffer_length = sizeof(category);
    result[3].buffer_type = MYSQL_TYPE_STRING;
    result[3].buffer = genre;
    result[3].buffer_length = sizeof(genre);
    result[4].buffer_type = MYSQL_TYPE_STRING;
    result[4].buffer = interest;
    result[4].buffer_length = sizeof(interest);
    result[5].buffer_type = MYSQL_TYPE_STRING;
    result[5].buffer = actors;
    result[5].buffer_length = sizeof(actors);
    result[6].buffer_type = MYSQL_TYPE_STRING;
    result[6].buffer = producer;
    result[6].buffer_length = sizeof(producer);
    result[7].buffer_type = MYSQL_TYPE_LONG;
    result[7].buffer = &releaseyear;

    mysql_stmt_bind_result(stmt, result);
    while (mysql_stmt_fetch(stmt) == 0)
    {
        printf("\nID: %d | Title: %s | Category: %s | Genre: %s | Interest: %s | Actors: %s | Producer: %s | Year: %d\n",
               movieid, title, category, genre, interest, actors, producer, releaseyear);
        found = 1;
    }

    if (!found)
        printf("\nNo matching movie found!\n");

    mysql_stmt_close(stmt);
}

int main()
{
    MYSQL *conn = mysql_init(NULL);
    int role, choice;
    char pass[100];

    if (mysql_real_connect(conn, "localhost", "root", "1312", "myproject", 3306, NULL, 0) == NULL)
    {
        printf("Connection failed: %s\n", mysql_error(conn));
        return 1;
    }

    printf("MySQL Connected Successfully!\n");

    while (1)
    {
        printf("\n1. Admin  2. User  3. Exit\nChoice: ");
        scanf("%d", &role);
        while (getchar() != '\n')
            ;

        if (role == 1)
        {
            printf("Enter Password: ");
            scanf("%99[^\n]", pass);
            while (getchar() != '\n')
                ;

            if (strcmp(pass, "admin123") != 0)
            {
                printf("Wrong Password!\n");
                continue;
            }

            while (1)
            {
                printf("\n1.Add  2.View  3.Update  4.Delete  5.Back\nChoice: ");
                scanf("%d", &choice);
                while (getchar() != '\n')
                    ;

                if (choice == 1)
                    addMovie(conn);
                else if (choice == 2)
                    viewMovies(conn);
                else if (choice == 3)
                    updateMovie(conn);
                else if (choice == 4)
                    deleteMovie(conn);
                else if (choice == 5)
                    break;
            }
        }
        else if (role == 2)
        {
            while (1)
            {
                printf("\n1.View All  2.Search  3.Back\nChoice: ");
                scanf("%d", &choice);
                while (getchar() != '\n')
                    ;

                if (choice == 1)
                    viewMovies(conn);
                else if (choice == 2)
                    searchMovies(conn);
                else if (choice == 3)
                    break;
            }
        }
        else if (role == 3)
            break;
    }

    mysql_close(conn);
    printf("\nMySQL Connection Closed.\n");
    return 0;
}