#include "menu.h"
#include "../A/input.h"
#include "../A/datafile.h"
#include <ctype.h>
#include <errno.h>
#include <string.h>

void menu_init(PizzaMenu *menu)
{
    static const PizzaMenu defaults = {
        {"Thin and Crispy", "Hand Tossed"},
        {10, 12, 14, 16},
        {"Supreme", "Hawaiian", "Margherita", "BBQ Chicken"},
        {0.0, 2.0},
        {8.0, 10.0, 12.0, 14.0},
        {4.0, 3.0, 2.0, 4.5}
    };

    if (menu != NULL)
        *menu = defaults;
}

void menu_display(const PizzaMenu *menu)
{
    int i;

    if (menu == NULL)
        return;
    puts("\n========== PIZZA MENU ==========");
    puts("Crust (charge per pizza):");
    for (i = 0; i < CRUST_COUNT; i++)
        printf("  %d. %-20s $%.2f\n", i + 1, menu->crustNames[i],
               menu->crustPrices[i]);
    puts("Size (base price per pizza):");
    for (i = 0; i < SIZE_COUNT; i++)
        printf("  %d. %2d inch              $%.2f\n", i + 1,
               menu->sizes[i], menu->sizePrices[i]);
    puts("Topping (charge per pizza):");
    for (i = 0; i < TOPPING_COUNT; i++)
        printf("  %d. %-20s $%.2f\n", i + 1, menu->toppingNames[i],
               menu->toppingPrices[i]);
    puts("Unit price = crust charge + size price + topping charge");
}

double menu_calculate_price(const PizzaMenu *menu, int crust, int size, int topping)
{
    long total;

    if (menu == NULL || crust < 0 || crust >= CRUST_COUNT ||
        size < 0 || size >= SIZE_COUNT || topping < 0 || topping >= TOPPING_COUNT)
        return -1.0;
    total = moneyCents(menu->crustPrices[crust]) +
            moneyCents(menu->sizePrices[size]) +
            moneyCents(menu->toppingPrices[topping]);
    return total / 100.0;
}

static int itemCount(int category)
{
    switch (category) {
    case 1: return CRUST_COUNT;
    case 2: return SIZE_COUNT;
    case 3: return TOPPING_COUNT;
    default: return 0;
    }
}

int menu_set_price(PizzaMenu *menu, int category, int index, double price)
{
    if (menu == NULL || index < 0 || index >= itemCount(category) ||
        !validMoney(price, 0.0, MENU_MAX_PRICE))
        return 0;
    price = moneyCents(price) / 100.0;
    switch (category) {
    case 1: menu->crustPrices[index] = price; break;
    case 2: menu->sizePrices[index] = price; break;
    case 3: menu->toppingPrices[index] = price; break;
    }
    return 1;
}

static int validName(const char *name)
{
    if (name == NULL || strlen(name) >= MENU_NAME_LENGTH ||
        strpbrk(name, "|\r\n") != NULL)
        return 0;
    while (isspace((unsigned char)*name))
        name++;
    return *name != '\0';
}

int menu_set_name(PizzaMenu *menu, int category, int index, const char *name)
{
    char (*names)[MENU_NAME_LENGTH];
    int i;

    if (menu == NULL || (category != 1 && category != 3) ||
        index < 0 || index >= itemCount(category) || !validName(name))
        return 0;
    names = category == 1 ? menu->crustNames : menu->toppingNames;
    for (i = 0; i < itemCount(category); i++) {
        if (i != index && strcmp(names[i], name) == 0)
            return 0;
    }
    if (strcmp(names[index], name) != 0)
        strcpy(names[index], name);
    return 1;
}

int menu_set_size(PizzaMenu *menu, int index, int inches)
{
    int i;

    if (menu == NULL || index < 0 || index >= SIZE_COUNT ||
        inches < 1 || inches > MENU_MAX_SIZE)
        return 0;
    for (i = 0; i < SIZE_COUNT; i++) {
        if (i != index && menu->sizes[i] == inches)
            return 0;
    }
    menu->sizes[index] = inches;
    return 1;
}

int menu_save(const PizzaMenu *menu, const char *filename)
{
    FILE *file;
    char pending[DATA_PATH_LENGTH];
    int i;

    if (menu == NULL || filename == NULL)
        return 0;
    file = beginDataSave(filename, pending);
    if (file == NULL)
        return 0;
    fprintf(file, "PIZZA_MENU_V2\n");
    for (i = 0; i < CRUST_COUNT; i++)
        fprintf(file, "%s|%.2f\n", menu->crustNames[i], menu->crustPrices[i]);
    for (i = 0; i < SIZE_COUNT; i++)
        fprintf(file, "%d|%.2f\n", menu->sizes[i], menu->sizePrices[i]);
    for (i = 0; i < TOPPING_COUNT; i++)
        fprintf(file, "%s|%.2f\n", menu->toppingNames[i], menu->toppingPrices[i]);
    return finishDataSave(file, filename, pending);
}

