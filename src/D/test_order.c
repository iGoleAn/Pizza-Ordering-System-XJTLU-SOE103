#include<stdio.h>
#include<stdlib.h>
#include "../A/order_port.h"
#include "order_internal.h"
#include "../A/input.h"
#include "../A/datafile.h"
#include "../B/menu.h"
#include "../C/customer.h"

void printTestMenu(void)
{
    printf("\n===== Test Menu =====\n");
    printf("1. Test orderPlace\n");
    printf("2. Test orderShowHistory\n");
    printf("3. Test orderRecover\n");
    printf("4. EXit tester\n");
    printf("Enter choice: ");
}

int main(void)
{
    PizzaMenu testMenu;
    CustomerList testCustList;

    menu_unit(&testMenu);
    customerListInit(&testCustList);

    int loadCustStatus = customerLoad(&testCustList, CUST_DATA_FILE);
    if (loadCustStatus != CUST_OK)
    {
        printf("Warning! Could not load customer file, working with empty customer list\n");
    }

    menu_load_if_present(&testMenu, MENU_DATA_FILE);

    printf("Startup: run orderRecover() ...\n");
    int recoverOk = orderRecover(&testCustList);
    if(recoverOk)
    {
        printf("orderRecover complete: no pending checkout or pending processed\n");
    }
    else
    {
        printf("Warning! orderRecover failed! \n")
    }

    int choice;
    int testAccountID;

    for(;;)
    {
        printTestMenu();
        if(scanf("%d", &choice)! = 1)
        {
            while(getchar()!= '\n');
            printf("Invalid input, enter number 1-4. \n");
            continue;
        }
        getchar();

        switch(choice)
        {
            case 1:
            printf("Enter test account ID for placing order: ");
            scanf("%d", &testAccountId);
            getchar();
            printf("\n--- calling orderPlace ---\n");
            orderPlace(&testMenu, &testCustList, testAccountId);
            printf("--- orderPlace returns ---");
            break;

            case 2:
            printf("Enter account Id for history view: ");
            scanf("%d", &testAccountId);
            getchar();
            orderShowHistory(testAccountId);
            break;

            case 3:
            printf("Manual trigger orderRecover()\n");
            if(orderRecover(&testCustList))
            {
                printf("orderRecover Success\n");
            }
            else
            {
                printf("orderRecover Failed\n");
            }
            break;

            case 4:
            printf("Tester shutting down. \n");
            cusdtomerListFree(&testCustList);

            return EXIT_SUCCESS;

            default:
            printf("Invalid choice, pick 1-4. \n");
            break;
        }
    }
}