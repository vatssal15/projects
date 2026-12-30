#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "course1.h"
#include "student.h"

#define MAX_COURSES 50
#define MAX_WAITLIST 100

#define REG_ACTIVE 1
#define REG_CANCELLED 2
#define REG_COMPLETED 3

struct Registration
{
    int registrationId;
    int studentId;
    int courseId;
    char registrationDate[11];
    float amountPaid;
    int status;
};

struct RegistrationNode
{
    struct Registration data;
    struct RegistrationNode *next;
};

struct WaitingEntry
{
    int studentId;
    int courseId;
};

struct CircularQueue
{
    int courseId;
    struct WaitingEntry items[MAX_WAITLIST];
    int front;
    int rear;
    int count;
};

int nextRegistrationId = 1;
struct RegistrationNode *registrationHead = NULL;
struct CircularQueue waitingQueues[MAX_COURSES];
int queueCount = 0;

void initializeQueues(void)
{
    for (int i = 0; i < MAX_COURSES; i++)
    {
        waitingQueues[i].courseId = -1;
        waitingQueues[i].front = 0;
        waitingQueues[i].rear = -1;
        waitingQueues[i].count = 0;
    }
    queueCount = 0;
}

int getQueueIndex(int courseId)
{
    for (int i = 0; i < queueCount; i++)
    {
        if (waitingQueues[i].courseId == courseId)
            return i;
    }
    if (queueCount < MAX_COURSES)
    {
        waitingQueues[queueCount].courseId = courseId;
        return queueCount++;
    }
    return -1;
}

void saveWaitingLists(void)
{
    FILE *fp = fopen("waitinglist.dat", "wb");
    if (fp == NULL)
        return;

    for (int i = 0; i < queueCount; i++)
    {
        struct CircularQueue *q = &waitingQueues[i];
        for (int j = 0; j < q->count; j++)
        {
            int pos = (q->front + j) % MAX_WAITLIST;
            fwrite(&q->items[pos], sizeof(struct WaitingEntry), 1, fp);
        }
    }

    fclose(fp);
}

void enqueue(int courseId, int studentId)
{
    int qIndex = getQueueIndex(courseId);
    if (qIndex == -1)
    {
        printf("\nMaximum waiting queues reached!");
        return;
    }

    struct CircularQueue *q = &waitingQueues[qIndex];

    if (q->count == MAX_WAITLIST)
    {
        printf("\nWaiting List is Full!");
        return;
    }

    for (int i = 0; i < q->count; i++)
    {
        int pos = (q->front + i) % MAX_WAITLIST;
        if (q->items[pos].studentId == studentId)
        {
            printf("\nStudent already in Waiting List!");
            return;
        }
    }

    q->rear = (q->rear + 1) % MAX_WAITLIST;
    q->items[q->rear].studentId = studentId;
    q->items[q->rear].courseId = courseId;
    q->count++;

    saveWaitingLists();
    printf("\nStudent Added to Waiting List!");
}

void dequeue(int qIndex)
{
    struct CircularQueue *q = &waitingQueues[qIndex];
    if (q->count == 0)
        return;

    q->front = (q->front + 1) % MAX_WAITLIST;
    q->count--;

    if (q->count == 0)
    {
        q->front = 0;
        q->rear = -1;
    }

    saveWaitingLists();
}

void saveRegistrations(void)
{
    FILE *fp = fopen("registrations.dat", "wb");
    if (fp == NULL)
    {
        printf("\nUnable to save registrations!");
        return;
    }

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        fwrite(&temp->data, sizeof(struct Registration), 1, fp);
        temp = temp->next;
    }

    fclose(fp);
}

void loadRegistrations(void)
{
    FILE *fp = fopen("registrations.dat", "rb");
    if (fp == NULL)
        return;

    struct Registration r;
    while (fread(&r, sizeof(struct Registration), 1, fp) == 1)
    {
        struct RegistrationNode *newNode =
            (struct RegistrationNode *)malloc(sizeof(struct RegistrationNode));
        if (newNode == NULL)
            break;

        newNode->data = r;
        newNode->next = registrationHead;
        registrationHead = newNode;

        if (r.registrationId >= nextRegistrationId)
            nextRegistrationId = r.registrationId + 1;
    }

    fclose(fp);
}

void loadWaitingLists(void)
{
    FILE *fp = fopen("waitinglist.dat", "rb");
    if (fp == NULL)
        return;

    struct WaitingEntry entry;
    while (fread(&entry, sizeof(entry), 1, fp) == 1)
    {
        if (findCourseNode(entry.courseId) != NULL)
            enqueue(entry.courseId, entry.studentId);
    }

    fclose(fp);
}

