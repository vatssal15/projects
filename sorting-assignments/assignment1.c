#include <stdio.h>

void bubbleSortDescending(int marks[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (marks[j] < marks[j + 1]) {
                int temp = marks[j];
                marks[j] = marks[j + 1];
                marks[j + 1] = temp;
            }
        }
    }
}

int main() {
    int marks[] = {78, 92, 65, 88, 95, 70};
    int n = sizeof(marks) / sizeof(marks[0]);

    bubbleSortDescending(marks, n);

    printf("Student Marks (Descending): ");
    for (int i = 0; i < n; i++) printf("%d ", marks[i]);
    return 0;
}