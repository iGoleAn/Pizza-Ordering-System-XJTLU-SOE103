#ifndef PIZZA_MENU_H
#define PIZZA_MENU_H

#define CRUST_COUNT 2
#define SIZE_COUNT 4
#define TOPPING_COUNT 4
#define MENU_NAME_LENGTH 40
#define MENU_MAX_SIZE 40
#define MENU_MAX_PRICE 10000.0
#define MENU_DATA_FILE "pizza_prices.txt"

typedef struct {
    char crustNames[CRUST_COUNT][MENU_NAME_LENGTH];
    int sizes[SIZE_COUNT];
    char toppingNames[TOPPING_COUNT][MENU_NAME_LENGTH];
    double crustPrices[CRUST_COUNT];
    double sizePrices[SIZE_COUNT];
    double toppingPrices[TOPPING_COUNT];
} PizzaMenu;

void menu_init(PizzaMenu *menu);
void menu_display(const PizzaMenu *menu);

/* Function arguments use zero-based indices. Invalid selections cost -1. */
double menu_calculate_price(const PizzaMenu *menu, int crust, int size, int topping);
/* Categories are 1 = crust, 2 = size, 3 = topping. Item indices start at 0. */
int menu_set_price(PizzaMenu *menu, int category, int index, double price);
int menu_set_name(PizzaMenu *menu, int category, int index, const char *name);
int menu_set_size(PizzaMenu *menu, int index, int inches);

int menu_save(const PizzaMenu *menu, const char *filename);
int menu_load(PizzaMenu *menu, const char *filename);
/* Startup variant. A missing file leaves the default menu in use. */
int menu_load_if_present(PizzaMenu *menu, const char *filename);

/* Shows choices and returns zero-based indices if all three are selected. */
int menu_choose_pizza(const PizzaMenu *menu, int *crust, int *size, int *topping);
void menu_customer_interface(const PizzaMenu *menu);
/* Called from the manager menu. Returns 1 when the menu was edited. */
int menu_manager_interface(PizzaMenu *menu);

#endif
