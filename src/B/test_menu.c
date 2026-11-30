#include "menu.h"
#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *name)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (condition)
        passed++;
    else
        failed++;
}

int main(void)
{
    PizzaMenu menu, loaded;
    FILE *file;

    menu_init(&menu);
    check(menu_calculate_price(&menu, 0, 1, 0) == 14.00, "Default combination");
    check(menu_calculate_price(&menu, 2, 1, 0) == -1.0, "Invalid selection");
    check(!menu_set_price(&menu, 2, 1, 5.005), "Fraction of a cent rejected");
    check(menu_set_price(&menu, 2, 1, 11.50), "Change size price");
    check(menu_set_name(&menu, 1, 0, "Thin Classic"), "Rename a crust");
    check(!menu_set_name(&menu, 3, 0, "Hawaiian"), "Duplicate topping rejected");
    check(menu_set_size(&menu, 1, 13), "Edit size in inches");
    check(!menu_set_size(&menu, 1, 14), "Duplicate size rejected");
    check(menu_save(&menu, "test_menu.dat") && menu_load(&loaded, "test_menu.dat"),
          "Save and reload V2 menu");
    check(strcmp(loaded.crustNames[0], "Thin Classic") == 0 &&
          loaded.sizes[1] == 13 && menu_calculate_price(&loaded, 0, 1, 0) == 15.50,
          "Menu items and revised price survive reload");

    file = fopen("test_menu.dat", "w");
    if (file != NULL) {
        fputs("PIZZA_MENU_V1\n0\n2\n8\n11.25\n12\n14\n4\n3\n2\n4.5\n", file);
        fclose(file);
    }
    check(file != NULL && menu_load(&loaded, "test_menu.dat") &&
          loaded.sizes[1] == 12 && menu_calculate_price(&loaded, 0, 1, 0) == 15.25,
          "Legacy price file loads with default item names and sizes");
    file = fopen("test_menu.dat", "a");
    if (file != NULL) {
        fputs("This is an unexpected extra line.\n", file);
        fclose(file);
    }
    check(file != NULL && !menu_load(&loaded, "test_menu.dat") &&
          menu_calculate_price(&loaded, 0, 1, 0) == 15.25,
          "Damaged file does not change the loaded menu");

    remove("test_menu.dat");
    printf("%d passed, %d failed\n", passed, failed);
    return failed != 0;
}
