# Module E3 — Algorithm Design

**Course:** SOE103 C Programming and Software Engineering  
**Project:** Pizza Ordering System  
**Report section:** 3. Algorithm Design  
**Scope:** System structure, main control flow, order data flow, and sales statistics

This section follows the current source code and test data in [`src/`](../src/).

## 3.1 System Structure

Module A controls the program. Modules B–E handle the menu, customers, orders, and sales. Shared functions check input and manage data files.

| Module | Responsibility | Main data |
| --- | --- | --- |
| **A — Application control** | Login, menus, module calls, start-up, and exit | Shared menu and customer objects |
| **B — Menu** | Store pizza options and calculate prices | `pizza_prices.txt` |
| **C — Customers** | Manage accounts, balances, and order counters | `customers.dat` |
| **D — Orders** | Checkout, order history, and order-file parsing | `orders.txt`, `checkout.pending` |
| **E — Sales** | Calculate overall and size-based sales totals | Reads `orders.txt` |

```text
main.c (Module A)
|
+-- Menu (Module B) <----> pizza_prices.txt
|
+-- Customers (Module C) <----> customers.dat
|
+-- Orders (Module D) <----> orders.txt
|       |-- Gets pizza choices and prices from Module B
|       +-- Reads and updates account data from Module C
|
+-- Sales (Module E) ----> reads orders.txt
        +-- Uses the order parser from Module D
```

*Figure 3-1. Main modules and data files.*

Module E reads saved orders only. It does not need customer contact details or current menu prices.

## 3.2 Main Program Control Flow

The `main()` function creates the menu and customer list, then passes them to other modules when needed.

```text
Start
  |
  v
Load the menu and customer data
  |
  +-- Invalid existing file -> Show an error and exit
  |
  v
Main menu <--------------------------------+
  |                                       |
  +-- Customer login -> Customer menu ----+
  +-- Registration -> Save new account ---+
  +-- Manager login -> Manager menu ------+
  |
  +-- Exit -> Retry unsaved saves -> Free memory -> End
```

*Figure 3-2. Main program control flow.*

A missing menu file uses the default menu. A missing customer file gives an empty list. Invalid file data stops start-up to prevent data loss.

The main menu has four paths:

1. **Customer:** Check login details, then allow menu viewing, deposits, orders, and history.
2. **Registration:** Create and save a new account.
3. **Manager:** Edit the menu or accounts, and view sales statistics.
4. **Exit:** Retry unsaved changes and release memory.

Ordering and history require the `WITH_ORDERS` build option.

## 3.3 Ordering Algorithm and Data Flow

Module A calls `orderPlace(menu, customers, accountId)`. The arguments identify the active menu, the customer list, and the signed-in customer.

### 3.3.1 Price and order record

Module B returns the selected crust, size, and topping. The price is calculated as:

```text
unitPrice  = crustPrice + sizePrice + toppingPrice
orderTotal = unitPrice * quantity
```

The implementation uses whole cents during calculation to reduce rounding errors. Each successful order is saved in this format:

```text
orderId|accountId|crustName|sizeInches|toppingName|quantity|total
```

For example, the latest test data contains:

```text
3|1002|Hand Tossed|16|BBQ Chicken|22|451.00
```

The unit price is `$2.00 + $14.00 + $4.50 = $20.50`, so 22 pizzas cost `$451.00`. The order also saves the selected names, size, and checkout total. Later menu changes therefore do not change past sales records.

### 3.3.2 Checkout steps

```text
Select a pizza and enter the quantity
  -> Calculate the total
  -> Check the balance
  -> Ask for confirmation
  -> Validate orders.txt and assign the next order ID
  -> Save the order and update the customer account
  -> Show the confirmation and remaining balance
```

*Figure 3-3. Checkout sequence.*

An order is not saved if the customer cancels, enters invalid data, or lacks enough money. Before assigning a new ID, Module D checks the saved rows and their ID order.

Checkout updates `orders.txt` and `customers.dat`. A temporary file, `checkout.pending`, stores the order and new account values during this process. `orderRecover()` completes the save and prevents duplicate orders. If the temporary save fails, the balance does not change. Normal checkout calls this function immediately, but restart recovery still requires a call from `main.c` at start-up.

For history, `orderShowHistory(accountId)` prints only the rows in `orders.txt` that match the given account ID.

## 3.4 Manager Sales Statistics

When the manager selects sales statistics, Module A calls `salesDisplay(ORDER_DATA_FILE)`. The function reads `orders.txt` one row at a time:

1. Set all totals to zero.
2. Read and check one order row.
3. Count one order, add `quantity` to the pizza count, and add `total` to revenue.
4. Add both values to the group selected by `sizeInches`.
5. At the end of the file, print the overall and size-based results.

Thus, total pizzas are the sum of all `quantity` values, and total revenue is the sum of all `total` values. Each `total` already covers the full quantity. For example, 22 pizzas at `$20.50` have a saved total of `$451.00`, so the program adds `$451.00` once without multiplying by 22 again.

An empty file gives a "No completed orders yet" message. Invalid data gives an error instead of an incomplete report.

### 3.4.1 Latest test result

The latest test has five orders from two customers, with quantities of 1, 1, 22, 30, and 30. The manager menu shows:

```text
Completed orders: 5
Pizzas sold: 84
Sales revenue: $1720.00

Size           Pizzas      Revenue
14 inch             1 $      18.50
16 inch            83 $    1701.50
```

The overall totals are:

```text
Pizzas  = 1 + 1 + 22 + 30 + 30 = 84
Revenue = 20.50 + 18.50 + 451.00 + 615.00 + 615.00 = $1720.00
```

For 16-inch pizzas, `1 + 22 + 30 + 30 = 83` pizzas and `20.50 + 451.00 + 615.00 + 615.00 = $1701.50` revenue. The customer file also matches: account 1001 has 3 orders, account 1002 has 2, and account 1003 has none.

## 3.5 Complexity and Reliability

Module E reads each row once, so sales statistics take **O(n)** time for **n** rows. Fixed arrays hold the size groups; all orders do not need to be loaded into memory. Saved checkout totals also keep past sales correct after menu prices change.
