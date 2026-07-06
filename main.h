#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ─────────────────────────────────────────────
//  Constants
// ─────────────────────────────────────────────
#define MAX_PINCODES     100
#define MAX_NAME_LEN     64
#define MAX_ADDR_LEN     128
#define MAX_PHONE_LEN    16
#define MAX_ITEM_NAME    64
#define INF_DIST         999999
#define RIDER_COMMISSION 0.10

// ─────────────────────────────────────────────
//  Forward declarations
// ─────────────────────────────────────────────
typedef struct OrderNode      OrderNode;
typedef struct OrderAVL       OrderAVL;
typedef struct InventoryNode  InventoryNode;
typedef struct InventoryAVL   InventoryAVL;
typedef struct Customer       Customer;
typedef struct CustomerAVL    CustomerAVL;
typedef struct Rider          Rider;
typedef struct RiderAVL       RiderAVL;
typedef struct DarkStore      DarkStore;
typedef struct DarkStoreAVL   DarkStoreAVL;

// ─────────────────────────────────────────────
//  Distance Table
// ─────────────────────────────────────────────
// pincodes[] holds the list of known pin codes.
// dist[i][j] = distance between pincodes[i] and pincodes[j]
typedef struct {
    int pincodes[MAX_PINCODES];
    int dist[MAX_PINCODES][MAX_PINCODES];
    int count;
} DistanceTable;

extern DistanceTable distTable;

// ─────────────────────────────────────────────
//  Order
// ─────────────────────────────────────────────
typedef struct Order {
    int    orderID;
    int    customerID;       // Blinkit account ID
    int    riderID;
    int    darkStoreID;
    int    itemID;
    int    quantity;
    double amount;
    time_t orderTime;
    int    completed;        // 0 = pending, 1 = done
} Order;

// AVL node for orders (keyed by orderID)
struct OrderNode {
    Order       data;
    int         height;
    OrderNode  *left, *right;
};

// ─────────────────────────────────────────────
//  Inventory item
// ─────────────────────────────────────────────
typedef struct InventoryItem {
    int    itemID;
    char   itemName[MAX_ITEM_NAME];
    int    quantity;
    double pricePerUnit;
} InventoryItem;

struct InventoryNode {
    InventoryItem  data;
    int            height;
    InventoryNode *left, *right;
};

// ─────────────────────────────────────────────
//  Customer
// ─────────────────────────────────────────────
struct Customer {
    int    blinkitID;                // primary key
    char   name[MAX_NAME_LEN];
    char   aadhaar[16];
    char   address[MAX_ADDR_LEN];
    int    pincode;
    char   phone[MAX_PHONE_LEN];
    double accountBalance;
    double totalExpenses;            // sum of completed-order amounts
    OrderNode *pendingOrders;        // AVL by orderID
    OrderNode *completedOrders;      // AVL by orderID
};

struct CustomerAVL {
    Customer     data;
    int          height;
    CustomerAVL *left, *right;
};

// ─────────────────────────────────────────────
//  Delivery Rider
// ─────────────────────────────────────────────
struct Rider {
    int    riderID;
    char   name[MAX_NAME_LEN];
    char   phone[MAX_PHONE_LEN];
    int    pincode;                  // residence pincode
    int    darkStoreID;              // assigned dark store
    double monthlyIncome[12];        // last 12 months
    int    ordersLastMonth;          // count for last 1 month
    int    isAvailable;              // 1 = free, 0 = on delivery
    OrderNode *pendingOrders;
    OrderNode *completedOrders;
};

struct RiderAVL {
    Rider     data;
    int       height;
    RiderAVL *left, *right;
};

// ─────────────────────────────────────────────
//  Dark Store
// ─────────────────────────────────────────────
struct DarkStore {
    int            darkStoreID;
    int            pincode;
    char           location[MAX_ADDR_LEN];
    InventoryNode *inventory;        // AVL by itemID
    OrderNode     *pendingOrders;
    OrderNode     *completedOrders;
};