void freeRegistrationList(void)
{
    struct RegistrationNode *temp;
    while (registrationHead != NULL)
    {
        temp = registrationHead;
        registrationHead = registrationHead->next;
        free(temp);
    }
}

void registerStudent(void)
{
    int sid, cid;
    printf("\nEnter Student ID: ");
    scanf("%d", &sid);
    printf("Enter Course ID: ");
    scanf("%d", &cid);

    struct StudentNode *sNode = findStudentNode(sid);
    struct CourseNode *cNode = findCourseNode(cid);

    if (sNode == NULL || sNode->data.status != 1)
    {
        printf("\nInvalid or Inactive Student!");
        return;
    }

    if (cNode == NULL || cNode->data.status != 1)
    {
        printf("\nInvalid or Inactive Course!");
        return;
    }

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.studentId == sid &&
            temp->data.courseId == cid &&
            temp->data.status == REG_ACTIVE)
        {
            printf("\nAlready Registered!");
            return;
        }
        temp = temp->next;
    }

    if (cNode->data.enrolledCount >= cNode->data.capacity)
    {
        enqueue(cid, sid);
        return;
    }

    struct RegistrationNode *newNode =
        (struct RegistrationNode *)malloc(sizeof(struct RegistrationNode));
    if (newNode == NULL)
    {
        printf("\nMemory Allocation Failed!");
        return;
    }

    newNode->data.registrationId = nextRegistrationId++;
    newNode->data.studentId = sid;
    newNode->data.courseId = cid;
    newNode->data.amountPaid = cNode->data.fees;
    newNode->data.status = REG_ACTIVE;

    printf("Enter Registration Date (DD-MM-YYYY): ");
    scanf("%10s", newNode->data.registrationDate);

    newNode->next = registrationHead;
    registrationHead = newNode;

    cNode->data.enrolledCount++;
    saveCourses();
    saveRegistrations();

    printf("\nRegistration Successful!");
    printf("\nRegistration ID: %d\n", newNode->data.registrationId);
}

void displayRegistrations(void)
{
    struct RegistrationNode *temp = registrationHead;
    if (temp == NULL)
    {
        printf("\nNo Registrations Found!\n");
        return;
    }

    printf("\nID\tStudent\tCourse\tAmount\tStatus\n");
    while (temp != NULL)
    {
        printf("%d\t%d\t%d\t%.2f\t",
               temp->data.registrationId,
               temp->data.studentId,
               temp->data.courseId,
               temp->data.amountPaid);

        if (temp->data.status == REG_ACTIVE)
            printf("Active\n");
        else if (temp->data.status == REG_CANCELLED)
            printf("Cancelled\n");
        else
            printf("Completed\n");

        temp = temp->next;
    }
}

void searchRegistration(void)
{
    int id, found = 0;
    printf("\nEnter Registration ID: ");
    scanf("%d", &id);

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.registrationId == id)
        {
            printf("\nRegistration ID: %d", temp->data.registrationId);
            printf("\nStudent ID: %d", temp->data.studentId);
            printf("\nCourse ID: %d", temp->data.courseId);
            printf("\nAmount Paid: %.2f", temp->data.amountPaid);
            printf("\nDate: %s", temp->data.registrationDate);

            if (temp->data.status == REG_ACTIVE)
                printf("\nStatus: Active\n");
            else if (temp->data.status == REG_CANCELLED)
                printf("\nStatus: Cancelled\n");
            else
                printf("\nStatus: Completed\n");

            found = 1;
            break;
        }
        temp = temp->next;
    }

    if (!found)
        printf("\nRegistration Not Found!\n");
}

void viewStudentCourses(void)
{
    int id, found = 0;
    printf("\nEnter Student ID: ");
    scanf("%d", &id);

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.studentId == id && temp->data.status == REG_ACTIVE)
        {
            struct CourseNode *cNode = findCourseNode(temp->data.courseId);
            printf("\nCourse ID: %d", temp->data.courseId);
            if (cNode != NULL)
                printf("\nCourse Name: %s\n", cNode->data.courseName);
            found = 1;
        }
        temp = temp->next;
    }

    if (!found)
        printf("\nNo Active Courses Found!\n");
}

