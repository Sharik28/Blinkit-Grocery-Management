#include "main.h"

// ─── Utility ────────────────────────────────
static int heightO(OrderNode *n) { return n ? n->height : 0; }
static int maxO(int a, int b)    { return a > b ? a : b; }

static OrderNode* newOrderNode(Order o) {
    OrderNode *n = malloc(sizeof(OrderNode));
    n->data   = o;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}

static void updateHeightO(OrderNode *n) {
    if (n) n->height = 1 + maxO(heightO(n->left), heightO(n->right));
}

static int balanceFactorO(OrderNode *n) {
    return n ? heightO(n->left) - heightO(n->right) : 0;
}

// ─── Rotations ──────────────────────────────
static OrderNode* rotateRightO(OrderNode *y) {
    OrderNode *x  = y->left;
    OrderNode *T2 = x->right;
    x->right = y;
    y->left  = T2;
    updateHeightO(y);
    updateHeightO(x);
    return x;
}

static OrderNode* rotateLeftO(OrderNode *x) {
    OrderNode *y  = x->right;
    OrderNode *T2 = y->left;
    y->left  = x;
    x->right = T2;
    updateHeightO(x);
    updateHeightO(y);
    return y;
}

static OrderNode* balanceO(OrderNode *n) {
    updateHeightO(n);
    int bf = balanceFactorO(n);
    if (bf > 1) {
        if (balanceFactorO(n->left) < 0)
            n->left = rotateLeftO(n->left);
        return rotateRightO(n);
    }
    if (bf < -1) {
        if (balanceFactorO(n->right) > 0)
            n->right = rotateRightO(n->right);
        return rotateLeftO(n);
    }
    return n;
}

// ─── Insert ─────────────────────────────────
OrderNode* insertOrder(OrderNode *root, Order o) {
    if (!root) return newOrderNode(o);
    if (o.orderID < root->data.orderID)
        root->left  = insertOrder(root->left,  o);
    else if (o.orderID > root->data.orderID)
        root->right = insertOrder(root->right, o);
    else
        root->data = o; // update
    return balanceO(root);
}

// ─── Min node helper ────────────────────────
static OrderNode* minNodeO(OrderNode *n) {
    while (n->left) n = n->left;
    return n;
}

// ─── Delete ─────────────────────────────────
OrderNode* deleteOrder(OrderNode *root, int orderID) {
    if (!root) return NULL;
    if (orderID < root->data.orderID)
        root->left  = deleteOrder(root->left,  orderID);
    else if (orderID > root->data.orderID)
        root->right = deleteOrder(root->right, orderID);
    else {
        if (!root->left || !root->right) {
            OrderNode *tmp = root->left ? root->left : root->right;
            free(root);
            return tmp;
        }
        OrderNode *succ = minNodeO(root->right);
        root->data  = succ->data;
        root->right = deleteOrder(root->right, succ->data.orderID);
    }
    return balanceO(root);
}

// ─── Search ─────────────────────────────────
OrderNode* searchOrder(OrderNode *root, int orderID) {
    if (!root || root->data.orderID == orderID) return root;
    if (orderID < root->data.orderID) return searchOrder(root->left,  orderID);
    return searchOrder(root->right, orderID);
}

// ─── Inorder display ────────────────────────
void inorderOrders(OrderNode *root) {
    if (!root) return;
    inorderOrders(root->left);
    Order *o = &root->data;
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M", localtime(&o->orderTime));
    printf("  OrderID:%-6d  Item:%-4d  Qty:%-4d  Amt:%.2f  %s  %s\n",
           o->orderID, o->itemID, o->quantity, o->amount,
           tbuf, o->completed ? "[DONE]" : "[PENDING]");
    inorderOrders(root->right);
}
