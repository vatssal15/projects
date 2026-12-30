#ifndef STUDENT_H
#define STUDENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STUDENT_FILE "students.dat"
#define COUNTER_FILE "student_counter.dat"

/* Prototype linking to registration.h */
void viewCourseStudents(void);

struct Student
{
    int studentId;
    char studentName[100];
    char gender[10];
    char email[100];
    char phone[15];
    char address[200];
    char admissionDate[11];
    int status;
};

struct StudentNode
{
    struct Student data;
    struct StudentNode *next;
};

struct StudentNode *studentHead = NULL;
int nextStudentId = 1001;

void readString(char str[], int size)
{
    if (fgets(str, size, stdin) != NULL)
    {
        str[strcspn(str, "\n")] = '\0';
    }
}

void insertStudent(struct Student s)
{
    struct StudentNode *newNode = (struct StudentNode *)malloc(sizeof(struct StudentNode));
    if (newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    newNode->data = s;
    newNode->next = NULL;

    if (studentHead == NULL)
    {
        studentHead = newNode;
    }
    else
    {
        struct StudentNode *temp = studentHead;
        while (temp->next != NULL)
            temp = temp->next;
        temp->next = newNode;
    }
}

void saveStudents(void)
{
    FILE *fp = fopen(STUDENT_FILE, "wb");
    if (fp == NULL)
    {
        printf("Error Opening Student File!\n");
        return;
    }

    struct StudentNode *temp = studentHead;
    while (temp != NULL)
    {
        fwrite(&temp->data, sizeof(struct Student), 1, fp);
        temp = temp->next;
    }

    fclose(fp);
}

void loadStudents(void)
{
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL)
        return;

    struct Student s;
    while (fread(&s, sizeof(struct Student), 1, fp) == 1)
    {
        insertStudent(s);
    }

    fclose(fp);
}

void saveCounter(void)
{
    FILE *fp = fopen(COUNTER_FILE, "wb");
    if (fp == NULL)
        return;

    fwrite(&nextStudentId, sizeof(int), 1, fp);
    fclose(fp);
}

void loadCounter(void)
{
    FILE *fp = fopen(COUNTER_FILE, "rb");
    if (fp == NULL)
        return;

    fread(&nextStudentId, sizeof(int), 1, fp);
    fclose(fp);
}

void freeStudentList(void)
{
    struct StudentNode *temp;
    while (studentHead != NULL)
    {
        temp = studentHead;
        studentHead = studentHead->next;
        free(temp);
    }
}

struct StudentNode *findStudentNode(int id)
{
    struct StudentNode *temp = studentHead;
    while (temp != NULL)
    {
        if (temp->data.studentId == id)
            return temp;
        temp = temp->next;
    }
    return NULL;
}

void displayStudent(struct Student s)
{
    printf("\n------------------------------------\n");
    printf("Student ID     : %d\n", s.studentId);
    printf("Name           : %s\n", s.studentName);
    printf("Gender         : %s\n", s.gender);
    printf("Email          : %s\n", s.email);
    printf("Phone          : %s\n", s.phone);
    printf("Address        : %s\n", s.address);
    printf("Admission Date : %s\n", s.admissionDate);
    printf("Status         : %s\n", (s.status == 1) ? "Active" : "Inactive");
    printf("------------------------------------\n");
}

void addStudent(void)
{
    struct Student s;
    struct StudentNode *temp = studentHead;
    struct StudentNode *inactiveNode = NULL;

    while (temp != NULL)
    {
        if (temp->data.status == 0)
        {
            inactiveNode = temp;
            break;
        }
        temp = temp->next;
    }

    if (inactiveNode != NULL)
        s.studentId = inactiveNode->data.studentId;
    else
        s.studentId = nextStudentId++;

    printf("\nEnter Student Name: ");
    readString(s.studentName, sizeof(s.studentName));

    printf("Enter Gender: ");
    readString(s.gender, sizeof(s.gender));

    printf("Enter Email: ");
    readString(s.email, sizeof(s.email));

    printf("Enter Phone Number: ");
    readString(s.phone, sizeof(s.phone));

    printf("Enter Address: ");
    readString(s.address, sizeof(s.address));

    printf("Enter Admission Date (DD-MM-YYYY): ");
    readString(s.admissionDate, sizeof(s.admissionDate));

    s.status = 1;

    if (inactiveNode != NULL)
        inactiveNode->data = s;
    else
        insertStudent(s);

    saveStudents();
    saveCounter();

    printf("\nStudent Added Successfully!\n");
    printf("Student ID: %d\n", s.studentId);
}

