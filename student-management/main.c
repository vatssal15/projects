#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "course1.h"
#include "student.h"
#include "registration.h"

#define MAX_STACK 100
#define HISTORY_FILE "history.dat"

#define OP_ADD_COURSE     1
#define OP_UPDATE_COURSE  2
#define OP_DELETE_COURSE  3
#define OP_ADD_STUDENT    4
#define OP_UPDATE_STUDENT 5
#define OP_DELETE_STUDENT 6
#define OP_REGISTER       7
#define OP_CANCEL_REG     8
#define OP_COMPLETE_REG   9
#define OP_WAITLIST_ADD   10

struct UndoAction
{
    int operationType;
    int recordId;
    char description[150];
    struct Course oldCourse;
    struct Student oldStudent;
    struct Registration oldRegistration;
};

struct Stack
{
    struct UndoAction items[MAX_STACK];
    int top;
};

struct Stack undoStack;

void initStack(void)
{
    undoStack.top = -1;
}

void saveHistory(void)
{
    FILE *fp = fopen(HISTORY_FILE, "wb");
    if (fp == NULL)
        return;

    fwrite(&undoStack.top, sizeof(int), 1, fp);
    if (undoStack.top >= 0)
    {
        fwrite(undoStack.items, sizeof(struct UndoAction), undoStack.top + 1, fp);
    }
    fclose(fp);
}

void loadHistory(void)
{
    FILE *fp = fopen(HISTORY_FILE, "rb");
    if (fp == NULL)
        return;

    if (fread(&undoStack.top, sizeof(int), 1, fp) == 1)
    {
        if (undoStack.top >= 0 && undoStack.top < MAX_STACK)
        {
            fread(undoStack.items, sizeof(struct UndoAction), undoStack.top + 1, fp);
        }
        else
        {
            undoStack.top = -1;
        }
    }
    fclose(fp);
}

void pushAction(struct UndoAction action)
{
    if (undoStack.top >= MAX_STACK - 1)
    {
        for (int i = 0; i < MAX_STACK - 1; i++)
            undoStack.items[i] = undoStack.items[i + 1];
        undoStack.top = MAX_STACK - 2;
    }
    undoStack.items[++undoStack.top] = action;
    saveHistory();
}

int popAction(struct UndoAction *action)
{
    if (undoStack.top < 0)
        return 0;

    *action = undoStack.items[undoStack.top--];
    saveHistory();
    return 1;
}

void syncRecentActivity(void)
{
    if (courseHead != NULL)
    {
        int found = 0;
        for (int i = 0; i <= undoStack.top; i++)
        {
            if (undoStack.items[i].operationType == OP_ADD_COURSE &&
                undoStack.items[i].recordId == courseHead->data.courseId)
            {
                found = 1;
                break;
            }
        }
        if (!found)
        {
            struct UndoAction act;
            memset(&act, 0, sizeof(act));
            act.operationType = OP_ADD_COURSE;
            act.recordId = courseHead->data.courseId;
            act.oldCourse = courseHead->data;
            snprintf(act.description, sizeof(act.description),
                     "Added Course [%d] %s", courseHead->data.courseId, courseHead->data.courseName);
            pushAction(act);
        }
    }

    struct StudentNode *sTemp = studentHead;
    while (sTemp != NULL)
    {
        if (sTemp->next == NULL)
        {
            int found = 0;
            for (int i = 0; i <= undoStack.top; i++)
            {
                if (undoStack.items[i].operationType == OP_ADD_STUDENT &&
                    undoStack.items[i].recordId == sTemp->data.studentId)
                {
                    found = 1;
                    break;
                }
            }
            if (!found)
            {
                struct UndoAction act;
                memset(&act, 0, sizeof(act));
                act.operationType = OP_ADD_STUDENT;
                act.recordId = sTemp->data.studentId;
                act.oldStudent = sTemp->data;
                snprintf(act.description, sizeof(act.description),
                         "Added Student [%d] %s", sTemp->data.studentId, sTemp->data.studentName);
                pushAction(act);
            }
        }
        sTemp = sTemp->next;
    }

    if (registrationHead != NULL)
    {
        int found = 0;
        for (int i = 0; i <= undoStack.top; i++)
        {
            if ((undoStack.items[i].operationType == OP_REGISTER ||
                 undoStack.items[i].operationType == OP_CANCEL_REG) &&
                undoStack.items[i].recordId == registrationHead->data.registrationId)
            {
                found = 1;
                break;
            }
        }
        if (!found)
        {
            struct UndoAction act;
            memset(&act, 0, sizeof(act));
            act.operationType = (registrationHead->data.status == REG_CANCELLED) ? OP_CANCEL_REG : OP_REGISTER;
            act.recordId = registrationHead->data.registrationId;
            act.oldRegistration = registrationHead->data;
            snprintf(act.description, sizeof(act.description),
                     "Registration [%d]: Student %d -> Course %d",
                     registrationHead->data.registrationId,
                     registrationHead->data.studentId,
                     registrationHead->data.courseId);
            pushAction(act);
        }
    }
}

