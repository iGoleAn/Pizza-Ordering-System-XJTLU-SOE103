/* Interactive Module D tester. Run in a separate test data directory. */
#include "order_port.h"
#include "input.h"
#include <limits.h>

int main(void)
{
    PizzaMenu menu;
    CustomerList customers;
    int choice, id, result;

    menu_init(&menu);
    customerListInit(&customers);
    if (!menu_load_if_present(&menu, MENU_DATA_FILE) ||
        customerLoad(&customers, CUST_DATA_FILE) != CUST_OK ||
        !orderRecover(&customers)) {
        puts("Cannot load test data or recover the pending checkout.");
        customerListFree(&customers);
        return 1;
    }

    for (;;) {
        puts("\n1. Test orderPlace\n2. Test orderShowHistory");
        puts("3. Test orderRecover\n4. Exit tester");
        result = promptInt("Choice: ", 1, 4, &choice);
        if (result < 0 || (result == 1 && choice == 4))
            break;
        if (result == 0)
            continue;
        if (choice == 3) {
            if (!orderRecover(&customers)) {
                puts("Recovery failed. Check the test files.");
                customerListFree(&customers);
                return 1;
            }
            puts("Recovery returned successfully. Verify the files and balance.");
            continue;
        }
        result = promptInt("Test account number: ", CUST_START_ID, INT_MAX - 1, &id);
        if (result < 0)
            break;
        if (result == 0)
            continue;
        if (customerFindByIdConst(&customers, id) == NULL) {
            puts("Unknown test account. Register it in the full program first.");
            continue;
        }
        if (choice == 1)
            orderPlace(&menu, &customers, id);
        else
            orderShowHistory(id);
        printf("Balance: $%.2f | Orders: %d\n", customerGetBalance(&customers, id),
               customerFindByIdConst(&customers, id)->orderCount);
    }
    customerListFree(&customers);
    return 0;
}
