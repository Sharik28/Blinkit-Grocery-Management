#include "main.h"

// ─────────────────────────────────────────────
//  File names
// ─────────────────────────────────────────────
#define FILE_CUSTOMERS   "customers.dat"
#define FILE_RIDERS      "riders.dat"
#define FILE_DARKSTORES  "darkstores.dat"
#define FILE_DISTANCE    "distance.dat"
#define FILE_COUNTERS    "counters.dat"

// ─────────────────────────────────────────────
//  Helpers: flatten order tree → array, rebuild
// ─────────────────────────────────────────────

// Count nodes in an order tree
static int countOrders(OrderNode *root) {
    if (!root) return 0;
    return 1 + countOrders(root->left) + countOrders(root->right);
}

// Flatten order tree into array (inorder)
static void flattenOrders(OrderNode *root, Order *arr, int *idx) {
    if (!root) return;
    flattenOrders(root->left,  arr, idx);
    arr[(*idx)++] = root->data;
    flattenOrders(root->right, arr, idx);
}

// Write one order tree to file
static void writeOrderTree(FILE *f, OrderNode *root) {
    int count = countOrders(root);
    fwrite(&count, sizeof(int), 1, f);
    if (count == 0) return;
    Order *arr = malloc(count * sizeof(Order));
    int idx = 0;
    flattenOrders(root, arr, &idx);
    fwrite(arr, sizeof(Order), count, f);
    free(arr);
}

// Read one order tree from file and rebuild AVL
static OrderNode* readOrderTree(FILE *f) {
    int count;
    fread(&count, sizeof(int), 1, f);
    if (count == 0) return NULL;
    Order *arr = malloc(count * sizeof(Order));
    fread(arr, sizeof(Order), count, f);
    OrderNode *root = NULL;
    for (int i = 0; i < count; i++)
        root = insertOrder(root, arr[i]);
    free(arr);
    return root;
}

// ─────────────────────────────────────────────
//  Helpers: flatten inventory tree → array
// ─────────────────────────────────────────────
static int countInventory(InventoryNode *root) {
    if (!root) return 0;
    return 1 + countInventory(root->left) + countInventory(root->right);
}

static void flattenInventory(InventoryNode *root, InventoryItem *arr, int *idx) {
    if (!root) return;
    flattenInventory(root->left,  arr, idx);
    arr[(*idx)++] = root->data;
    flattenInventory(root->right, arr, idx);
}

static void writeInventoryTree(FILE *f, InventoryNode *root) {
    int count = countInventory(root);
    fwrite(&count, sizeof(int), 1, f);
    if (count == 0) return;
    InventoryItem *arr = malloc(count * sizeof(InventoryItem));
    int idx = 0;
    flattenInventory(root, arr, &idx);
    fwrite(arr, sizeof(InventoryItem), count, f);
    free(arr);
}

static InventoryNode* readInventoryTree(FILE *f) {
    int count;
    fread(&count, sizeof(int), 1, f);
    if (count == 0) return NULL;
    InventoryItem *arr = malloc(count * sizeof(InventoryItem));
    fread(arr, sizeof(InventoryItem), count, f);
    InventoryNode *root = NULL;
    for (int i = 0; i < count; i++)
        root = insertInventory(root, arr[i]);
    free(arr);
    return root;
}

// ─────────────────────────────────────────────
//  SAVE ALL
// ─────────────────────────────────────────────

// ── Save distance table ──
static void saveDistance(void) {
    FILE *f = fopen(FILE_DISTANCE, "wb");
    if (!f) { printf("Warning: could not save distance table.\n"); return; }
    fwrite(&distTable, sizeof(DistanceTable), 1, f);
    fclose(f);
}

// ── Save counters (next IDs) ──
static void saveCounters(void) {
    FILE *f = fopen(FILE_COUNTERS, "wb");
    if (!f) { printf("Warning: could not save counters.\n"); return; }
    fwrite(&nextCustomerID,  sizeof(int), 1, f);
    fwrite(&nextRiderID,     sizeof(int), 1, f);
    fwrite(&nextDarkStoreID, sizeof(int), 1, f);
    fwrite(&nextOrderID,     sizeof(int), 1, f);
    fclose(f);
}

// ── Save customers ──
// For each customer: save flat Customer struct (without pointer fields),
// then write pending and completed order trees separately
typedef struct {
    int    blinkitID;
    char   name[MAX_NAME_LEN];
    char   aadhaar[16];
    char   address[MAX_ADDR_LEN];
    int    pincode;
    char   phone[MAX_PHONE_LEN];
    double accountBalance;
    double totalExpenses;
} CustomerFlat;  // Customer without pointer fields

