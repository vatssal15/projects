#include <stdio.h>

void shellSort(int qty[], int n) {
    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; i++) {
            int temp = qty[i];
            int j;
            for (j = i; j >= gap && qty[j - gap] > temp; j -= gap) {
                qty[j] = qty[j - gap];
            }
            qty[j] = temp;
        }
    }
}

int main() {
    int quantities[] = {150, 45, 320, 12, 85, 210};
    int n = sizeof(quantities) / sizeof(quantities[0]);

    shellSort(quantities, n);

    printf("Warehouse Product Quantities: ");
    for (int i = 0; i < n; i++) printf("%d ", quantities[i]);
    return 0;
}