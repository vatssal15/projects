#include <stdio.h>

void bucketSort(float ratings[], int n) {
    float buckets[10][n];
    int bucketCount[10] = {0};

    for (int i = 0; i < n; i++) {
        int idx = ratings[i] * 10;
        if (idx >= 10) idx = 9;
        buckets[idx][bucketCount[idx]++] = ratings[i];
    }

    int k = 0;
    for (int i = 0; i < 10; i++) {
        for (int j = 1; j < bucketCount[i]; j++) {
            float key = buckets[i][j];
            int m = j - 1;
            while (m >= 0 && buckets[i][m] > key) {
                buckets[i][m + 1] = buckets[i][m];
                m--;
            }
            buckets[i][m + 1] = key;
        }
        for (int j = 0; j < bucketCount[i]; j++) {
            ratings[k++] = buckets[i][j];
        }
    }
}

int main() {
    float ratings[] = {0.89, 0.45, 0.96, 0.12, 0.78, 0.42, 0.91};
    int n = sizeof(ratings) / sizeof(ratings[0]);

    bucketSort(ratings, n);

    printf("Sorted Normalized Product Ratings: ");
    for (int i = 0; i < n; i++) printf("%.2f ", ratings[i]);
    return 0;
}