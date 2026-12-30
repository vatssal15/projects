#ifndef COURSE1_H
#define COURSE1_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COURSE_FILE "courses.dat"

struct Course
{
    int courseId;
    char courseName[100];
    char description[200];
    int duration;
    float fees;
    int capacity;
    int enrolledCount;
    int status;
};

struct CourseNode
{
    struct Course data;
    struct CourseNode *next;
};

struct CourseNode *courseHead = NULL;

void saveCourses(void)
{
    FILE *fp = fopen(COURSE_FILE, "wb");
    if (!fp)
    {
        printf("Error opening course file for saving!\n");
        return;
    }

    struct CourseNode *temp = courseHead;
    while (temp != NULL)
    {
        fwrite(&temp->data, sizeof(struct Course), 1, fp);
        temp = temp->next;
    }

    fclose(fp);
}

void loadCourses(void)
{
    FILE *fp = fopen(COURSE_FILE, "rb");
    if (!fp)
        return;

    struct Course c;
    struct CourseNode *tail = NULL;

    while (fread(&c, sizeof(struct Course), 1, fp) == 1)
    {
        struct CourseNode *newNode = (struct CourseNode *)malloc(sizeof(struct CourseNode));
        if (!newNode)
            break;

        newNode->data = c;
        newNode->next = NULL;

        if (courseHead == NULL)
        {
            courseHead = newNode;
            tail = newNode;
        }
        else
        {
            tail->next = newNode;
            tail = newNode;
        }
    }

    fclose(fp);
}

void freeCourseList(void)
{
    struct CourseNode *temp;
    while (courseHead != NULL)
    {
        temp = courseHead;
        courseHead = courseHead->next;
        free(temp);
    }
}

struct CourseNode *findCourseNode(int id)
{
    struct CourseNode *temp = courseHead;
    while (temp != NULL)
    {
        if (temp->data.courseId == id)
            return temp;
        temp = temp->next;
    }
    return NULL;
}

void displayOneCourse(struct Course *c)
{
    printf("\n----------------------------");
    printf("\nCourse ID: %d", c->courseId);
    printf("\nCourse Name: %s", c->courseName);
    printf("\nDescription: %s", c->description);
    printf("\nDuration: %d hours", c->duration);
    printf("\nFee: %.2f", c->fees);
    printf("\nCapacity: %d", c->capacity);
    printf("\nEnrollment: %d", c->enrolledCount);
    printf("\nStatus: %s", (c->status == 1) ? "Active" : "Inactive");
    printf("\n----------------------------\n");
}

void addCourse(void)
{
    int id;
    printf("Enter Course ID: ");
    scanf("%d", &id);

    if (findCourseNode(id) != NULL)
    {
        printf("Course ID already exists!\n");
        return;
    }

    struct CourseNode *newNode = (struct CourseNode *)malloc(sizeof(struct CourseNode));
    if (!newNode)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    newNode->data.courseId = id;
    printf("Enter course name: ");
    scanf(" %99[^\n]", newNode->data.courseName);
    printf("Enter course description: ");
    scanf(" %199[^\n]", newNode->data.description);
    printf("Enter course duration: ");
    scanf("%d", &newNode->data.duration);
    printf("Enter course fees: ");
    scanf("%f", &newNode->data.fees);
    printf("Enter capacity: ");
    scanf("%d", &newNode->data.capacity);
    newNode->data.enrolledCount = 0;
    printf("Course activity (1 = Active, 0 = Inactive): ");
    scanf("%d", &newNode->data.status);

    newNode->next = courseHead;
    courseHead = newNode;

    saveCourses();
    printf("Course added and saved successfully!\n");
}

void displayCourses(void)
{
    if (courseHead == NULL)
    {
        printf("\nNo courses available.\n");
        return;
    }
    struct CourseNode *temp = courseHead;
    while (temp != NULL)
    {
        displayOneCourse(&temp->data);
        temp = temp->next;
    }
}

void searchCourseById(void)
{
    int id;
    printf("\nEnter Course ID: ");
    scanf("%d", &id);

    struct CourseNode *temp = findCourseNode(id);
    if (temp != NULL)
    {
        displayOneCourse(&temp->data);
        return;
    }
    printf("\nCourse not found!\n");
}

