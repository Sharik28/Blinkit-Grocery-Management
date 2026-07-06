#include "main.h"

RiderAVL *riderDB    = NULL;
int       nextRiderID = 2001;

// ─── Utility ────────────────────────────────
static int heightR(RiderAVL *n) { return n ? n->height : 0; }
static int maxR(int a, int b)   { return a > b ? a : b; }

static void updateHeightR(RiderAVL *n) {
    if (n) n->height = 1 + maxR(heightR(n->left), heightR(n->right));
}
static int balanceFactorR(RiderAVL *n) {
    return n ? heightR(n->left) - heightR(n->right) : 0;
}

static RiderAVL* newRiderNode(Rider r) {
    RiderAVL *n = malloc(sizeof(RiderAVL));
    n->data   = r;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}
static RiderAVL* rotateRightR(RiderAVL *y) {
    RiderAVL *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    updateHeightR(y); updateHeightR(x);
    return x;
}
static RiderAVL* rotateLeftR(RiderAVL *x) {
    RiderAVL *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    updateHeightR(x); updateHeightR(y);
    return y;
}
static RiderAVL* balanceR(RiderAVL *n) {
    updateHeightR(n);
    int bf = balanceFactorR(n);
    if (bf > 1) {
        if (balanceFactorR(n->left) < 0) n->left = rotateLeftR(n->left);
        return rotateRightR(n);
    }
    if (bf < -1) {
        if (balanceFactorR(n->right) > 0) n->right = rotateRightR(n->right);
        return rotateLeftR(n);
    }
    return n;
}

// ─── Insert (keyed by riderID) ──────────────
RiderAVL* insertRider(RiderAVL *root, Rider r) {
    if (!root) return newRiderNode(r);
    if (r.riderID < root->data.riderID)
        root->left  = insertRider(root->left,  r);
    else if (r.riderID > root->data.riderID)
        root->right = insertRider(root->right, r);
    else
        root->data = r;
    return balanceR(root);
}

static RiderAVL* minNodeR(RiderAVL *n) {
    while (n->left) n = n->left;
    return n;
}

RiderAVL* deleteRider(RiderAVL *root, int riderID) {
    if (!root) return NULL;
    if (riderID < root->data.riderID)
        root->left  = deleteRider(root->left,  riderID);
    else if (riderID > root->data.riderID)
        root->right = deleteRider(root->right, riderID);
    else {
        if (!root->left || !root->right) {
            RiderAVL *tmp = root->left ? root->left : root->right;
            free(root); return tmp;
        }
        RiderAVL *succ = minNodeR(root->right);
        root->data  = succ->data;
        root->right = deleteRider(root->right, succ->data.riderID);
    }
    return balanceR(root);
}

RiderAVL* searchRider(RiderAVL *root, int riderID) {
    if (!root || root->data.riderID == riderID) return root;
    if (riderID < root->data.riderID) return searchRider(root->left,  riderID);
    return searchRider(root->right, riderID);
}

// ─── Earnings helpers ───────────────────────
double riderEarningLast3Months(Rider *r) {
    double sum = 0;
    for (int i = 9; i < 12; i++) sum += r->monthlyIncome[i];
    return sum;
}

// ─── Find available rider for a dark store ──
// Returns riderID or -1. Also checks adjacent stores.
int findAvailableRider(int darkStoreID, int customerPin) {
    // First pass: same dark store
    RiderAVL *stack[1000];
    int top = 0, bestRider = -1, bestDist = INF_DIST;
    RiderAVL *cur = riderDB;
    while (cur || top > 0) {
        while (cur) { stack[top++] = cur; cur = cur->left; }
        cur = stack[--top];
        if (cur->data.isAvailable && cur->data.darkStoreID == darkStoreID) {
            return cur->data.riderID; // first available
        }
        cur = cur->right;
    }

    // Second pass: nearest available rider from any store
    top = 0; cur = riderDB;
    while (cur || top > 0) {
        while (cur) { stack[top++] = cur; cur = cur->left; }
        cur = stack[--top];
        if (cur->data.isAvailable) {
            DarkStoreAVL *ds = searchDarkStore(darkStoreDB, cur->data.darkStoreID);
            if (ds) {
                int d = getDistance(customerPin, ds->data.pincode);
                if (d < bestDist) { bestDist = d; bestRider = cur->data.riderID; }
            }
        }
        cur = cur->right;
    }
    return bestRider;
}

// ─── Display helpers ────────────────────────
static void printRider(Rider *r) {
    printf("  RiderID  : %d\n", r->riderID);
    printf("  Name     : %s\n", r->name);
    printf("  Phone    : %s\n", r->phone);
    printf("  Pincode  : %d\n", r->pincode);
    printf("  DarkStore: %d\n", r->darkStoreID);
    printf("  Available: %s\n", r->isAvailable ? "Yes" : "No");
    printf("  Earning (last 3 months): %.2f\n", riderEarningLast3Months(r));
    printf("  Orders (last 1 month)  : %d\n",   r->ordersLastMonth);
    printf("  Monthly Incomes: ");
    for (int i = 0; i < 12; i++) printf("%.0f ", r->monthlyIncome[i]);
    printf("\n  ---\n");
}

