#include "main.h"

int nextOrderID = 5001;

void placeOrder(void) {
    int custID, itemID, qty;
    printf("=== Place Order ===\n");
    printf("Customer BlinkitID: "); scanf("%d", &custID); getchar();
    CustomerAVL *cnode = searchCustomer(customerDB, custID);
    if (!cnode) { printf("Customer not found.\n"); return; }

    printf("Item ID: ");   scanf("%d", &itemID); getchar();
    printf("Quantity: ");  scanf("%d", &qty);    getchar();

    // Find nearest dark store that can fulfil
    int dsID = findNearestDarkStore(cnode->data.pincode, itemID, qty);
    if (dsID == -1) {
        printf("No dark store can fulfil this order right now.\n");
        return;
    }
    DarkStoreAVL *dsNode = searchDarkStore(darkStoreDB, dsID);
    InventoryNode *invNode = searchInventory(dsNode->data.inventory, itemID);
    double amount = invNode->data.pricePerUnit * qty;

    // Find available rider
    int riderID = findAvailableRider(dsID, cnode->data.pincode);
    if (riderID == -1) {
        printf("No available rider found.\n");
        return;
    }
    RiderAVL *rnode = searchRider(riderDB, riderID);

    // Build order
    Order o;
    o.orderID    = nextOrderID++;
    o.customerID = custID;
    o.riderID    = riderID;
    o.darkStoreID= dsID;
    o.itemID     = itemID;
    o.quantity   = qty;
    o.amount     = amount;
    o.orderTime  = time(NULL);
    o.completed  = 0;

    // Deduct inventory
    invNode->data.quantity -= qty;
    if (invNode->data.quantity == 0)
        dsNode->data.inventory = deleteInventory(dsNode->data.inventory, itemID);

    // Mark rider unavailable
    rnode->data.isAvailable = 0;

    // Add to pending orders in all three
    cnode->data.pendingOrders  = insertOrder(cnode->data.pendingOrders,  o);
    rnode->data.pendingOrders  = insertOrder(rnode->data.pendingOrders,  o);
    dsNode->data.pendingOrders = insertOrder(dsNode->data.pendingOrders, o);

    printf("Order placed!\n");
    printf("  OrderID   : %d\n", o.orderID);
    printf("  DarkStore : %d (Pin: %d)\n", dsID, dsNode->data.pincode);
    printf("  Rider     : %d (%s)\n", riderID, rnode->data.name);
    printf("  Amount    : %.2f\n", amount);
}

void deliverOrder(void) {
    int orderID;
    printf("=== Deliver Order ===\n");
    printf("Order ID: "); scanf("%d", &orderID); getchar();

    // Search all customers for the pending order
    // (In a production system we'd have a global order table;
    //  here we scan via a helper)
    int custID = -1, riderID = -1, dsID = -1;
    double amount = 0;

    // We search all riders' pending lists to find the order
    RiderAVL *stack[1000];
    int top = 0;
    RiderAVL *cur = riderDB;
    OrderNode *oNode = NULL;
    while (cur || top > 0) {
        while (cur) { stack[top++] = cur; cur = cur->left; }
        cur = stack[--top];
        oNode = searchOrder(cur->data.pendingOrders, orderID);
        if (oNode) { riderID = cur->data.riderID; break; }
        cur = cur->right;
    }
    if (!oNode) { printf("Pending order %d not found.\n", orderID); return; }

    Order o     = oNode->data;
    custID      = o.customerID;
    riderID     = o.riderID;
    dsID        = o.darkStoreID;
    amount      = o.amount;
    o.completed = 1;

    CustomerAVL  *cnode  = searchCustomer(customerDB, custID);
    RiderAVL     *rnode  = searchRider(riderDB, riderID);
    DarkStoreAVL *dsNode = searchDarkStore(darkStoreDB, dsID);

    if (!cnode || !rnode || !dsNode) {
        printf("Data inconsistency: cannot complete delivery.\n"); return;
    }

    // Check customer balance
    if (cnode->data.accountBalance < amount) {
        printf("Customer has insufficient balance (%.2f < %.2f).\n",
               cnode->data.accountBalance, amount);
        return;
    }

    // Deduct from customer, credit to rider (10%)
    cnode->data.accountBalance -= amount;
    cnode->data.totalExpenses  += amount;

    double commission = amount * RIDER_COMMISSION;
    // Add to current month (index 11 = latest month)
    rnode->data.monthlyIncome[11] += commission;
    rnode->data.ordersLastMonth++;
    rnode->data.isAvailable = 1;

    // Move order: pending -> completed everywhere
    cnode->data.pendingOrders   = deleteOrder(cnode->data.pendingOrders,   orderID);
    cnode->data.completedOrders = insertOrder(cnode->data.completedOrders, o);

    rnode->data.pendingOrders   = deleteOrder(rnode->data.pendingOrders,   orderID);
    rnode->data.completedOrders = insertOrder(rnode->data.completedOrders, o);

    dsNode->data.pendingOrders   = deleteOrder(dsNode->data.pendingOrders,   orderID);
    dsNode->data.completedOrders = insertOrder(dsNode->data.completedOrders, o);

    printf("Order %d delivered!\n", orderID);
    printf("  Customer %d charged : %.2f\n", custID, amount);
    printf("  Rider %d commission : %.2f\n", riderID, commission);
}