void undoLastOperation(void)
{
    syncRecentActivity();

    if (undoStack.top < 0)
    {
        printf("\nNothing to undo! Activity stack is empty.\n");
        return;
    }

    struct UndoAction act = undoStack.items[undoStack.top];
    printf("\nLast Operation: %s\n", act.description);
    printf("Confirm Undo? (1 = Yes, 0 = No): ");
    int confirm;
    scanf("%d", &confirm);
    if (confirm != 1)
    {
        printf("\nUndo cancelled.\n");
        return;
    }

    int success = 0;

    if (act.operationType == OP_ADD_COURSE)
    {
        struct CourseNode *c = findCourseNode(act.recordId);
        if (c != NULL)
        {
            if (c->data.enrolledCount > 0)
            {
                printf("\nCannot undo: Course still has active enrollments!\n");
                return;
            }
            c->data.status = 0;
            saveCourses();
            success = 1;
        }
    }
    else if (act.operationType == OP_UPDATE_COURSE || act.operationType == OP_DELETE_COURSE)
    {
        struct CourseNode *c = findCourseNode(act.recordId);
        if (c != NULL)
        {
            c->data = act.oldCourse;
            saveCourses();
            success = 1;
        }
    }
    else if (act.operationType == OP_ADD_STUDENT)
    {
        struct StudentNode *s = findStudentNode(act.recordId);
        if (s != NULL)
        {
            s->data.status = 0;
            saveStudents();
            success = 1;
        }
    }
    else if (act.operationType == OP_UPDATE_STUDENT || act.operationType == OP_DELETE_STUDENT)
    {
        struct StudentNode *s = findStudentNode(act.recordId);
        if (s != NULL)
        {
            s->data = act.oldStudent;
            saveStudents();
            success = 1;
        }
    }
    else if (act.operationType == OP_REGISTER)
    {
        struct RegistrationNode *r = registrationHead;
        while (r != NULL)
        {
            if (r->data.registrationId == act.recordId && r->data.status == REG_ACTIVE)
            {
                r->data.status = REG_CANCELLED;
                struct CourseNode *c = findCourseNode(r->data.courseId);
                if (c != NULL && c->data.enrolledCount > 0)
                {
                    c->data.enrolledCount--;
                    saveCourses();
                }
                saveRegistrations();
                success = 1;
                break;
            }
            r = r->next;
        }
    }
    else if (act.operationType == OP_CANCEL_REG)
    {
        struct RegistrationNode *r = registrationHead;
        while (r != NULL)
        {
            if (r->data.registrationId == act.recordId && r->data.status == REG_CANCELLED)
            {
                struct CourseNode *c = findCourseNode(r->data.courseId);
                if (c != NULL && c->data.enrolledCount < c->data.capacity)
                {
                    r->data.status = REG_ACTIVE;
                    c->data.enrolledCount++;
                    saveCourses();
                    saveRegistrations();
                    success = 1;
                }
                else
                {
                    printf("\nCannot undo cancellation: Course is now at full capacity!\n");
                    return;
                }
                break;
            }
            r = r->next;
        }
    }

    if (success)
    {
        popAction(&act);
        printf("\nUndo successful! Reverted: %s\n", act.description);
    }
    else
    {
        printf("\nUnable to reverse the selected operation (record may already be modified).\n");
    }
}

