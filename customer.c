#include "main.h"

CustomerAVL *customerDB   = NULL;
int          nextCustomerID = 1001;

// ─── Utility ────────────────────────────────
static int heightC(CustomerAVL *n) { return n ? n->height : 0; }
static int maxC(int a, int b)      { return a > b ? a : b; }

static void updateHeightC(CustomerAVL *n) {
    if (n) n->height = 1 + maxC(heightC(n->left), heightC(n->right));
}
static int balanceFactorC(CustomerAVL *n) {
    return n ? heightC(n->left) - heightC(n->right) : 0;
}

static CustomerAVL* newCustomerNode(Customer c) {
    CustomerAVL *n = malloc(sizeof(CustomerAVL));
    n->data   = c;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}

static CustomerAVL* rotateRightC(CustomerAVL *y) {
    CustomerAVL *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    updateHeightC(y); updateHeightC(x);
    return x;
}
static CustomerAVL* rotateLeftC(CustomerAVL *x) {
    CustomerAVL *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    updateHeightC(x); updateHeightC(y);
    return y;
}
static CustomerAVL* balanceC(CustomerAVL *n) {
    updateHeightC(n);
    int bf = balanceFactorC(n);
    if (bf > 1) {
        if (balanceFactorC(n->left) < 0) n->left = rotateLeftC(n->left);
        return rotateRightC(n);
    }
    if (bf < -1) {
        if (balanceFactorC(n->right) > 0) n->right = rotateRightC(n->right);
        return rotateLeftC(n);
    }
    return n;
}

// ─── Insert (keyed by blinkitID) ────────────
CustomerAVL* insertCustomer(CustomerAVL *root, Customer c) {
    if (!root) return newCustomerNode(c);
    if (c.blinkitID < root->data.blinkitID)
        root->left  = insertCustomer(root->left,  c);
    else if (c.blinkitID > root->data.blinkitID)
        root->right = insertCustomer(root->right, c);
    else
        root->data = c;
    return balanceC(root);
}

static CustomerAVL* minNodeC(CustomerAVL *n) {
    while (n->left) n = n->left;
    return n;
}

// ─── Delete ─────────────────────────────────
CustomerAVL* deleteCustomer(CustomerAVL *root, int blinkitID) {
    if (!root) return NULL;
    if (blinkitID < root->data.blinkitID)
        root->left  = deleteCustomer(root->left,  blinkitID);
    else if (blinkitID > root->data.blinkitID)
        root->right = deleteCustomer(root->right, blinkitID);
    else {
        if (!root->left || !root->right) {
            CustomerAVL *tmp = root->left ? root->left : root->right;
            free(root);
            return tmp;
        }
        CustomerAVL *succ = minNodeC(root->right);
        root->data  = succ->data;
        root->right = deleteCustomer(root->right, succ->data.blinkitID);
    }
    return balanceC(root);
}

// ─── Search ─────────────────────────────────
CustomerAVL* searchCustomer(CustomerAVL *root, int blinkitID) {
    if (!root || root->data.blinkitID == blinkitID) return root;
    if (blinkitID < root->data.blinkitID) return searchCustomer(root->left,  blinkitID);
    return searchCustomer(root->right, blinkitID);
}

// ─── Display helpers ────────────────────────
static void printCustomer(Customer *c) {
    printf("  BlinkitID : %d\n",  c->blinkitID);
    printf("  Name      : %s\n",  c->name);
    printf("  Aadhaar   : %s\n",  c->aadhaar);
    printf("  Address   : %s\n",  c->address);
    printf("  Pincode   : %d\n",  c->pincode);
    printf("  Phone     : %s\n",  c->phone);
    printf("  Balance   : %.2f\n",c->accountBalance);
    printf("  Expenses  : %.2f\n",c->totalExpenses);
    printf("  Pending Orders:\n");
    inorderOrders(c->pendingOrders);
    printf("  Completed Orders:\n");
    inorderOrders(c->completedOrders);
    printf("  ---\n");
}

// ── Collect all customers into array for sorting ──
static CustomerAVL **sortArr = NULL;
static int sortCount = 0;

static void collectC(CustomerAVL *root) {
    if (!root) return;
    collectC(root->left);
    sortArr[sortCount++] = root;
    collectC(root->right);
}

static int cmpExpenseDesc(const void *a, const void *b) {
    double ea = (*(CustomerAVL **)a)->data.totalExpenses;
    double eb = (*(CustomerAVL **)b)->data.totalExpenses;
    return (ea < eb) - (ea > eb); // descending
}
static int cmpPincodeAsc(const void *a, const void *b) {
    return (*(CustomerAVL **)a)->data.pincode - (*(CustomerAVL **)b)->data.pincode;
}

static void buildSortArray(CustomerAVL *root) {
    // Count nodes
    sortCount = 0;
    // Allocate generously
    static CustomerAVL *buf[10000];
    sortArr = buf;
    collectC(root);
}

void displayCustomerByExpense(CustomerAVL *root) {
    buildSortArray(root);
    qsort(sortArr, sortCount, sizeof(CustomerAVL *), cmpExpenseDesc);
    printf("\n=== Customers by Descending Expense ===\n");
    for (int i = 0; i < sortCount; i++) printCustomer(&sortArr[i]->data);
}