void viewCourseStudents(void)
{
    int id, found = 0;
    printf("\nEnter Course ID: ");
    scanf("%d", &id);

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.courseId == id && temp->data.status == REG_ACTIVE)
        {
            struct StudentNode *sNode = findStudentNode(temp->data.studentId);
            printf("\nStudent ID: %d", temp->data.studentId);
            if (sNode != NULL)
                printf("\nStudent Name: %s\n", sNode->data.studentName);
            found = 1;
        }
        temp = temp->next;
    }

    if (!found)
        printf("\nNo Students Found!\n");
}

void promoteWaitingStudent(int courseId)
{
    int qIndex = getQueueIndex(courseId);
    if (qIndex == -1)
        return;

    struct CircularQueue *q = &waitingQueues[qIndex];
    struct CourseNode *cNode = findCourseNode(courseId);
    if (cNode == NULL)
        return;

    while (q->count > 0)
    {
        int sid = q->items[q->front].studentId;
        dequeue(qIndex);

        struct StudentNode *sNode = findStudentNode(sid);
        if (sNode == NULL || sNode->data.status != 1)
            continue;

        int alreadyActive = 0;
        struct RegistrationNode *temp = registrationHead;
        while (temp != NULL)
        {
            if (temp->data.studentId == sid &&
                temp->data.courseId == courseId &&
                temp->data.status == REG_ACTIVE)
                alreadyActive = 1;
            temp = temp->next;
        }

        if (alreadyActive)
            continue;

        printf("\nWaiting student %d is next in queue.", sid);
        printf("\nSeat offered for enrollment.");

        struct RegistrationNode *newNode =
            (struct RegistrationNode *)malloc(sizeof(struct RegistrationNode));
        if (newNode == NULL)
            return;

        newNode->data.registrationId = nextRegistrationId++;
        newNode->data.studentId = sid;
        newNode->data.courseId = courseId;
        newNode->data.amountPaid = cNode->data.fees;
        newNode->data.status = REG_ACTIVE;
        strcpy(newNode->data.registrationDate, "Pending");

        newNode->next = registrationHead;
        registrationHead = newNode;

        cNode->data.enrolledCount++;
        saveCourses();
        saveRegistrations();

        printf("\nStudent %d Enrolled Successfully!\n", sid);
        return;
    }
}

void cancelRegistration(void)
{
    int id, found = 0;
    printf("\nEnter Registration ID: ");
    scanf("%d", &id);

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.registrationId == id && temp->data.status == REG_ACTIVE)
        {
            temp->data.status = REG_CANCELLED;
            struct CourseNode *cNode = findCourseNode(temp->data.courseId);

            if (cNode != NULL)
            {
                if (cNode->data.enrolledCount > 0)
                    cNode->data.enrolledCount--;

                saveCourses();
                promoteWaitingStudent(cNode->data.courseId);
            }

            saveRegistrations();
            printf("\nRegistration Cancelled Successfully!\n");
            found = 1;
            break;
        }
        temp = temp->next;
    }

    if (!found)
        printf("\nActive Registration Not Found!\n");
}

void completeRegistration(void)
{
    int id, found = 0;
    printf("\nEnter Registration ID: ");
    scanf("%d", &id);

    struct RegistrationNode *temp = registrationHead;
    while (temp != NULL)
    {
        if (temp->data.registrationId == id && temp->data.status == REG_ACTIVE)
        {
            temp->data.status = REG_COMPLETED;
            saveRegistrations();
            printf("\nRegistration Completed Successfully!\n");
            found = 1;
            break;
        }
        temp = temp->next;
    }

    if (!found)
        printf("\nRegistration Not Found!\n");
}

void courseRegistrationMenu(void)
{
    int choice;
    do
    {
        printf("\n====================================\n");
        printf("       COURSE REGISTRATION\n");
        printf("====================================\n");
        printf("1. Register Student\n");
        printf("2. Display All Registrations\n");
        printf("3. Search Registration\n");
        printf("4. View Student Courses\n");
        printf("5. View Course Students\n");
        printf("6. Cancel Registration\n");
        printf("7. Complete Registration\n");
        printf("8. Back to Main Menu\n");
        printf("\nEnter Your Choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1: registerStudent(); break;
            case 2: displayRegistrations(); break;
            case 3: searchRegistration(); break;
            case 4: viewStudentCourses(); break;
            case 5: viewCourseStudents(); break;
            case 6: cancelRegistration(); break;
            case 7: completeRegistration(); break;
            case 8: printf("\nReturning to Main Menu...\n"); break;
            default: printf("\nInvalid Choice!\n");
        }
    } while (choice != 8);
}

#endif