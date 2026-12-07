/* Calls Module E directly. The runner supplies and checks each order fixture. */
#include "sales.h"
#include "../A/order_port.h"

int main(void)
{
    salesDisplay(ORDER_DATA_FILE);
    return 0;
}