void viewActivityHistory(void)
{
    syncRecentActivity();

    printf("\n====================================\n");
    printf("      ACTIVITY HISTORY (LIFO)       \n");
    printf("====================================\n");

    if (undoStack.top < 0)
    {
        printf("No recent activity recorded.\n");
        return;
    }

    for (int i = undoStack.top; i >= 0; i--)
    {
        printf("%d. %s%s\n",
               undoStack.top - i + 1,
               undoStack.items[i].description,
               (i == undoStack.top) ? "  <-- [TOP / LATEST]" : "");
    }
}

void peekWaitingList(void)
{
    int cid;
    printf("\nEnter Course ID: ");
    scanf("%d", &cid);

    int qIndex = getQueueIndex(cid);
    if (qIndex == -1 || waitingQueues[qIndex].count == 0)
    {
        printf("\nWaiting list is empty for Course ID %d.\n", cid);
        return;
    }

    struct CircularQueue *q = &waitingQueues[qIndex];
    int nextSid = q->items[q->front].studentId;
    struct StudentNode *s = findStudentNode(nextSid);

    printf("\nNext Student in Queue for Course %d:\n", cid);
    printf("Student ID   : %d\n", nextSid);
    if (s != NULL)
        printf("Student Name : %s\n", s->data.studentName);
}

void displayCourseWaitingList(void)
{
    int cid;
    printf("\nEnter Course ID: ");
    scanf("%d", &cid);

    int qIndex = getQueueIndex(cid);
    if (qIndex == -1 || waitingQueues[qIndex].count == 0)
    {
        printf("\nNo students waiting for Course ID %d.\n", cid);
        return;
    }

    struct CircularQueue *q = &waitingQueues[qIndex];
    printf("\n--- Waiting List for Course %d (Total: %d) ---\n", cid, q->count);
    for (int i = 0; i < q->count; i++)
    {
        int pos = (q->front + i) % MAX_WAITLIST;
        int sid = q->items[pos].studentId;
        struct StudentNode *s = findStudentNode(sid);
        printf("%d. Student ID: %d | Name: %s\n",
               i + 1, sid, (s != NULL) ? s->data.studentName : "Unknown");
    }
}

void searchStudentInWaitingList(void)
{
    int sid, found = 0;
    printf("\nEnter Student ID to search in waiting lists: ");
    scanf("%d", &sid);

    for (int i = 0; i < queueCount; i++)
    {
        struct CircularQueue *q = &waitingQueues[i];
        for (int j = 0; j < q->count; j++)
        {
            int pos = (q->front + j) % MAX_WAITLIST;
            if (q->items[pos].studentId == sid)
            {
                struct CourseNode *c = findCourseNode(q->courseId);
                printf("\nFound in Course %d (%s) at Queue Position #%d\n",
                       q->courseId,
                       (c != NULL) ? c->data.courseName : "Unknown",
                       j + 1);
                found = 1;
            }
        }
    }

    if (!found)
        printf("\nStudent ID %d is not in any waiting list.\n", sid);
}

void manualEnqueueStudent(void)
{
    int sid, cid;
    printf("\nEnter Student ID: ");
    scanf("%d", &sid);
    printf("Enter Course ID: ");
    scanf("%d", &cid);

    struct StudentNode *s = findStudentNode(sid);
    struct CourseNode *c = findCourseNode(cid);

    if (s == NULL || s->data.status != 1)
    {
        printf("\nInvalid or Inactive Student!\n");
        return;
    }
    if (c == NULL || c->data.status != 1)
    {
        printf("\nInvalid or Inactive Course!\n");
        return;
    }

    enqueue(cid, sid);
    printf("\n");

    struct UndoAction act;
    memset(&act, 0, sizeof(act));
    act.operationType = OP_WAITLIST_ADD;
    act.recordId = sid;
    snprintf(act.description, sizeof(act.description),
             "Added Student %d to Waiting List for Course %d", sid, cid);
    pushAction(act);
}

