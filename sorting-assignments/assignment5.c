#include <stdio.h>

void swap(float* a, float* b) {
    float t = *a;
    *a = *b;
    *b = t;
}

int partition(float prices[], int low, int high) {
    float pivot = prices[high];
    int i = (low - 1);

    for (int j = low; j <= high - 1; j++) {
        if (prices[j] < pivot) {
            i++;
            swap(&prices[i], &prices[j]);
        }
    }
    swap(&prices[i + 1], &prices[high]);
    return (i + 1);
}

void quickSort(float prices[], int low, int high) {
    if (low < high) {
        int pi = partition(prices, low, high);
        quickSort(prices, low, pi - 1);
        quickSort(prices, pi + 1, high);
    }
}

int main() {
    float prices[] = {299.99, 49.50, 1200.00, 15.75, 540.00};
    int n = sizeof(prices) / sizeof(prices[0]);

    quickSort(prices, 0, n - 1);

    printf("Inventory Prices (Ascending): ");
    for (int i = 0; i < n; i++) printf("%.2f ", prices[i]);
    return 0;
}