// Flatten riders into array for sorting
static RiderAVL **rSortArr;
static int rSortCount;

static void collectR(RiderAVL *root) {
    if (!root) return;
    collectR(root->left);
    static RiderAVL *buf[10000];
    if (rSortCount == 0) rSortArr = buf;
    rSortArr[rSortCount++] = root;
    collectR(root->right);
}
static void buildRiderArray(void) {
    static RiderAVL *buf[10000];
    rSortArr  = buf;
    rSortCount = 0;
    collectR(riderDB);
}

static int cmpRider3MonDesc(const void *a, const void *b) {
    double ea = riderEarningLast3Months(&(*(RiderAVL **)a)->data);
    double eb = riderEarningLast3Months(&(*(RiderAVL **)b)->data);
    return (ea < eb) - (ea > eb);
}
static int cmpRiderOrders1MonDesc(const void *a, const void *b) {
    return (*(RiderAVL **)b)->data.ordersLastMonth
         - (*(RiderAVL **)a)->data.ordersLastMonth;
}
static int cmpRiderPinEarning(const void *a, const void *b) {
    int pa = (*(RiderAVL **)a)->data.pincode;
    int pb = (*(RiderAVL **)b)->data.pincode;
    if (pa != pb) return pa - pb;
    double ea = riderEarningLast3Months(&(*(RiderAVL **)a)->data);
    double eb = riderEarningLast3Months(&(*(RiderAVL **)b)->data);
    return (ea < eb) - (ea > eb);
}

void displayRiderByEarning3Months(RiderAVL *root) {
    (void)root;
    buildRiderArray();
    qsort(rSortArr, rSortCount, sizeof(RiderAVL *), cmpRider3MonDesc);
    printf("\n=== Riders by Descending Earning (Last 3 Months) ===\n");
    for (int i = 0; i < rSortCount; i++) printRider(&rSortArr[i]->data);
}

void displayRiderByOrders1Month(RiderAVL *root) {
    (void)root;
    buildRiderArray();
    qsort(rSortArr, rSortCount, sizeof(RiderAVL *), cmpRiderOrders1MonDesc);
    printf("\n=== Riders by Descending Orders (Last 1 Month) ===\n");
    for (int i = 0; i < rSortCount; i++) printRider(&rSortArr[i]->data);
}

void displayRiderByPincodeEarning(RiderAVL *root) {
    (void)root;
    buildRiderArray();
    qsort(rSortArr, rSortCount, sizeof(RiderAVL *), cmpRiderPinEarning);
    printf("\n=== Riders by Pincode then Descending Earning ===\n");
    for (int i = 0; i < rSortCount; i++) printRider(&rSortArr[i]->data);
}

// ─── Find closest dark store to a pincode ───
int closestDarkStoreTo(int pin) {
    int bestID = -1, bestDist = INF_DIST;
    DarkStoreAVL *stack[1000];
    int top = 0;
    DarkStoreAVL *cur = darkStoreDB;
    while (cur || top > 0) {
        while (cur) { stack[top++] = cur; cur = cur->left; }
        cur = stack[--top];
        int d = getDistance(pin, cur->data.pincode);
        if (d < bestDist) { bestDist = d; bestID = cur->data.darkStoreID; }
        cur = cur->right;
    }
    return bestID;
}

// ─── Menu wrappers ──────────────────────────
void registerRider(void) {
    Rider r;
    memset(&r, 0, sizeof(r));
    r.riderID     = nextRiderID++;
    r.isAvailable = 1;

    printf("=== Register Rider (ID: %d) ===\n", r.riderID);
    printf("Name: "); fgets(r.name, MAX_NAME_LEN, stdin); r.name[strcspn(r.name,"\n")] = 0;
    printf("Phone: "); fgets(r.phone, MAX_PHONE_LEN, stdin); r.phone[strcspn(r.phone,"\n")] = 0;
    printf("Residence Pincode: "); scanf("%d", &r.pincode); getchar();
    addPincode(r.pincode);

    r.darkStoreID = closestDarkStoreTo(r.pincode);
    if (r.darkStoreID == -1)
        printf("Warning: No dark store found. Rider assigned to no store.\n");
    else
        printf("Assigned to Dark Store ID: %d\n", r.darkStoreID);

    riderDB = insertRider(riderDB, r);
    printf("Rider registered with ID = %d\n", r.riderID);
}

void deleteRiderMenu(void) {
    int id;
    printf("Enter RiderID to delete: "); scanf("%d", &id); getchar();
    if (!searchRider(riderDB, id)) { printf("Not found.\n"); return; }
    riderDB = deleteRider(riderDB, id);
    printf("Rider %d deleted.\n", id);
}

void displayRiderMenu(void) {
    printf("Display: 1.By Earning(3mo)  2.By Orders(1mo)  3.By Pincode+Earning\nChoice: ");
    int ch; scanf("%d", &ch); getchar();
    if      (ch == 1) displayRiderByEarning3Months(riderDB);
    else if (ch == 2) displayRiderByOrders1Month(riderDB);
    else if (ch == 3) displayRiderByPincodeEarning(riderDB);
}