void promoteNextFromWaitingList(void)
{
    int cid;
    printf("\nEnter Course ID to promote next student: ");
    scanf("%d", &cid);

    struct CourseNode *c = findCourseNode(cid);
    if (c == NULL || c->data.status != 1)
    {
        printf("\nInvalid or Inactive Course!\n");
        return;
    }

    if (c->data.enrolledCount >= c->data.capacity)
    {
        printf("\nCourse is full (%d/%d). Cancel a registration or increase capacity first.\n",
               c->data.enrolledCount, c->data.capacity);
        return;
    }

    int qIndex = getQueueIndex(cid);
    if (qIndex == -1 || waitingQueues[qIndex].count == 0)
    {
        printf("\nWaiting list is empty for Course %d.\n", cid);
        return;
    }

    promoteWaitingStudent(cid);
}

void displayAllWaitingLists(void)
{
    int totalWaiting = 0;
    printf("\n====================================\n");
    printf("       ALL ACTIVE WAITING LISTS     \n");
    printf("====================================\n");

    for (int i = 0; i < queueCount; i++)
    {
        struct CircularQueue *q = &waitingQueues[i];
        if (q->count > 0)
        {
            struct CourseNode *c = findCourseNode(q->courseId);
            printf("\nCourse [%d] %s (%d waiting):\n",
                   q->courseId,
                   (c != NULL) ? c->data.courseName : "Unknown",
                   q->count);

            for (int j = 0; j < q->count; j++)
            {
                int pos = (q->front + j) % MAX_WAITLIST;
                int sid = q->items[pos].studentId;
                struct StudentNode *s = findStudentNode(sid);
                printf("   %d. Student ID: %d (%s)\n",
                       j + 1, sid, (s != NULL) ? s->data.studentName : "Unknown");
                totalWaiting++;
            }
        }
    }

    if (totalWaiting == 0)
        printf("\nAll waiting lists are currently empty.\n");
}

void waitingListMenu(void)
{
    int choice;
    do
    {
    
        printf("\n====================================\n");
        printf("      WAITING LIST MANAGEMENT       \n");
        printf("====================================\n");
        printf("1. Enqueue Student to Waiting List\n");
        printf("2. Promote / Dequeue Next Student\n");
        printf("3. Peek Next Student in Course Queue\n");
        printf("4. Display Waiting List for a Course\n");
        printf("5. Display All Waiting Lists\n");
        printf("6. Search Student in Waiting Lists\n");
        printf("7. Back to Main Menu\n");
        printf("\nEnter Your Choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1: manualEnqueueStudent(); break;
            case 2: promoteNextFromWaitingList(); break;
            case 3: peekWaitingList(); break;
            case 4: displayCourseWaitingList(); break;
            case 5: displayAllWaitingLists(); break;
            case 6: searchStudentInWaitingList(); break;
            case 7: printf("\nReturning to Main Menu...\n"); break;
            default: printf("\nInvalid Choice!\n");
        }

        if (choice != 7)
        {
            printf("\nPress Enter to continue...");
            getchar(); getchar();
        }
    } while (choice != 7);
}

void showDashboardSummary(void)
{
    int totalCourses = 0, totalStudents = 0, activeRegs = 0, totalWaiting = 0;

    struct CourseNode *c = courseHead;
    while (c != NULL)
    {
        if (c->data.status == 1) totalCourses++;
        c = c->next;
    }

    struct StudentNode *s = studentHead;
    while (s != NULL)
    {
        if (s->data.status == 1) totalStudents++;
        s = s->next;
    }

    struct RegistrationNode *r = registrationHead;
    while (r != NULL)
    {
        if (r->data.status == REG_ACTIVE) activeRegs++;
        r = r->next;
    }

    for (int i = 0; i < queueCount; i++)
        totalWaiting += waitingQueues[i].count;

    printf("\n+------------------------------------------+\n");
    printf("|       COURSE MANAGEMENT DASHBOARD        |\n");
    printf("+--------------------+---------------------+\n");
    printf("| Active Courses: %-2d | Active Students: %-3d|\n", totalCourses, totalStudents);
    printf("| Active Regs   : %-2d | Waiting List   : %-3d|\n", activeRegs, totalWaiting);
    printf("+--------------------+---------------------+\n");
}