struct DarkStoreAVL {
    DarkStore     data;
    int           height;
    DarkStoreAVL *left, *right;
};

// ─────────────────────────────────────────────
//  Global databases
// ─────────────────────────────────────────────
extern CustomerAVL  *customerDB;
extern RiderAVL     *riderDB;
extern DarkStoreAVL *darkStoreDB;

extern int nextCustomerID;
extern int nextRiderID;
extern int nextDarkStoreID;
extern int nextOrderID;

// ─────────────────────────────────────────────
//  distance.c
// ─────────────────────────────────────────────
void initDistanceTable(void);
void addPincode(int pin);
void setDistance(int pin1, int pin2, int d);
int  getDistance(int pin1, int pin2);
int  getPincodeIndex(int pin);
void displayDistanceTable(void);

// ─────────────────────────────────────────────
//  avl_order.c   – order AVL helpers
// ─────────────────────────────────────────────
OrderNode* insertOrder(OrderNode *root, Order o);
OrderNode* deleteOrder(OrderNode *root, int orderID);
OrderNode* searchOrder(OrderNode *root, int orderID);
void       inorderOrders(OrderNode *root);

// ─────────────────────────────────────────────
//  avl_inventory.c
// ─────────────────────────────────────────────
InventoryNode* insertInventory(InventoryNode *root, InventoryItem item);
InventoryNode* deleteInventory(InventoryNode *root, int itemID);
InventoryNode* searchInventory(InventoryNode *root, int itemID);
void           inorderInventory(InventoryNode *root);

// ─────────────────────────────────────────────
//  customer.c
// ─────────────────────────────────────────────
CustomerAVL* insertCustomer(CustomerAVL *root, Customer c);
CustomerAVL* deleteCustomer(CustomerAVL *root, int blinkitID);
CustomerAVL* searchCustomer(CustomerAVL *root, int blinkitID);
CustomerAVL* updateCustomer(CustomerAVL *root, int blinkitID);
void         displayCustomerByExpense(CustomerAVL *root);   // descending expense
void         displayCustomerByPincode(CustomerAVL *root);   // ascending pincode
void         rangeSearchCustomer(CustomerAVL *root, int b1, int b2);
void         registerCustomer(void);
void         deleteCustomerMenu(void);
void         updateCustomerMenu(void);
void         displayCustomerMenu(void);

// ─────────────────────────────────────────────
//  rider.c
// ─────────────────────────────────────────────
RiderAVL* insertRider(RiderAVL *root, Rider r);
RiderAVL* deleteRider(RiderAVL *root, int riderID);
RiderAVL* searchRider(RiderAVL *root, int riderID);
void      displayRiderByEarning3Months(RiderAVL *root);
void      displayRiderByOrders1Month(RiderAVL *root);
void      displayRiderByPincodeEarning(RiderAVL *root);
void      registerRider(void);
void      deleteRiderMenu(void);
void      displayRiderMenu(void);
double    riderEarningLast3Months(Rider *r);

// ─────────────────────────────────────────────
//  darkstore.c
// ─────────────────────────────────────────────
DarkStoreAVL* insertDarkStore(DarkStoreAVL *root, DarkStore ds);
DarkStoreAVL* deleteDarkStore(DarkStoreAVL *root, int dsID);
DarkStoreAVL* searchDarkStore(DarkStoreAVL *root, int dsID);
DarkStoreAVL* searchDarkStoreByPin(DarkStoreAVL *root, int pincode);
void          displayDarkStores(DarkStoreAVL *root);
void          addDarkStoreMenu(void);
void          addInventoryItem(void);

// ─────────────────────────────────────────────
//  order.c
// ─────────────────────────────────────────────
void placeOrder(void);
void deliverOrder(void);

// ─────────────────────────────────────────────
//  filehandler.c
// ─────────────────────────────────────────────
void saveAll(void);
int  loadAll(void);

#endif /* MAIN_H */