static int loadMenu(PizzaMenu *menu, const char *filename, int allowMissing)
{
    FILE *file;
    PizzaMenu loaded;
    char line[128];
    char *fields[2];
    char *priceText;
    double price;
    int legacy, category, index, inches, ok;

    if (menu == NULL || filename == NULL)
        return 0;
    file = openDataFile(filename);
    if (file == NULL)
        return allowMissing && errno == ENOENT;
    menu_init(&loaded);
    ok = readTextLine(file, line, sizeof line) == 1;
    legacy = ok && strcmp(line, "PIZZA_MENU_V1") == 0;
    ok = ok && (legacy || strcmp(line, "PIZZA_MENU_V2") == 0);

    for (category = 1; ok && category <= 3; category++) {
        for (index = 0; ok && index < itemCount(category); index++) {
            ok = readTextLine(file, line, sizeof line) == 1;
            if (!legacy)
                ok = ok && splitFields(line, fields, 2);
            if (!ok)
                break;

            priceText = line;
            if (!legacy) {
                priceText = fields[1];
                /* Check names and sizes against each other after loading. */
                if (category == 2) {
                    ok = parseInt(fields[0], 1, MENU_MAX_SIZE, &inches);
                    if (ok)
                        loaded.sizes[index] = inches;
                } else {
                    ok = validName(fields[0]);
                    if (ok && category == 1)
                        strcpy(loaded.crustNames[index], fields[0]);
                    if (ok && category == 3)
                        strcpy(loaded.toppingNames[index], fields[0]);
                }
            }
            ok = ok && parseMoney(priceText, 0.0, MENU_MAX_PRICE, &price) &&
                 menu_set_price(&loaded, category, index, price);
        }
    }
    ok = ok && readTextLine(file, line, sizeof line) == -1 && feof(file) &&
         !ferror(file);
    if (fclose(file) != 0)
        ok = 0;
    for (index = 0; ok && index < CRUST_COUNT; index++)
        ok = menu_set_name(&loaded, 1, index, loaded.crustNames[index]);
    for (index = 0; ok && index < SIZE_COUNT; index++)
        ok = menu_set_size(&loaded, index, loaded.sizes[index]);
    for (index = 0; ok && index < TOPPING_COUNT; index++)
        ok = menu_set_name(&loaded, 3, index, loaded.toppingNames[index]);
    if (ok)
        *menu = loaded;
    return ok;
}

int menu_load(PizzaMenu *menu, const char *filename)
{
    return loadMenu(menu, filename, 0);
}

int menu_load_if_present(PizzaMenu *menu, const char *filename)
{
    return loadMenu(menu, filename, 1);
}

int menu_choose_pizza(const PizzaMenu *menu, int *crust, int *size, int *topping)
{
    menu_display(menu);
    puts("Choose one crust, one size and one topping using the item numbers.");
    puts("Enter 0 at any step to cancel.");
    if (promptInt("Crust number: ", 0, CRUST_COUNT, crust) != 1 ||
        *crust == 0 ||
        promptInt("Size number: ", 0, SIZE_COUNT, size) != 1 ||
        *size == 0 ||
        promptInt("Topping number: ", 0, TOPPING_COUNT, topping) != 1 ||
        *topping == 0)
        return 0;
    --*crust;
    --*size;
    --*topping;
    return 1;
}

void menu_customer_interface(const PizzaMenu *menu)
{
    int crust, size, topping;

    puts("\nPrice preview: choose your pizza to see the price before ordering.");
    if (menu_choose_pizza(menu, &crust, &size, &topping)) {
        printf("Your selection: %s, %d inch, %s\n", menu->crustNames[crust],
               menu->sizes[size], menu->toppingNames[topping]);
        printf("Unit price: $%.2f\n", menu_calculate_price(menu, crust, size, topping));
        puts("Preview only. Your balance is unchanged.");
    }
}

int menu_manager_interface(PizzaMenu *menu)
{
    int action, category, item, inches, changed;
    double price;
    char name[MENU_NAME_LENGTH];

    menu_display(menu);
    puts("1. Edit a crust or topping name, or change a size");
    puts("2. Change the price of a menu item\n0. Return");
    puts("Changes apply to future orders. Completed orders keep their original prices.");
    if (promptInt("Choice: ", 0, 2, &action) != 1 || action == 0)
        return 0;
    puts("1. Crust\n2. Size\n3. Topping\n0. Cancel");
    if (promptInt("Category: ", 0, 3, &category) != 1 || category == 0 ||
        promptInt("Item number from the menu (0 to cancel): ", 0, itemCount(category),
                  &item) != 1 || item == 0)
        return 0;

    if (action == 2) {
        puts("Enter a price in dollars, with up to two decimal places. Enter 0.00 for no charge.");
        if (promptMoney("New price: $", 0.0, MENU_MAX_PRICE, &price) != 1)
            return 0;
        changed = menu_set_price(menu, category, item - 1, price);
    } else if (category == 2) {
        if (promptInt("New size in inches (1-40): ", 1, MENU_MAX_SIZE, &inches) != 1)
            return 0;
        changed = menu_set_size(menu, item - 1, inches);
    } else {
        if (promptLine("New name: ", name, sizeof name) != 1)
            return 0;
        changed = menu_set_name(menu, category, item - 1, name);
    }
    if (!changed)
        puts("No change made. Use a non-empty name or a size that is not already in the menu.");
    return changed;
}
