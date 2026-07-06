#include "main.h"

// ─── Utility ────────────────────────────────
static int heightI(InventoryNode *n) { return n ? n->height : 0; }
static int maxI(int a, int b)        { return a > b ? a : b; }

static InventoryNode* newInvNode(InventoryItem item) {
    InventoryNode *n = malloc(sizeof(InventoryNode));
    n->data   = item;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}

static void updateHeightI(InventoryNode *n) {
    if (n) n->height = 1 + maxI(heightI(n->left), heightI(n->right));
}

static int balanceFactorI(InventoryNode *n) {
    return n ? heightI(n->left) - heightI(n->right) : 0;
}

static InventoryNode* rotateRightI(InventoryNode *y) {
    InventoryNode *x  = y->left;
    InventoryNode *T2 = x->right;
    x->right = y; y->left = T2;
    updateHeightI(y); updateHeightI(x);
    return x;
}

static InventoryNode* rotateLeftI(InventoryNode *x) {
    InventoryNode *y  = x->right;
    InventoryNode *T2 = y->left;
    y->left = x; x->right = T2;
    updateHeightI(x); updateHeightI(y);
    return y;
}

static InventoryNode* balanceI(InventoryNode *n) {
    updateHeightI(n);
    int bf = balanceFactorI(n);
    if (bf > 1) {
        if (balanceFactorI(n->left) < 0) n->left = rotateLeftI(n->left);
        return rotateRightI(n);
    }
    if (bf < -1) {
        if (balanceFactorI(n->right) > 0) n->right = rotateRightI(n->right);
        return rotateLeftI(n);
    }
    return n;
}

// ─── Insert ─────────────────────────────────
InventoryNode* insertInventory(InventoryNode *root, InventoryItem item) {
    if (!root) return newInvNode(item);
    if (item.itemID < root->data.itemID)
        root->left  = insertInventory(root->left,  item);
    else if (item.itemID > root->data.itemID)
        root->right = insertInventory(root->right, item);
    else
        root->data = item;
    return balanceI(root);
}

// ─── Min helper ─────────────────────────────
static InventoryNode* minNodeI(InventoryNode *n) {
    while (n->left) n = n->left;
    return n;
}

// ─── Delete ─────────────────────────────────
InventoryNode* deleteInventory(InventoryNode *root, int itemID) {
    if (!root) return NULL;
    if (itemID < root->data.itemID)
        root->left  = deleteInventory(root->left,  itemID);
    else if (itemID > root->data.itemID)
        root->right = deleteInventory(root->right, itemID);
    else {
        if (!root->left || !root->right) {
            InventoryNode *tmp = root->left ? root->left : root->right;
            free(root);
            return tmp;
        }
        InventoryNode *succ = minNodeI(root->right);
        root->data  = succ->data;
        root->right = deleteInventory(root->right, succ->data.itemID);
    }
    return balanceI(root);
}

// ─── Search ─────────────────────────────────
InventoryNode* searchInventory(InventoryNode *root, int itemID) {
    if (!root || root->data.itemID == itemID) return root;
    if (itemID < root->data.itemID) return searchInventory(root->left,  itemID);
    return searchInventory(root->right, itemID);
}

// ─── Inorder display ────────────────────────
void inorderInventory(InventoryNode *root) {
    if (!root) return;
    inorderInventory(root->left);
    printf("    ItemID:%-5d  %-20s  Qty:%-6d  Price:%.2f\n",
           root->data.itemID, root->data.itemName,
           root->data.quantity, root->data.pricePerUnit);
    inorderInventory(root->right);
}