void displayCustomerByPincode(CustomerAVL *root) {
    buildSortArray(root);
    qsort(sortArr, sortCount, sizeof(CustomerAVL *), cmpPincodeAsc);
    printf("\n=== Customers by Pincode ===\n");
    for (int i = 0; i < sortCount; i++) printCustomer(&sortArr[i]->data);
}

// ─── Range search B1..B2 ────────────────────
void rangeSearchCustomer(CustomerAVL *root, int b1, int b2) {
    if (!root) return;
    if (root->data.blinkitID > b1)
        rangeSearchCustomer(root->left,  b1, b2);
    if (root->data.blinkitID >= b1 && root->data.blinkitID <= b2)
        printCustomer(&root->data);
    if (root->data.blinkitID < b2)
        rangeSearchCustomer(root->right, b1, b2);
}

// ─── Update ─────────────────────────────────
CustomerAVL* updateCustomer(CustomerAVL *root, int blinkitID) {
    CustomerAVL *node = searchCustomer(root, blinkitID);
    if (!node) { printf("Customer %d not found.\n", blinkitID); return root; }
    Customer *c = &node->data;
    printf("Updating customer %d. Leave blank to keep existing value.\n", blinkitID);

    char buf[MAX_ADDR_LEN];
    printf("Name [%s]: ", c->name);
    fgets(buf, sizeof(buf), stdin); buf[strcspn(buf,"\n")] = 0;
    if (strlen(buf)) strncpy(c->name, buf, MAX_NAME_LEN);

    printf("Address [%s]: ", c->address);
    fgets(buf, sizeof(buf), stdin); buf[strcspn(buf,"\n")] = 0;
    if (strlen(buf)) strncpy(c->address, buf, MAX_ADDR_LEN);

    printf("Pincode [%d]: ", c->pincode);
    fgets(buf, sizeof(buf), stdin); buf[strcspn(buf,"\n")] = 0;
    if (strlen(buf)) { addPincode(atoi(buf)); c->pincode = atoi(buf); }

    printf("Phone [%s]: ", c->phone);
    fgets(buf, sizeof(buf), stdin); buf[strcspn(buf,"\n")] = 0;
    if (strlen(buf)) strncpy(c->phone, buf, MAX_PHONE_LEN);

    printf("Account Balance [%.2f]: ", c->accountBalance);
    fgets(buf, sizeof(buf), stdin); buf[strcspn(buf,"\n")] = 0;
    if (strlen(buf)) c->accountBalance = atof(buf);

    printf("Customer updated.\n");
    return root;
}

// ─── Menu wrappers ──────────────────────────
void registerCustomer(void) {
    Customer c;
    memset(&c, 0, sizeof(c));
    c.blinkitID = nextCustomerID++;
    printf("=== Register Customer (ID: %d) ===\n", c.blinkitID);

    printf("Name: "); fgets(c.name, MAX_NAME_LEN, stdin); c.name[strcspn(c.name,"\n")] = 0;
    printf("Aadhaar: "); fgets(c.aadhaar, 16, stdin); c.aadhaar[strcspn(c.aadhaar,"\n")] = 0;
    printf("Address: "); fgets(c.address, MAX_ADDR_LEN, stdin); c.address[strcspn(c.address,"\n")] = 0;
    printf("Pincode: "); scanf("%d", &c.pincode); getchar();
    addPincode(c.pincode);
    printf("Phone: "); fgets(c.phone, MAX_PHONE_LEN, stdin); c.phone[strcspn(c.phone,"\n")] = 0;
    printf("Initial Balance: "); scanf("%lf", &c.accountBalance); getchar();

    c.pendingOrders   = NULL;
    c.completedOrders = NULL;
    c.totalExpenses   = 0;

    customerDB = insertCustomer(customerDB, c);
    printf("Customer registered with BlinkitID = %d\n", c.blinkitID);
}

void deleteCustomerMenu(void) {
    int id;
    printf("Enter BlinkitID to delete: "); scanf("%d", &id); getchar();
    if (!searchCustomer(customerDB, id)) { printf("Not found.\n"); return; }
    customerDB = deleteCustomer(customerDB, id);
    printf("Customer %d deleted.\n", id);
}

void updateCustomerMenu(void) {
    int id;
    printf("Enter BlinkitID to update: "); scanf("%d", &id); getchar();
    customerDB = updateCustomer(customerDB, id);
}

void displayCustomerMenu(void) {
    printf("Display: 1.By Expense  2.By Pincode  3.Range Search\nChoice: ");
    int ch; scanf("%d", &ch); getchar();
    if (ch == 1) displayCustomerByExpense(customerDB);
    else if (ch == 2) displayCustomerByPincode(customerDB);
    else if (ch == 3) {
        int b1, b2;
        printf("Enter B1 and B2: "); scanf("%d %d", &b1, &b2); getchar();
        printf("\n=== Range Search [%d, %d] ===\n", b1, b2);
        rangeSearchCustomer(customerDB, b1, b2);
    }
}