static int countCustomers(CustomerAVL *root) {
    if (!root) return 0;
    return 1 + countCustomers(root->left) + countCustomers(root->right);
}

static void saveCustomersHelper(CustomerAVL *root, FILE *f) {
    if (!root) return;
    saveCustomersHelper(root->left, f);

    // Write flat customer data
    CustomerFlat cf;
    cf.blinkitID      = root->data.blinkitID;
    strncpy(cf.name,    root->data.name,    MAX_NAME_LEN);
    strncpy(cf.aadhaar, root->data.aadhaar, 16);
    strncpy(cf.address, root->data.address, MAX_ADDR_LEN);
    cf.pincode         = root->data.pincode;
    strncpy(cf.phone,   root->data.phone,   MAX_PHONE_LEN);
    cf.accountBalance  = root->data.accountBalance;
    cf.totalExpenses   = root->data.totalExpenses;
    fwrite(&cf, sizeof(CustomerFlat), 1, f);

    // Write order trees
    writeOrderTree(f, root->data.pendingOrders);
    writeOrderTree(f, root->data.completedOrders);

    saveCustomersHelper(root->right, f);
}

static void saveCustomers(void) {
    FILE *f = fopen(FILE_CUSTOMERS, "wb");
    if (!f) { printf("Warning: could not save customers.\n"); return; }
    int count = countCustomers(customerDB);
    fwrite(&count, sizeof(int), 1, f);
    saveCustomersHelper(customerDB, f);
    fclose(f);
}

// ── Save riders ──
typedef struct {
    int    riderID;
    char   name[MAX_NAME_LEN];
    char   phone[MAX_PHONE_LEN];
    int    pincode;
    int    darkStoreID;
    double monthlyIncome[12];
    int    ordersLastMonth;
    int    isAvailable;
} RiderFlat;

static int countRiders(RiderAVL *root) {
    if (!root) return 0;
    return 1 + countRiders(root->left) + countRiders(root->right);
}

static void saveRidersHelper(RiderAVL *root, FILE *f) {
    if (!root) return;
    saveRidersHelper(root->left, f);

    RiderFlat rf;
    rf.riderID       = root->data.riderID;
    strncpy(rf.name,  root->data.name,  MAX_NAME_LEN);
    strncpy(rf.phone, root->data.phone, MAX_PHONE_LEN);
    rf.pincode        = root->data.pincode;
    rf.darkStoreID    = root->data.darkStoreID;
    memcpy(rf.monthlyIncome, root->data.monthlyIncome, sizeof(rf.monthlyIncome));
    rf.ordersLastMonth = root->data.ordersLastMonth;
    rf.isAvailable     = root->data.isAvailable;
    fwrite(&rf, sizeof(RiderFlat), 1, f);

    writeOrderTree(f, root->data.pendingOrders);
    writeOrderTree(f, root->data.completedOrders);

    saveRidersHelper(root->right, f);
}

static void saveRiders(void) {
    FILE *f = fopen(FILE_RIDERS, "wb");
    if (!f) { printf("Warning: could not save riders.\n"); return; }
    int count = countRiders(riderDB);
    fwrite(&count, sizeof(int), 1, f);
    saveRidersHelper(riderDB, f);
    fclose(f);
}

// ── Save dark stores ──
typedef struct {
    int  darkStoreID;
    int  pincode;
    char location[MAX_ADDR_LEN];
} DarkStoreFlat;

static int countDarkStores(DarkStoreAVL *root) {
    if (!root) return 0;
    return 1 + countDarkStores(root->left) + countDarkStores(root->right);
}

static void saveDarkStoresHelper(DarkStoreAVL *root, FILE *f) {
    if (!root) return;
    saveDarkStoresHelper(root->left, f);

    DarkStoreFlat dsf;
    dsf.darkStoreID = root->data.darkStoreID;
    dsf.pincode     = root->data.pincode;
    strncpy(dsf.location, root->data.location, MAX_ADDR_LEN);
    fwrite(&dsf, sizeof(DarkStoreFlat), 1, f);

    writeInventoryTree(f, root->data.inventory);
    writeOrderTree(f,     root->data.pendingOrders);
    writeOrderTree(f,     root->data.completedOrders);

    saveDarkStoresHelper(root->right, f);
}

static void saveDarkStores(void) {
    FILE *f = fopen(FILE_DARKSTORES, "wb");
    if (!f) { printf("Warning: could not save dark stores.\n"); return; }
    int count = countDarkStores(darkStoreDB);
    fwrite(&count, sizeof(int), 1, f);
    saveDarkStoresHelper(darkStoreDB, f);
    fclose(f);
}

