#include "main.h"

// ─── Seed sample data ────────────────────────
static void seedData(void) {
    // Add pincodes and distances
    setDistance(400001, 400002, 5);
    setDistance(400001, 400003, 12);
    setDistance(400002, 400003, 8);
    setDistance(400001, 400004, 20);
    setDistance(400002, 400004, 15);
    setDistance(400003, 400004, 10);

    // Dark stores
    DarkStore ds1 = {0};
    ds1.darkStoreID = nextDarkStoreID++; ds1.pincode = 400001;
    strcpy(ds1.location, "Andheri West, Mumbai");
    darkStoreDB = insertDarkStore(darkStoreDB, ds1);

    DarkStore ds2 = {0};
    ds2.darkStoreID = nextDarkStoreID++; ds2.pincode = 400003;
    strcpy(ds2.location, "Bandra East, Mumbai");
    darkStoreDB = insertDarkStore(darkStoreDB, ds2);

    // Inventory for DS1
    DarkStoreAVL *dn1 = searchDarkStore(darkStoreDB, 1);
    InventoryItem it1 = {101, "Milk 1L",    50, 55.0};
    InventoryItem it2 = {102, "Bread 400g", 30, 40.0};
    InventoryItem it3 = {103, "Eggs 12pc",  20, 90.0};
    dn1->data.inventory = insertInventory(dn1->data.inventory, it1);
    dn1->data.inventory = insertInventory(dn1->data.inventory, it2);
    dn1->data.inventory = insertInventory(dn1->data.inventory, it3);

    // Inventory for DS2
    DarkStoreAVL *dn2 = searchDarkStore(darkStoreDB, 2);
    InventoryItem it4 = {101, "Milk 1L",    40, 55.0};
    InventoryItem it5 = {104, "Rice 5kg",   15, 280.0};
    dn2->data.inventory = insertInventory(dn2->data.inventory, it4);
    dn2->data.inventory = insertInventory(dn2->data.inventory, it5);

    // Customers
    Customer c1 = {0};
    c1.blinkitID = nextCustomerID++; c1.pincode = 400002;
    strcpy(c1.name, "Priya Sharma"); strcpy(c1.aadhaar, "1234-5678-9012");
    strcpy(c1.address, "Flat 4B, Sea View Apts"); strcpy(c1.phone, "9876543210");
    c1.accountBalance = 2000.0;
    customerDB = insertCustomer(customerDB, c1);

    Customer c2 = {0};
    c2.blinkitID = nextCustomerID++; c2.pincode = 400004;
    strcpy(c2.name, "Rohan Mehta"); strcpy(c2.aadhaar, "9876-5432-1098");
    strcpy(c2.address, "12, Hill Road"); strcpy(c2.phone, "9123456789");
    c2.accountBalance = 1500.0;
    customerDB = insertCustomer(customerDB, c2);

    // Riders
    Rider r1 = {0}; r1.riderID = nextRiderID++; r1.isAvailable = 1;
    r1.pincode = 400001; strcpy(r1.name, "Amit Kumar"); strcpy(r1.phone, "9000011111");
    r1.darkStoreID = 1;
    r1.monthlyIncome[9] = 8000; r1.monthlyIncome[10] = 9500; r1.monthlyIncome[11] = 7000;
    r1.ordersLastMonth = 42;
    riderDB = insertRider(riderDB, r1);

    Rider r2 = {0}; r2.riderID = nextRiderID++; r2.isAvailable = 1;
    r2.pincode = 400003; strcpy(r2.name, "Suresh Patil"); strcpy(r2.phone, "9000022222");
    r2.darkStoreID = 2;
    r2.monthlyIncome[9] = 10000; r2.monthlyIncome[10] = 11000; r2.monthlyIncome[11] = 9000;
    r2.ordersLastMonth = 55;
    riderDB = insertRider(riderDB, r2);

    printf("Sample data loaded.\n");
}

// ─── Main menu ──────────────────────────────
static void printMenu(void) {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║          BLINKIT SYSTEM MENU          ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ CUSTOMER                              ║\n");
    printf("║  1. Register customer                 ║\n");
    printf("║  2. Update customer                   ║\n");
    printf("║  3. Delete customer                   ║\n");
    printf("║  4. Display customers                 ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ RIDER                                 ║\n");
    printf("║  5. Register rider                    ║\n");
    printf("║  6. Delete rider                      ║\n");
    printf("║  7. Display riders                    ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ DARK STORE                            ║\n");
    printf("║  8. Add dark store                    ║\n");
    printf("║  9. Add inventory item                ║\n");
    printf("║ 10. Display all dark stores           ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ ORDER                                 ║\n");
    printf("║ 11. Place order                       ║\n");
    printf("║ 12. Deliver order                     ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ UTILITY                               ║\n");
    printf("║ 13. Set distance between pincodes     ║\n");
    printf("║ 14. Display distance table            ║\n");
    printf("║ 15. Range search customers            ║\n");
    printf("║  0. Exit                              ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("Choice: ");
}

int main(void) {
    initDistanceTable();

    // Try loading saved data first
    if (loadAll()) {
        printf("Saved data loaded successfully.\n");
    } else {
        printf("No saved data found.\n");
        printf("Load sample data? (y/n): ");
        char ch = getchar(); getchar();
        if (ch == 'y' || ch == 'Y') seedData();
    }

    int choice;
    do {
        printMenu();
        scanf("%d", &choice); getchar();
        switch (choice) {
            case 1:  registerCustomer();       break;
            case 2:  updateCustomerMenu();     break;
            case 3:  deleteCustomerMenu();     break;
            case 4:  displayCustomerMenu();    break;
            case 5:  registerRider();          break;
            case 6:  deleteRiderMenu();        break;
            case 7:  displayRiderMenu();       break;
            case 8:  addDarkStoreMenu();       break;
            case 9:  addInventoryItem();        break;
            case 10: printf("\n=== Dark Stores ===\n");
                     displayDarkStores(darkStoreDB); break;
            case 11: placeOrder();             break;
            case 12: deliverOrder();           break;
            case 13: {
                int p1, p2, d;
                printf("Pincode 1: "); scanf("%d",&p1); getchar();
                printf("Pincode 2: "); scanf("%d",&p2); getchar();
                printf("Distance : "); scanf("%d",&d);  getchar();
                setDistance(p1, p2, d);
                printf("Distance set.\n");
                break;
            }
            case 14: displayDistanceTable();   break;
            case 15: {
                int b1, b2;
                printf("B1: "); scanf("%d",&b1); getchar();
                printf("B2: "); scanf("%d",&b2); getchar();
                printf("\n=== Range Search [%d, %d] ===\n", b1, b2);
                rangeSearchCustomer(customerDB, b1, b2);
                break;
            }
            case 0:  
                saveAll();
                printf("Goodbye!\n"); 
                break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);
    return 0;
}
