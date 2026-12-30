#include <stdio.h>

void countingSort(int marks[], int n) {
    int count[101] = {0};
    int output[n];

    for (int i = 0; i < n; i++) count[marks[i]]++;
    for (int i = 1; i <= 100; i++) count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; i--) {
        output[count[marks[i]] - 1] = marks[i];
        count[marks[i]]--;
    }

    for (int i = 0; i < n; i++) marks[i] = output[i];
}

int main() {
    int marks[] = {85, 42, 99, 100, 0, 76, 85, 63};
    int n = sizeof(marks) / sizeof(marks[0]);

    countingSort(marks, n);

    printf("Sorted Exam Marks (0-100): ");
    for (int i = 0; i < n; i++) printf("%d ", marks[i]);
    return 0;
}