// ── Master save ──
void saveAll(void) {
    saveDistance();
    saveCounters();
    saveCustomers();
    saveRiders();
    saveDarkStores();
    printf("All data saved successfully.\n");
}

// ─────────────────────────────────────────────
//  LOAD ALL
// ─────────────────────────────────────────────

static int loadDistance(void) {
    FILE *f = fopen(FILE_DISTANCE, "rb");
    if (!f) return 0;
    fread(&distTable, sizeof(DistanceTable), 1, f);
    fclose(f);
    return 1;
}

static int loadCounters(void) {
    FILE *f = fopen(FILE_COUNTERS, "rb");
    if (!f) return 0;
    fread(&nextCustomerID,  sizeof(int), 1, f);
    fread(&nextRiderID,     sizeof(int), 1, f);
    fread(&nextDarkStoreID, sizeof(int), 1, f);
    fread(&nextOrderID,     sizeof(int), 1, f);
    fclose(f);
    return 1;
}

static int loadCustomers(void) {
    FILE *f = fopen(FILE_CUSTOMERS, "rb");
    if (!f) return 0;
    int count;
    fread(&count, sizeof(int), 1, f);
    for (int i = 0; i < count; i++) {
        CustomerFlat cf;
        fread(&cf, sizeof(CustomerFlat), 1, f);

        Customer c;
        memset(&c, 0, sizeof(c));
        c.blinkitID      = cf.blinkitID;
        strncpy(c.name,    cf.name,    MAX_NAME_LEN);
        strncpy(c.aadhaar, cf.aadhaar, 16);
        strncpy(c.address, cf.address, MAX_ADDR_LEN);
        c.pincode         = cf.pincode;
        strncpy(c.phone,   cf.phone,   MAX_PHONE_LEN);
        c.accountBalance  = cf.accountBalance;
        c.totalExpenses   = cf.totalExpenses;

        c.pendingOrders   = readOrderTree(f);
        c.completedOrders = readOrderTree(f);

        customerDB = insertCustomer(customerDB, c);
    }
    fclose(f);
    return 1;
}

static int loadRiders(void) {
    FILE *f = fopen(FILE_RIDERS, "rb");
    if (!f) return 0;
    int count;
    fread(&count, sizeof(int), 1, f);
    for (int i = 0; i < count; i++) {
        RiderFlat rf;
        fread(&rf, sizeof(RiderFlat), 1, f);

        Rider r;
        memset(&r, 0, sizeof(r));
        r.riderID        = rf.riderID;
        strncpy(r.name,   rf.name,  MAX_NAME_LEN);
        strncpy(r.phone,  rf.phone, MAX_PHONE_LEN);
        r.pincode         = rf.pincode;
        r.darkStoreID     = rf.darkStoreID;
        memcpy(r.monthlyIncome, rf.monthlyIncome, sizeof(r.monthlyIncome));
        r.ordersLastMonth = rf.ordersLastMonth;
        r.isAvailable     = rf.isAvailable;

        r.pendingOrders   = readOrderTree(f);
        r.completedOrders = readOrderTree(f);

        riderDB = insertRider(riderDB, r);
    }
    fclose(f);
    return 1;
}

static int loadDarkStores(void) {
    FILE *f = fopen(FILE_DARKSTORES, "rb");
    if (!f) return 0;
    int count;
    fread(&count, sizeof(int), 1, f);
    for (int i = 0; i < count; i++) {
        DarkStoreFlat dsf;
        fread(&dsf, sizeof(DarkStoreFlat), 1, f);

        DarkStore ds;
        memset(&ds, 0, sizeof(ds));
        ds.darkStoreID = dsf.darkStoreID;
        ds.pincode     = dsf.pincode;
        strncpy(ds.location, dsf.location, MAX_ADDR_LEN);

        ds.inventory       = readInventoryTree(f);
        ds.pendingOrders   = readOrderTree(f);
        ds.completedOrders = readOrderTree(f);

        darkStoreDB = insertDarkStore(darkStoreDB, ds);
    }
    fclose(f);
    return 1;
}

// ── Master load ──
int loadAll(void) {
    // If any file missing → fresh start
    FILE *test = fopen(FILE_COUNTERS, "rb");
    if (!test) return 0;
    fclose(test);

    loadDistance();
    loadCounters();
    loadCustomers();
    loadRiders();
    loadDarkStores();
    return 1;
}
