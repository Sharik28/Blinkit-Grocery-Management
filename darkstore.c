#include "main.h"

DarkStoreAVL *darkStoreDB    = NULL;
int           nextDarkStoreID = 1;

// ─── Utility ────────────────────────────────
static int heightD(DarkStoreAVL *n) { return n ? n->height : 0; }
static int maxD(int a, int b)       { return a > b ? a : b; }

static void updateHeightD(DarkStoreAVL *n) {
    if (n) n->height = 1 + maxD(heightD(n->left), heightD(n->right));
}
static int balanceFactorD(DarkStoreAVL *n) {
    return n ? heightD(n->left) - heightD(n->right) : 0;
}

static DarkStoreAVL* newDSNode(DarkStore ds) {
    DarkStoreAVL *n = malloc(sizeof(DarkStoreAVL));
    n->data   = ds;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}

static DarkStoreAVL* rotateRightD(DarkStoreAVL *y) {
    DarkStoreAVL *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    updateHeightD(y); updateHeightD(x);
    return x;
}
static DarkStoreAVL* rotateLeftD(DarkStoreAVL *x) {
    DarkStoreAVL *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    updateHeightD(x); updateHeightD(y);
    return y;
}
static DarkStoreAVL* balanceD(DarkStoreAVL *n) {
    updateHeightD(n);
    int bf = balanceFactorD(n);
    if (bf > 1) {
        if (balanceFactorD(n->left) < 0) n->left = rotateLeftD(n->left);
        return rotateRightD(n);
    }
    if (bf < -1) {
        if (balanceFactorD(n->right) > 0) n->right = rotateRightD(n->right);
        return rotateLeftD(n);
    }
    return n;
}

// ─── Insert (keyed by darkStoreID) ──────────
DarkStoreAVL* insertDarkStore(DarkStoreAVL *root, DarkStore ds) {
    if (!root) return newDSNode(ds);
    if (ds.darkStoreID < root->data.darkStoreID)
        root->left  = insertDarkStore(root->left,  ds);
    else if (ds.darkStoreID > root->data.darkStoreID)
        root->right = insertDarkStore(root->right, ds);
    else
        root->data = ds;
    return balanceD(root);
}

static DarkStoreAVL* minNodeD(DarkStoreAVL *n) {
    while (n->left) n = n->left;
    return n;
}

DarkStoreAVL* deleteDarkStore(DarkStoreAVL *root, int dsID) {
    if (!root) return NULL;
    if (dsID < root->data.darkStoreID)
        root->left  = deleteDarkStore(root->left,  dsID);
    else if (dsID > root->data.darkStoreID)
        root->right = deleteDarkStore(root->right, dsID);
    else {
        if (!root->left || !root->right) {
            DarkStoreAVL *tmp = root->left ? root->left : root->right;
            free(root); return tmp;
        }
        DarkStoreAVL *succ = minNodeD(root->right);
        root->data  = succ->data;
        root->right = deleteDarkStore(root->right, succ->data.darkStoreID);
    }
    return balanceD(root);
}

DarkStoreAVL* searchDarkStore(DarkStoreAVL *root, int dsID) {
    if (!root || root->data.darkStoreID == dsID) return root;
    if (dsID < root->data.darkStoreID) return searchDarkStore(root->left,  dsID);
    return searchDarkStore(root->right, dsID);
}

// ─── Search by Pincode ──────────────────────
DarkStoreAVL* searchDarkStoreByPin(DarkStoreAVL *root, int pincode) {
    if (!root) return NULL;
    if (root->data.pincode == pincode) return root;
    DarkStoreAVL *l = searchDarkStoreByPin(root->left,  pincode);
    if (l) return l;
    return searchDarkStoreByPin(root->right, pincode);
}

// ─── Find closest dark store that has an item ─
// Returns darkStoreID or -1
int findNearestDarkStore(int customerPin, int itemID, int qty) {
    // Collect all dark stores into array
    // We do a simple linear scan via inorder
    // best approach: flatten then sort by distance
    int bestID   = -1;
    int bestDist = INF_DIST;

    // recursive helper via function pointer approach isn't clean in C
    // so we use a simple iterative collect
    // We'll use a stack-based inorder
    DarkStoreAVL *stack[1000];
    int top = 0;
    DarkStoreAVL *cur = darkStoreDB;
    while (cur || top > 0) {
        while (cur) { stack[top++] = cur; cur = cur->left; }
        cur = stack[--top];
        DarkStore *ds = &cur->data;
        InventoryNode *item = searchInventory(ds->inventory, itemID);
        if (item && item->data.quantity >= qty) {
            int d = getDistance(customerPin, ds->pincode);
            if (d < bestDist) { bestDist = d; bestID = ds->darkStoreID; }
        }
        cur = cur->right;
    }
    return bestID;
}

// ─── Display ────────────────────────────────
void displayDarkStores(DarkStoreAVL *root) {
    if (!root) return;
    displayDarkStores(root->left);
    DarkStore *ds = &root->data;
    printf("  DarkStoreID: %d | Pincode: %d | %s\n",
           ds->darkStoreID, ds->pincode, ds->location);
    printf("  Inventory:\n");
    inorderInventory(ds->inventory);
    printf("  Pending Orders:\n");
    inorderOrders(ds->pendingOrders);
    printf("  ---\n");
    displayDarkStores(root->right);
}

// ─── Menu wrappers ──────────────────────────
void addDarkStoreMenu(void) {
    DarkStore ds;
    memset(&ds, 0, sizeof(ds));
    ds.darkStoreID = nextDarkStoreID++;
    printf("=== Add Dark Store (ID: %d) ===\n", ds.darkStoreID);
    printf("Location: "); fgets(ds.location, MAX_ADDR_LEN, stdin); ds.location[strcspn(ds.location,"\n")] = 0;
    printf("Pincode: "); scanf("%d", &ds.pincode); getchar();
    addPincode(ds.pincode);
    ds.inventory      = NULL;
    ds.pendingOrders  = NULL;
    ds.completedOrders= NULL;
    darkStoreDB = insertDarkStore(darkStoreDB, ds);
    printf("Dark store added with ID = %d\n", ds.darkStoreID);
}

void addInventoryItem(void) {
    int dsID;
    printf("Dark Store ID: "); scanf("%d", &dsID); getchar();
    DarkStoreAVL *node = searchDarkStore(darkStoreDB, dsID);
    if (!node) { printf("Dark store not found.\n"); return; }

    InventoryItem item;
    printf("Item ID: ");    scanf("%d",  &item.itemID);    getchar();
    printf("Item Name: ");  fgets(item.itemName, MAX_ITEM_NAME, stdin); item.itemName[strcspn(item.itemName,"\n")] = 0;
    printf("Quantity: ");   scanf("%d",  &item.quantity);  getchar();
    printf("Price/Unit: "); scanf("%lf", &item.pricePerUnit); getchar();

    node->data.inventory = insertInventory(node->data.inventory, item);
    // Re-insert the node so AVL stays consistent (data updated in-place here)
    printf("Item added to dark store %d.\n", dsID);
}