void displayStudents(void)
{
    struct StudentNode *temp = studentHead;
    int found = 0;

    while (temp != NULL)
    {
        if (temp->data.status == 1)
        {
            displayStudent(temp->data);
            found = 1;
        }
        temp = temp->next;
    }

    if (found == 0)
        printf("\nNo Active Student Records Found!\n");
}

void searchStudentById(void)
{
    int id;
    printf("\nEnter Student ID: ");
    scanf("%d", &id);
    getchar();

    struct StudentNode *temp = findStudentNode(id);

    if (temp == NULL || temp->data.status == 0)
        printf("\nActive Student Not Found!\n");
    else
        displayStudent(temp->data);
}

void searchStudentByName(void)
{
    char name[100];
    struct StudentNode *temp = studentHead;
    int found = 0;

    printf("\nEnter Student Name: ");
    readString(name, sizeof(name));

    while (temp != NULL)
    {
        if (temp->data.status == 1 && strcasecmp(temp->data.studentName, name) == 0)
        {
            displayStudent(temp->data);
            found = 1;
        }
        temp = temp->next;
    }

    if (found == 0)
        printf("\nStudent Not Found!\n");
}

void updateStudent(void)
{
    int id;
    printf("\nEnter Student ID to Update: ");
    scanf("%d", &id);
    getchar();

    struct StudentNode *temp = findStudentNode(id);
    if (temp == NULL || temp->data.status == 0)
    {
        printf("\nActive Student Not Found!\n");
        return;
    }

    printf("\nEnter New Name: ");
    readString(temp->data.studentName, sizeof(temp->data.studentName));

    printf("Enter New Gender: ");
    readString(temp->data.gender, sizeof(temp->data.gender));

    printf("Enter New Email: ");
    readString(temp->data.email, sizeof(temp->data.email));

    printf("Enter New Phone Number: ");
    readString(temp->data.phone, sizeof(temp->data.phone));

    printf("Enter New Address: ");
    readString(temp->data.address, sizeof(temp->data.address));

    printf("Enter New Admission Date: ");
    readString(temp->data.admissionDate, sizeof(temp->data.admissionDate));

    saveStudents();
    printf("\nStudent Details Updated Successfully!\n");
}

void deleteStudent(void)
{
    int id;
    printf("\nEnter Student ID to Deactivate: ");
    scanf("%d", &id);
    getchar();

    struct StudentNode *temp = findStudentNode(id);
    if (temp == NULL)
    {
        printf("\nStudent Not Found!\n");
        return;
    }

    if (temp->data.status == 0)
    {
        printf("\nStudent is Already Inactive!\n");
        return;
    }

    temp->data.status = 0;
    saveStudents();
    printf("\nStudent Deactivated Successfully!\n");
}

void sortStudents(void)
{
    struct StudentNode *i, *j;
    struct Student temp;

    if (studentHead == NULL)
    {
        printf("\nNo Student Records Found!\n");
        return;
    }

    for (i = studentHead; i != NULL; i = i->next)
    {
        for (j = i->next; j != NULL; j = j->next)
        {
            if (strcasecmp(i->data.studentName, j->data.studentName) > 0)
            {
                temp = i->data;
                i->data = j->data;
                j->data = temp;
            }
        }
    }

    printf("\nStudents Sorted Alphabetically:\n");
    displayStudents();
}

void studentMenu(void)
{
    int choice;
    do
    {
        system("clear");
        printf("\n====================================\n");
        printf("      STUDENT MANAGEMENT SYSTEM\n");
        printf("====================================\n");
        printf("1. Add Student\n");
        printf("2. Display All Students\n");
        printf("3. Search Student by ID\n");
        printf("4. Search Student by Name\n");
        printf("5. Update Student Details\n");
        printf("6. Delete / Deactivate Student\n");
        printf("7. Display Students Alphabetically\n");
        printf("8. View Students Registered for a Course\n");
        printf("9. Back to Main Menu\n");
        printf("\nEnter Your Choice: ");
        scanf("%d", &choice);
        getchar();

        switch (choice)
        {
            case 1: addStudent(); break;
            case 2: displayStudents(); break;
            case 3: searchStudentById(); break;
            case 4: searchStudentByName(); break;
            case 5: updateStudent(); break;
            case 6: deleteStudent(); break;
            case 7: sortStudents(); break;
            case 8: 
                viewCourseStudents(); 
                getchar(); 
                break;
            case 9: printf("\nReturning to Main Menu...\n"); break;
            default: printf("\nInvalid Choice!\n");
        }

        if (choice != 9)
        {
            printf("\nPress Enter to continue...");
            getchar();
        }
    } while (choice != 9);
}

#endif  