void searchCourseByName(void)
{
    char name[100];
    int found = 0;
    printf("\nEnter Course Name: ");
    scanf(" %99[^\n]", name);

    struct CourseNode *temp = courseHead;
    while (temp != NULL)
    {
        if (strcasecmp(temp->data.courseName, name) == 0)
        {
            displayOneCourse(&temp->data);
            found = 1;
        }
        temp = temp->next;
    }
    if (!found)
        printf("\nCourse not found!\n");
}

void updateCourse(void)
{
    int id;
    printf("\nEnter Course ID to update: ");
    scanf("%d", &id);

    struct CourseNode *temp = findCourseNode(id);
    if (temp != NULL)
    {
        printf("Enter new course name: ");
        scanf(" %99[^\n]", temp->data.courseName);
        printf("Enter new description: ");
        scanf(" %199[^\n]", temp->data.description);
        printf("Enter new duration: ");
        scanf("%d", &temp->data.duration);
        printf("Enter new fee: ");
        scanf("%f", &temp->data.fees);
        printf("Enter new capacity: ");
        scanf("%d", &temp->data.capacity);
        printf("Enter new status (1 = Active, 0 = Inactive): ");
        scanf("%d", &temp->data.status);

        saveCourses();
        printf("Course updated and saved successfully!\n");
        return;
    }
    printf("\nCourse not found!\n");
}

void deleteCourse(void)
{
    int id;
    printf("\nEnter Course ID to deactivate: ");
    scanf("%d", &id);

    struct CourseNode *temp = findCourseNode(id);
    if (temp != NULL)
    {
        if (temp->data.enrolledCount > 0)
        {
            printf("Cannot deactivate course while active registrations exist!\n");
            return;
        }
        temp->data.status = 0;
        saveCourses();
        printf("Course deactivated and saved successfully!\n");
        return;
    }
    printf("\nCourse not found!\n");
}

void sortCoursesByName(void)
{
    if (courseHead == NULL || courseHead->next == NULL)
        return;
    struct CourseNode *i, *j;
    struct Course temp;
    for (i = courseHead; i != NULL; i = i->next)
    {
        for (j = i->next; j != NULL; j = j->next)
        {
            if (strcasecmp(i->data.courseName, j->data.courseName) > 0)
            {
                temp = i->data;
                i->data = j->data;
                j->data = temp;
            }
        }
    }
    saveCourses();
    printf("\nCourses sorted by name and saved.\n");
}

void sortCoursesByFee(void)
{
    if (courseHead == NULL || courseHead->next == NULL)
        return;
    struct CourseNode *i, *j;
    struct Course temp;
    for (i = courseHead; i != NULL; i = i->next)
    {
        for (j = i->next; j != NULL; j = j->next)
        {
            if (i->data.fees > j->data.fees)
            {
                temp = i->data;
                i->data = j->data;
                j->data = temp;
            }
        }
    }
    saveCourses();
    printf("\nCourses sorted by fee and saved.\n");
}

void displayAvailableCourses(void)
{
    int found = 0;
    struct CourseNode *temp = courseHead;
    while (temp != NULL)
    {
        if (temp->data.status == 1 && temp->data.enrolledCount < temp->data.capacity)
        {
            displayOneCourse(&temp->data);
            found = 1;
        }
        temp = temp->next;
    }
    if (!found)
        printf("\nNo active courses with available seats.\n");
}

void courseMenu(void)
{
    int choice;
    do
    {
        printf("\n====== COURSE MANAGEMENT ======\n");
        printf("1. Add New Course\n");
        printf("2. Display All Courses\n");
        printf("3. Search Course by ID\n");
        printf("4. Search Course by Name\n");
        printf("5. Update Course Details\n");
        printf("6. Delete / Deactivate Course\n");
        printf("7. Sort Courses by Name\n");
        printf("8. Sort Courses by Fee\n");
        printf("9. Display Available Courses\n");
        printf("10. Back to Main Menu\n");
        printf("Enter Your Choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1: addCourse(); break;
            case 2: displayCourses(); break;
            case 3: searchCourseById(); break;
            case 4: searchCourseByName(); break;
            case 5: updateCourse(); break;
            case 6: deleteCourse(); break;
            case 7: sortCoursesByName(); break;
            case 8: sortCoursesByFee(); break;
            case 9: displayAvailableCourses(); break;
            case 10: printf("\nReturning to Main Menu...\n"); break;
            default: printf("Invalid choice! Please try again.\n");
        }
    } while (choice != 10);
}

#endif