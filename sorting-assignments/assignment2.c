#include <stdio.h>

void selectionSortDescending(float salaries[], int n) {
    for (int i = 0; i < n - 1; i++) {
        int max_idx = i;
        for (int j = i + 1; j < n; j++) {
            if (salaries[j] > salaries[max_idx]) {
                max_idx = j;
            }
        }
        float temp = salaries[max_idx];
        salaries[max_idx] = salaries[i];
        salaries[i] = temp;
    }
}

int main() {
    float salaries[] = {45000.50, 82000.00, 38500.75, 95000.00, 61000.25};
    int n = sizeof(salaries) / sizeof(salaries[0]);

    selectionSortDescending(salaries, n);

    printf("Employee Salaries (Highest to Lowest):\n");
    for (int i = 0; i < n; i++) printf("%.2f ", salaries[i]);
    return 0;
}