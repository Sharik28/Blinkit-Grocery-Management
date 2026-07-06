#include "main.h"

DistanceTable distTable;

void initDistanceTable(void) {
    distTable.count = 0;
    for (int i = 0; i < MAX_PINCODES; i++)
        for (int j = 0; j < MAX_PINCODES; j++)
            distTable.dist[i][j] = (i == j) ? 0 : INF_DIST;
}

// Returns index of pincode, or -1 if not found
int getPincodeIndex(int pin) {
    for (int i = 0; i < distTable.count; i++)
        if (distTable.pincodes[i] == pin) return i;
    return -1;
}

void addPincode(int pin) {
    if (getPincodeIndex(pin) != -1) return; // already exists
    if (distTable.count >= MAX_PINCODES) {
        printf("Distance table full!\n");
        return;
    }
    int idx = distTable.count++;
    distTable.pincodes[idx] = pin;
    // distance to itself is 0, to all others INF
    for (int j = 0; j < MAX_PINCODES; j++) {
        distTable.dist[idx][j] = INF_DIST;
        distTable.dist[j][idx] = INF_DIST;
    }
    distTable.dist[idx][idx] = 0;
}

void setDistance(int pin1, int pin2, int d) {
    addPincode(pin1);
    addPincode(pin2);
    int i = getPincodeIndex(pin1);
    int j = getPincodeIndex(pin2);
    distTable.dist[i][j] = d;
    distTable.dist[j][i] = d;
}

int getDistance(int pin1, int pin2) {
    int i = getPincodeIndex(pin1);
    int j = getPincodeIndex(pin2);
    if (i == -1 || j == -1) return INF_DIST;
    return distTable.dist[i][j];
}

void displayDistanceTable(void) {
    printf("\n--- Distance Table (%d pincodes) ---\n", distTable.count);
    printf("%-10s", "PIN");
    for (int i = 0; i < distTable.count; i++)
        printf("%-10d", distTable.pincodes[i]);
    printf("\n");
    for (int i = 0; i < distTable.count; i++) {
        printf("%-10d", distTable.pincodes[i]);
        for (int j = 0; j < distTable.count; j++) {
            int d = distTable.dist[i][j];
            if (d == INF_DIST) printf("%-10s", "INF");
            else printf("%-10d", d);
        }
        printf("\n");
    }
}