void generateCourseReport(void)
{
    printf("\n--- COURSE REPORT (ALL ACTIVE COURSES) ---\n");
    struct CourseNode *c = courseHead;
    int count = 0;
    while (c != NULL)
    {
        if (c->data.status == 1)
        {
            printf("ID: %d | %-22s | Duration: %3d hrs | Fee: %8.2f | Enrolled: %d/%d\n",
                   c->data.courseId, c->data.courseName, c->data.duration,
                   c->data.fees, c->data.enrolledCount, c->data.capacity);
            count++;
        }
        c = c->next;
    }
    if (count == 0) printf("No active courses found.\n");
}

void generateStudentReport(void)
{
    printf("\n--- STUDENT REPORT (ALL ACTIVE STUDENTS) ---\n");
    struct StudentNode *s = studentHead;
    int count = 0;
    while (s != NULL)
    {
        if (s->data.status == 1)
        {
            printf("ID: %d | %-20s | Phone: %-12s | Email: %s\n",
                   s->data.studentId, s->data.studentName, s->data.phone, s->data.email);
            count++;
        }
        s = s->next;
    }
    if (count == 0) printf("No active students found.\n");
}

void generateEnrollmentReport(void)
{
    printf("\n--- ENROLLMENT REPORT (COURSE-WISE) ---\n");
    struct CourseNode *c = courseHead;
    if (c == NULL)
    {
        printf("No courses available.\n");
        return;
    }

    while (c != NULL)
    {
        printf("\nCourse [%d] %s (Enrolled: %d/%d):\n",
               c->data.courseId, c->data.courseName, c->data.enrolledCount, c->data.capacity);
        int found = 0;
        struct RegistrationNode *r = registrationHead;
        while (r != NULL)
        {
            if (r->data.courseId == c->data.courseId && r->data.status == REG_ACTIVE)
            {
                struct StudentNode *s = findStudentNode(r->data.studentId);
                printf("   - Student ID: %d | Name: %s | Date: %s\n",
                       r->data.studentId,
                       (s != NULL) ? s->data.studentName : "Unknown",
                       r->data.registrationDate);
                found = 1;
            }
            r = r->next;
        }
        if (!found) printf("   (No active students enrolled)\n");
        c = c->next;
    }
}

void generateFeeReport(void)
{
    float totalCollected = 0.0f;
    int paidCount = 0;

    printf("\n--- FEE COLLECTION REPORT ---\n");
    struct RegistrationNode *r = registrationHead;
    while (r != NULL)
    {
        if (r->data.status == REG_ACTIVE || r->data.status == REG_COMPLETED)
        {
            printf("Reg ID: %d | Student: %d | Course: %d | Fee Paid: %.2f\n",
                   r->data.registrationId, r->data.studentId, r->data.courseId, r->data.amountPaid);
            totalCollected += r->data.amountPaid;
            paidCount++;
        }
        r = r->next;
    }
    printf("--------------------------------------------\n");
    printf("Total Active/Completed Registrations : %d\n", paidCount);
    printf("Total Fees Collected                 : %.2f\n", totalCollected);
}

void generateCancellationReport(void)
{
    int count = 0;
    printf("\n--- CANCELLATION REPORT ---\n");
    struct RegistrationNode *r = registrationHead;
    while (r != NULL)
    {
        if (r->data.status == REG_CANCELLED)
        {
            printf("Reg ID: %d | Student ID: %d | Course ID: %d | Date: %s\n",
                   r->data.registrationId, r->data.studentId, r->data.courseId, r->data.registrationDate);
            count++;
        }
        r = r->next;
    }
    if (count == 0) printf("No cancelled registrations found.\n");
}

