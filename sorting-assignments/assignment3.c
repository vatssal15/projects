#include <stdio.h>

void insertionSortDynamic(float prices[], int count) {
    for (int i = 1; i < count; i++) {
        float key = prices[i];
        int j = i - 1;
        while (j >= 0 && prices[j] > key) {
            prices[j + 1] = prices[j];
            j--;
        }
        prices[j + 1] = key;
    }
}

int main() {
    int n;
    printf("Enter number of products: ");
    scanf("%d", &n);

    float prices[n];
    for (int i = 0; i < n; i++) {
        printf("Enter price for product %d: ", i + 1);
        scanf("%f", &prices[i]);
        insertionSortDynamic(prices, i + 1);
    }

    printf("Sorted Product Prices: ");
    for (int i = 0; i < n; i++) printf("%.2f ", prices[i]);
    return 0;
}