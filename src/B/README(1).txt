Task B - Pizza Menu and Pricing

menu.h and menu.c provide the menu, prices, manager edits and text file storage.
A/input.c and A/datafile.c supply shared input and file handling.

In the full system, the manager can rename crusts or toppings, edit size values,
and change any price. The two crust, four size and four topping slots stay fixed.
The default menu is used on first run. The saved format is PIZZA_MENU_V2, and an
older PIZZA_MENU_V1 price file can still be read.

For Module D:
- Use menu_choose_pizza to obtain the three zero-based indices.
- Use menu_calculate_price for one pizza. It returns -1 for invalid indices.
- Multiply the unit price by quantity and save the original names and price
  with the order. The order module calls the account charging functions.

To test B from src in a Visual Studio developer command prompt:
  cl /nologo /W4 /TC /D_CRT_SECURE_NO_WARNINGS /Fe:test_menu.exe A\input.c A\datafile.c B\menu.c B\test_menu.c
  test_menu.exe

The test driver has its own main and belongs in a separate build.