void generateCourseCapacityReport(void)
{
    printf("\n--- COURSE CAPACITY & SEAT AVAILABILITY REPORT ---\n");
    struct CourseNode *c = courseHead;
    if (c == NULL)
    {
        printf("No courses available.\n");
        return;
    }

    while (c != NULL)
    {
        int available = c->data.capacity - c->data.enrolledCount;
        if (available < 0) available = 0;
        printf("Course [%d] %-20s | Capacity: %3d | Occupied: %3d | Available: %3d | Status: %s\n",
               c->data.courseId, c->data.courseName, c->data.capacity,
               c->data.enrolledCount, available,
               (c->data.status == 1) ? "Active" : "Inactive");
        c = c->next;
    }
}

void reportsMenu(void)
{
    int choice;
    do
    {

        showDashboardSummary();
        printf("\n====================================\n");
        printf("        REPORTS AND ANALYTICS       \n");
        printf("====================================\n");
        printf("1. Course Report (Available Courses)\n");
        printf("2. Student Report (Registered Students)\n");
        printf("3. Enrollment Report (Students per Course)\n");
        printf("4. Student Course Report (Courses by Student)\n");
        printf("5. Fee Collection Report\n");
        printf("6. Pending Report (All Waiting Lists)\n");
        printf("7. Cancellation Report\n");
        printf("8. Course Capacity Report\n");
        printf("9. Back to Main Menu\n");
        printf("\nEnter Your Choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1: generateCourseReport(); break;
            case 2: generateStudentReport(); break;
            case 3: generateEnrollmentReport(); break;
            case 4: viewStudentCourses(); break;
            case 5: generateFeeReport(); break;
            case 6: displayAllWaitingLists(); break;
            case 7: generateCancellationReport(); break;
            case 8: generateCourseCapacityReport(); break;
            case 9: printf("\nReturning to Main Menu...\n"); break;
            default: printf("\nInvalid Choice!\n");
        }

        if (choice != 9)
        {
            printf("\nPress Enter to continue...");
            getchar(); getchar();
        }
    } while (choice != 9);
}

int main(void)
{
    int choice;

    initStack();
    initializeQueues();
    loadCourses();
    loadStudents();
    loadCounter();
    loadRegistrations();
    loadWaitingLists();
    loadHistory();

    while (1)
    {
        

        printf("\n====================================\n");
        printf("      COURSE MANAGEMENT PORTAL\n");
        printf("             MAIN MENU\n");
        printf("====================================\n");
        printf("1. Course Management\n");
        printf("2. Student Management\n");
        printf("3. Course Registration\n");
        printf("4. Waiting List Management\n");
        printf("5. Reports and Analytics\n");
        printf("6. Undo Last Operation\n");
        printf("7. View Activity History\n");
        printf("8. Save All Records\n");
        printf("9. Exit\n");
        printf("\nEnter Your Choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                
                courseMenu();
                syncRecentActivity();
                break;

            case 2:
                
                studentMenu();
                syncRecentActivity();
                break;

            case 3:
                
                courseRegistrationMenu();
                syncRecentActivity();
                break;

            case 4:
                waitingListMenu();
                break;

            case 5:
                reportsMenu();
                break;

            case 6:
                
                undoLastOperation();
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;

            case 7:
               
                viewActivityHistory();
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;

            case 8:
                printf("\nAll records saved successfully!\n");
                saveCourses();
                saveStudents();
                saveCounter();
                saveRegistrations();
                saveWaitingLists();
                saveHistory();
                printf("\nPress Enter to continue...");
                getchar(); getchar();
                break;

            case 9:
                printf("\nExiting...\n");
                saveCourses();
                saveStudents();
                saveCounter();
                saveRegistrations();
                saveWaitingLists();
                saveHistory();
                freeCourseList();
                freeStudentList();
                freeRegistrationList();
                exit(0);

            default:
                printf("\nInvalid choice! Press Enter to try again...");
                getchar(); getchar();
        }
    }

    return 0;
}