#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define INITIAL_INGREDIENT_COUNT 33
#define MAX_INGREDIENT_CAPACITY 1000000
#define DISH_COUNT 10
#define MAX_RECIPE_INGREDIENTS 6
#define LOW_STOCK_THRESHOLD 10
#define REFILL_TARGET 15
#define SERVICE_FEE_RATE 0.10
#define STAFF_PASSWORD "taltech1918"
#define MENU_FILE "menu.txt"
#define STOCK_FILE "stock.txt"
#define ORDER_HISTORY_FILE "order_history.txt"
#define ORDER_DISHES_MAX 300
#define ORDER_LINE_MAX 400

/*      REMOVE // TO ENABLE DEBUG MODE      */
#define DEBUG

#ifdef DEBUG

void writeDebugLog(const char *prefix, const char *msg,
                   const char *error) {
    FILE *file = fopen("debug.txt", "a");

    if (file == NULL) {
        perror("Failed to open debug.txt");
        return;
    }

    int result;

    if (error == NULL) {
        result = fprintf(file, "%s %s\n", prefix, msg);
    } else {
        result = fprintf(file, "%s %s: %s\n", prefix, msg, error);
    }

    if (result < 0) {
        perror("Failed to write debug log");
    }

    if (fclose(file) == EOF) {
        perror("Failed to close debug.txt");
    }
}

void debugLog(const char *msg) {
    printf("[DEBUG] %s\n", msg);
    writeDebugLog("[DEBUG]", msg, NULL);
}

void debugError(const char *msg) {
    int errorCode = errno;
    const char *error = strerror(errorCode);

    fprintf(stderr, "[DEBUG ERROR] %s: %s\n", msg, error);
    writeDebugLog("[DEBUG ERROR]", msg, error);
}

#define DEBUG_LOG(msg) debugLog(msg)
#define DEBUG_ERROR(msg) debugError(msg)

#else

#define DEBUG_LOG(msg) ((void)0)
#define DEBUG_ERROR(msg) ((void)0)

#endif

typedef enum {
    CLIENT_PORTAL = 1,
    STAFF_MANAGEMENT,
    EXIT_SYSTEM
} MainMenuOption;

typedef enum {
    RESERVE_TABLE = 1,
    WAREHOUSE,
    VIEW_ORDER_HISTORY,
    STAFF_BACK
} StaffMenuOption;

typedef enum {
    VIEW_STOCK = 1,
    RESTOCK_LOW_ITEMS,
    ADD_STOCK,
    ADD_INGREDIENT,
    WAREHOUSE_BACK
} WarehouseOption;

struct Food {
    char name[30];
    int cost;
    double serviceFee;
    double totalPaid;
};

struct Ingredient {
    char name[30];
    int cost;
    int quantity;
};

struct OrderRecord {
    char dishes[ORDER_DISHES_MAX];
    int totalItems;
    double dishPrice;
    double serviceFee;
    double totalPaid;
};

int readInt(int min, int max) {
    //For safe input handling
    int number;     //the entered number
    int ch;         //each character read from the keyboard
    int digit;      //a character converted into a digit
    int valid;
    int hasDigits;  //whether at least one digit was entered

    while (1) {
        number = 0;
        valid = 1;
        hasDigits = 0;

        while ((ch = getchar()) != '\n' && ch != EOF) {
            if (ch == '\r') {
                continue;
            }
            if (ch < '0' || ch > '9') {
                valid = 0;
            } else {
                hasDigits = 1;
                digit = ch - '0';

                if (number > max / 10 ||
                    (number == max / 10 && digit > max % 10)) {
                    valid = 0;
                } else {
                    number = number * 10 + digit;
                }
            }
        }

        if (ch == EOF && !hasDigits) {
            return -1;
        }

        if (valid && hasDigits && number >= min) {
            return number;
        }

        if (ch == EOF) {
            return -1;
        }

        DEBUG_LOG("Invalid integer input.");
        printf("Invalid input. Try again:\n> ");
    }
}

int readNonEmptyString(char *buffer, size_t bufferSize) {
    if (buffer == NULL || bufferSize < 2) {
        return 0;
    }

    while (1) {
        if (fgets(buffer, (int)bufferSize, stdin) == NULL) {
            return 0;
        }

        int tooLong = 0;
        int hasNewline = 0;
        for (int i = 0; buffer[i] != '\0'; i++) {
            if (buffer[i] == '\n') {
                hasNewline = 1;
            }
        }
        if (!hasNewline) {
            int ch = getchar();
            if (ch != '\n' && ch != EOF) {
                if (ch == '\r') {
                    ch = getchar();
                }
                if (ch != '\n' && ch != EOF) {
                    tooLong = 1;
                    while ((ch = getchar()) != '\n' && ch != EOF) {
                    }
                }
            }
        }

        if (tooLong) {
            DEBUG_LOG("String input exceeds the maximum allowed length.");
            printf("Invalid input. Name must be at most %zu characters. Try again:\n> ", bufferSize - 1);
            continue;
        }

        size_t len = strlen(buffer);
        while (len > 0 && (buffer[len - 1] == '\n' ||
                           buffer[len - 1] == '\r' ||
                           buffer[len - 1] == ' ' ||
                           buffer[len - 1] == '\t')) {
            buffer[--len] = '\0';
        }

        size_t start = 0;
        while (buffer[start] == ' ' || buffer[start] == '\t') {
            start++;
        }
        if (start > 0) {
            size_t i = 0;
            while (buffer[start + i] != '\0') {
                buffer[i] = buffer[start + i];
                i++;
            }
            buffer[i] = '\0';
        }

        if (buffer[0] != '\0') {
            return 1;
        }

        DEBUG_LOG("Empty string input.");
        printf("Invalid input. Name cannot be empty. Try again:\n> ");
    }
}

int isLowStock(const struct Ingredient *ingredient) {
    if (ingredient == NULL) {
        return 0;
    }
    return ingredient->quantity < LOW_STOCK_THRESHOLD;
}

int calculateRefill(
    const struct Ingredient *ingredient,
    int *quantityToAdd,
    int *totalCost
) {
    if (ingredient == NULL || quantityToAdd == NULL || totalCost == NULL) {
        return 0;
    }

    if (!isLowStock(ingredient)) {
        *quantityToAdd = 0;
        *totalCost = 0;
        return 1;
    }

    *quantityToAdd = REFILL_TARGET - ingredient->quantity;
    *totalCost = *quantityToAdd * ingredient->cost;

    return 1;
}

int canAffordPurchase(double budget, double cost) {
    return budget >= cost;
}

void buildOrderSummary(
    const struct Food *foods,
    const int *acceptedQuantities,
    int dishCount,
    char *summary,
    size_t summarySize
) {
    if (summary == NULL || summarySize == 0) {
        return;
    }

    summary[0] = '\0';
    if (foods == NULL || acceptedQuantities == NULL || dishCount <= 0) {
        return;
    }

    size_t used = 0;
    int firstItem = 1;

    for (int i = 0; i < dishCount; i++) {
        if (acceptedQuantities[i] <= 0) {
            continue;
        }

        char entry[64];
        int written;
        if (firstItem) {
            written = snprintf(entry, sizeof(entry), "%s x%d",
                               foods[i].name, acceptedQuantities[i]);
        } else {
            written = snprintf(entry, sizeof(entry), ", %s x%d",
                               foods[i].name, acceptedQuantities[i]);
        }

        if (written < 0) {
            continue;
        }

        size_t entryLen = strlen(entry);
        if (used + entryLen >= summarySize) {
            break;
        }

        strcpy(summary + used, entry);
        used += entryLen;
        firstItem = 0;
    }
}

int appendOrderRecord(const char *filePath, const struct OrderRecord *record) {
    if (filePath == NULL || record == NULL) {
        DEBUG_LOG("Invalid order record arguments.");
        return 0;
    }

    if (record->dishes[0] == '\0' ||
        record->totalItems <= 0 ||
        record->dishPrice <= 0.0 ||
        record->serviceFee < 0.0 ||
        record->totalPaid <= 0.0) {
        DEBUG_LOG("Invalid order record rejected.");
        return 0;
    }

    FILE *f = fopen(filePath, "a");
    if (f == NULL) {
        DEBUG_ERROR("fopen order history file failed");
        printf("\n  [Error] Could not open '%s' for writing.\n", filePath);
        return 0;
    }

    int writeResult = fprintf(f, "%s;%d;%.2f;%.2f;%.2f\n",
                              record->dishes,
                              record->totalItems,
                              record->dishPrice,
                              record->serviceFee,
                              record->totalPaid);

    int writeError = ferror(f);
    int closeResult = fclose(f);

    if (writeResult < 0 || writeError != 0) {
        DEBUG_ERROR("fprintf failed for order history file");
        printf("\n  [Error] Failed to save order record to '%s'.\n", filePath);
        return 0;
    }

    if (closeResult != 0) {
        DEBUG_ERROR("fclose failed for order history file");
        printf("\n  [Error] Failed to close '%s'.\n", filePath);
        return 0;
    }

    DEBUG_LOG("Order record appended to order history.");
    return 1;
}

int displayOrderHistory(const char *filePath) {
    if (filePath == NULL) {
        DEBUG_LOG("Invalid order history arguments.");
        return 0;
    }

    FILE *f = fopen(filePath, "r");
    if (f == NULL) {
        if (errno == ENOENT) {
            DEBUG_LOG("Order history file not found.");
        } else {
            DEBUG_ERROR("fopen order history file for reading failed");
        }
        printf("\n  [!] No saved order history records exist (%s not found).\n", filePath);
        return 0;
    }

    char line[ORDER_LINE_MAX];
    int recordCount = 0;
    int headerPrinted = 0;

    while (fgets(line, (int)sizeof(line), f) != NULL) {
        int hasNewline = 0;
        for (size_t i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n') {
                hasNewline = 1;
                break;
            }
        }

        if (!hasNewline && !feof(f)) {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            printf("\n  [!] Skipping overlong line in '%s'.\n", filePath);
            continue;
        }

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            continue;
        }

        struct OrderRecord record;
        char extra = '\0';
        int parsed = sscanf(line, "%299[^;];%d;%lf;%lf;%lf %c",
                            record.dishes,
                            &record.totalItems,
                            &record.dishPrice,
                            &record.serviceFee,
                            &record.totalPaid,
                            &extra);

        if (parsed != 5 ||
            record.totalItems <= 0 ||
            record.dishPrice <= 0.0 ||
            record.serviceFee < 0.0 ||
            record.totalPaid <= 0.0) {
            printf("\n  [!] Skipping malformed record in '%s'.\n", filePath);
            continue;
        }

        if (!headerPrinted) {
            printf("\n  +------------------------------------------------------------------+\n");
            printf("  |                          ORDER HISTORY                           |\n");
            printf("  +------------------------------------------------------------------+\n");
            headerPrinted = 1;
        }

        recordCount++;
        printf("  [%d] Dishes: %s\n", recordCount, record.dishes);
        printf("      Items: %d | Dish Price: %.2f EUR | Fee: %.2f EUR | Total: %.2f EUR\n",
               record.totalItems,
               record.dishPrice,
               record.serviceFee,
               record.totalPaid);
    }

    int readError = ferror(f);
    int closeResult = fclose(f);

    if (readError != 0) {
        DEBUG_ERROR("reading order history file failed");
        printf("\n  [Error] Failed while reading '%s'.\n", filePath);
        return 0;
    }

    if (closeResult != 0) {
        DEBUG_ERROR("fclose failed for order history file");
        printf("\n  [Error] Failed while closing '%s'.\n", filePath);
        return 0;
    }

    if (recordCount == 0) {
        printf("\n  [!] No saved order history records exist.\n");
        return 1;
    }

    printf("  --------------------------------------------------------------------\n");
    printf("  * Total saved orders: %d\n", recordCount);
    DEBUG_LOG("Order history displayed.");
    return 1;
}

struct Ingredient *createIngredientArray(int capacity) {
    if (capacity <= 0) {
        DEBUG_LOG("Invalid ingredient capacity.");
        return NULL;
    }

    struct Ingredient *arr =
        calloc(capacity, sizeof(struct Ingredient));

    if (arr == NULL) {
        DEBUG_ERROR("calloc failed");
    } else {
        DEBUG_LOG("Memory allocated successfully.");
    }

    return arr;
}

void initIngredientArray(struct Ingredient *ingredients, int count) {
    const struct Ingredient defaults[INITIAL_INGREDIENT_COUNT] = {
        {"Steak Meat", 16, 7},
        {"Potatoes", 2, 18},
        {"Vegetables", 3, 16},
        {"Salmon Fillet", 14, 14},
        {"Lemon", 1, 20},
        {"Butter", 2, 10},
        {"Rice", 2, 18},
        {"Asparagus", 4, 12},
        {"Chicken Breast", 10, 8},
        {"Herb Sauce", 2, 12},
        {"Shrimp", 13, 14},
        {"Garlic", 1, 16},
        {"Pasta", 4, 17},
        {"Mushroom", 4, 7},
        {"Parmesan", 3, 12},
        {"Cream", 3, 14},
        {"Ginger Sauce", 2, 12},
        {"Noodles", 3, 16},
        {"White Fish Fillet", 12, 13},
        {"Herbs", 2, 15},
        {"Green Beans", 3, 12},
        {"Beef Meat", 15, 14},
        {"Carrot", 2, 17},
        {"Gravy", 2, 12},
        {"Beef Patty", 9, 15},
        {"Cheese", 2, 18},
        {"Lettuce", 1, 16},
        {"Tomato", 2, 17},
        {"Fries", 3, 15},
        {"Mozzarella", 5, 14},
        {"Basil", 1, 12},
        {"Burger Bun", 1, 15},
        {"Pizza Dough", 2, 15}
    };

    if (ingredients == NULL || count <= 0) {
        return;
    }

    int limit = INITIAL_INGREDIENT_COUNT;
    if (count < INITIAL_INGREDIENT_COUNT) {
        limit = count;
    }
    for (int i = 0; i < limit; i++) {
        strcpy(ingredients[i].name, defaults[i].name);
        (*(ingredients + i)).cost = defaults[i].cost;
        (ingredients + i)->quantity = defaults[i].quantity;
    }
}

void displayIngredientArray(const struct Ingredient *ingredients, int count) {
    if (ingredients == NULL || count <= 0) {
        printf("\n  [!] No stored ingredients to display.\n");
        return;
    }

    printf("\n  +--------------------------------------------------------+\n");
    printf("  |                CURRENT WAREHOUSE STOCK                 |\n");
    printf("  +--------------------------------------------------------+\n");
    printf("  %s %s %s %s %s\n", "No.", "Ingredient", "Cost (EUR)", "Qty", "Status");
    printf("  ----------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        const struct Ingredient *item = ingredients + i;
        const char *status = "[v]";
        if (isLowStock(item)) {
            status = "[!]";
        }
        printf("  [%d] %s %d %d %s\n",
               i + 1,
               ingredients[i].name,
               (*(ingredients + i)).cost,
               item->quantity,
               status);
    }
}

int doubleIngredientArray(struct Ingredient **ingredients, int currentCapacity) {
    if (ingredients == NULL || *ingredients == NULL || currentCapacity <= 0) {
        DEBUG_LOG("Invalid array resizing arguments.");
        return -1;
    }
    if (currentCapacity > MAX_INGREDIENT_CAPACITY / 2) {
        DEBUG_LOG("Maximum ingredient capacity reached.");
        return -1;
    }
    int newCapacity = currentCapacity * 2;
    struct Ingredient *temporary =
        realloc(*ingredients, newCapacity * sizeof(*temporary));

    if (temporary != NULL) {
        *ingredients = temporary;
        DEBUG_LOG("Array resized successfully.");
        return newCapacity;
    }
    DEBUG_ERROR("realloc failed");
    return -1;
}

int loadStock(struct Ingredient **ingredients, int *capacity) {
    if (ingredients == NULL || *ingredients == NULL || capacity == NULL) {
        DEBUG_LOG("Invalid stock loading arguments.");
        return -1;
    }

    FILE *f = fopen(STOCK_FILE, "r");
    if (f == NULL) {
        if (errno == ENOENT) {
            DEBUG_LOG("Stock file not found; default ingredients are used.");
            return 0;
        }
        DEBUG_ERROR("fopen stock.txt failed");
        return -1;
    }

    char line[128];
    int count = 0;
    int valid = 1;

    while (fgets(line, (int)sizeof(line), f) != NULL) {
        int hasNewline = 0;
        char extra = '\0';
        struct Ingredient item;
        int cost = 0;
        int quantity = 0;

        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n') {
                hasNewline = 1;
                break;
            }
        }

        if (!hasNewline && !feof(f)) {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            valid = 0;
            break;
        }

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            valid = 0;
            break;
        }

        int parsed = sscanf(line, "%29[^|]|%d|%d %c",
                            item.name, &cost, &quantity, &extra);

        if (parsed != 3) {
            valid = 0;
            break;
        }

        item.name[29] = '\0';
        size_t nameLen = strlen(item.name);
        if (nameLen == 0 || item.name[0] == ' ' || item.name[nameLen - 1] == ' ') {
            valid = 0;
            break;
        }

        if (cost <= 0 || cost > 1000 || quantity < 0 || quantity > 1000000) {
            valid = 0;
            break;
        }

        if (count < INITIAL_INGREDIENT_COUNT &&
            strcmp(item.name, (*ingredients)[count].name) != 0) {
            valid = 0;
            break;
        }

        if (count >= *capacity) {
            int newCapacity = doubleIngredientArray(ingredients, *capacity);
            if (newCapacity == -1) {
                valid = 0;
                break;
            }
            *capacity = newCapacity;
        }

        item.cost = cost;
        item.quantity = quantity;
        (*ingredients)[count] = item;
        count++;
    }

    int readError = ferror(f);
    int closeResult = fclose(f);

    if (readError != 0) {
        DEBUG_ERROR("reading stock.txt failed");
        return -1;
    }

    if (closeResult == EOF) {
        DEBUG_ERROR("fclose failed for stock.txt");
        return -1;
    }

    if (!valid) {
        DEBUG_LOG("Invalid stock file rejected.");
        return -1;
    }

    if (count < INITIAL_INGREDIENT_COUNT) {
        DEBUG_LOG("Stock file has too few ingredients; rejected.");
        return -1;
    }

    DEBUG_LOG("Stock loaded from stock.txt.");
    return count;
}

int saveStock(const struct Ingredient *ingredients, int count) {
    if (ingredients == NULL || count <= 0) {
        DEBUG_LOG("Invalid stock saving arguments.");
        return 0;
    }

    FILE *f = fopen(STOCK_FILE, "w");
    if (f == NULL) {
        DEBUG_ERROR("fopen stock.txt for writing failed");
        printf("Could not save stock to %s\n", STOCK_FILE);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        if (fprintf(f, "%s|%d|%d\n",
                    ingredients[i].name,
                    ingredients[i].cost,
                    ingredients[i].quantity) < 0) {
            DEBUG_ERROR("fprintf failed for stock.txt");
            fclose(f);
            printf("Could not save stock to %s\n", STOCK_FILE);
            return 0;
        }
    }

    if (ferror(f) != 0) {
        DEBUG_ERROR("write error on stock.txt");
        fclose(f);
        printf("Could not save stock to %s\n", STOCK_FILE);
        return 0;
    }

    if (fclose(f) == EOF) {
        DEBUG_ERROR("fclose failed for stock.txt");
        printf("Could not save stock to %s\n", STOCK_FILE);
        return 0;
    }

    DEBUG_LOG("Stock saved successfully.");
    return 1;
}

int createDefaultMenuFile(void) {
    const char names[DISH_COUNT][30] = {
        "Grilled Steak",
        "Pan-Seared Salmon",
        "Roast Chicken",
        "Garlic Butter Shrimp",
        "Creamy Mushroom Pasta",
        "Vegetable Stir-Fry",
        "Baked White Fish",
        "Beef Pot Roast",
        "Classic Cheeseburger",
        "Margherita Pizza"
    };
    int costs[DISH_COUNT] = {42, 35, 30, 33, 26, 23, 31, 37, 22, 24};

    FILE *f = fopen(MENU_FILE, "w");
    if (f == NULL) {
        DEBUG_ERROR("fopen menu.txt for writing failed");
        return 0;
    }

    for (int i = 0; i < DISH_COUNT; i++) {
        if (fprintf(f, "%s|%d\n", names[i], costs[i]) < 0) {
            DEBUG_ERROR("fprintf failed for menu.txt");
            fclose(f);
            return 0;
        }
    }

    if (ferror(f) != 0) {
        DEBUG_ERROR("write error on menu.txt");
        fclose(f);
        return 0;
    }

    if (fclose(f) == EOF) {
        DEBUG_ERROR("fclose failed for menu.txt");
        return 0;
    }

    DEBUG_LOG("Default menu file created.");
    return 1;
}

int loadMenu(struct Food foods[], int capacity) {
    if (foods == NULL || capacity < DISH_COUNT) {
        DEBUG_LOG("Invalid menu loading arguments.");
        return 0;
    }

    FILE *f = fopen(MENU_FILE, "r");
    if (f == NULL) {
        if (errno == ENOENT) {
            DEBUG_LOG("Menu file menu.txt not found.");
            if (!createDefaultMenuFile()) {
                return 0;
            }
            f = fopen(MENU_FILE, "r");
            if (f == NULL) {
                DEBUG_ERROR("fopen menu.txt failed");
                return 0;
            }
        } else {
            DEBUG_ERROR("fopen menu.txt failed");
            return 0;
        }
    }

    char line[128];
    int count = 0;
    int valid = 1;

    while (fgets(line, (int)sizeof(line), f) != NULL) {
        int hasNewline = 0;
        char extra = '\0';
        char name[30];
        int cost = 0;

        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n') {
                hasNewline = 1;
                break;
            }
        }

        if (!hasNewline && !feof(f)) {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            valid = 0;
            break;
        }

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            continue;
        }

        int parsed = sscanf(line, "%29[^|]|%d %c", name, &cost, &extra);

        if (parsed != 2) {
            valid = 0;
            break;
        }

        name[29] = '\0';
        size_t nameLen = strlen(name);
        if (nameLen == 0 || name[0] == ' ' || name[nameLen - 1] == ' ') {
            valid = 0;
            break;
        }

        if (cost <= 0 || cost > 1000 || count >= capacity) {
            valid = 0;
            break;
        }

        strcpy(foods[count].name, name);
        foods[count].cost = cost;
        foods[count].serviceFee = 0.0;
        foods[count].totalPaid = 0.0;
        count++;
    }

    int readError = ferror(f);
    int closeResult = fclose(f);

    if (readError != 0) {
        DEBUG_ERROR("reading menu.txt failed");
        return 0;
    }

    if (closeResult == EOF) {
        DEBUG_ERROR("fclose failed for menu.txt");
        return 0;
    }

    if (!valid || count != DISH_COUNT) {
        DEBUG_LOG("Invalid menu file rejected.");
        return 0;
    }

    DEBUG_LOG("Menu loaded from menu.txt.");
    return count;
}

void showMenu() {
    printf("\n\n\n\n\n");
    printf("+----------------------------------+\n");
    printf("|        TALTECH RESTAURANT        |\n");
    printf("+----------------------------------+\n");
    printf("[1] Client Portal\n");
    printf("[2] Staff Management\n");
    printf("[3] Exit System\n");
    printf("\nChoose an option:\n> ");
}

void clientReservation() {
    printf("\n\n\n\n\n\n\n\n\n");
    printf("  +----------------------------------+\n");
    printf("  |        CLIENT RESERVATION        |\n");
    printf("  +----------------------------------+\n");
    printf("  Does the client have a reservation?\n");
    printf("    [1] Yes                          \n");
    printf("    [2] No                           \n");
    printf("\n\n\n\nChoose an option:\n> ");
}

void tableAvailability() {
    printf("\n\n\n\n\n\n\n\n\n");
    printf("  +----------------------------------+\n");
    printf("  |        TABLE AVAILABILITY        |\n");
    printf("  +----------------------------------+\n");
    printf("  Is a table available right now?    \n");
    printf("    [1] Yes                          \n");
    printf("    [2] No                           \n");
    printf("\n\n\n\nChoose an option:\n> ");
}

void foodMenu(const struct Food *foods, int dishCount) {
    printf("  +----------------------------------------------------------------------+\n");
    printf("  |                              FOOD MENU                               |\n");
    printf("  +----------------------------------------------------------------------+\n");

    if (foods == NULL || dishCount <= 0) {
        printf("  |  The food menu is not available.                                     |\n");
        printf("  +----------------------------------------------------------------------+\n");
        return;
    }

    for (int i = 0; i < dishCount; i += 2) {
        if (i + 1 < dishCount) {
            printf("  [%d] %-21s - %d EUR  |  [%d] %-20s- %d EUR\n",
                   i + 1, foods[i].name, foods[i].cost,
                   i + 2, foods[i + 1].name, foods[i + 1].cost);
        } else {
            printf("  [%d] %-21s - %d EUR\n", i + 1, foods[i].name, foods[i].cost);
        }
    }

    printf("  +----------------------------------------------------------------------+\n");
}

void staffSystem() {
    printf("\n\n\n\n\n\n\n\n\n");
    printf("  +----------------------------------+\n");
    printf("  |           STAFF SYSTEM           |\n");
    printf("  +----------------------------------+\n");
    printf("    [1] Reserve a table for tomorrow \n");
    printf("    [2] Warehouse                    \n");
    printf("    [3] View Order History           \n");
    printf("    [4] Back to Main Menu            \n");
    printf("\n\n\n\nChoose an option:\n> ");
}

void warehouseMenu() {
    printf("\n  +----------------------------------+\n");
    printf("  |          WAREHOUSE MENU          |\n");
    printf("  +----------------------------------+\n");
    printf("    [1] View Warehouse Stock\n");
    printf("    [2] Restock Low Items (< %d)\n", LOW_STOCK_THRESHOLD);
    printf("    [3] Add Stock to an Ingredient\n");
    printf("    [4] Add New Ingredient\n");
    printf("    [5] Back to Main Menu\n");
    printf("\nChoose an option:\n> ");
}

int main() {
    DEBUG_LOG("Restaurant system started.");

    MainMenuOption role;
    int staffRole;
    int running = 1;
    int eofReached = 0;

    int ingredientCapacity = INITIAL_INGREDIENT_COUNT;
    int ingredientCount = INITIAL_INGREDIENT_COUNT;

    struct Ingredient *ingredients = createIngredientArray(ingredientCapacity);
    if (ingredients == NULL) {
        printf("[Error] Failed to allocate memory for ingredients.\n");
        return 1;
    }
    initIngredientArray(ingredients, ingredientCount);
    DEBUG_LOG("Ingredients initialized successfully.");

    int stockFileUsable = 1;
    int loadedStockCount = loadStock(&ingredients, &ingredientCapacity);
    if (loadedStockCount > 0) {
        ingredientCount = loadedStockCount;
    } else if (loadedStockCount == 0) {
        DEBUG_LOG("Default ingredients kept.");
    } else {
        stockFileUsable = 0;
        initIngredientArray(ingredients, ingredientCount);
        DEBUG_LOG("Invalid stock file rejected; default ingredients restored.");
        printf("\n  [!] Warning: %s could not be loaded. Default ingredients are used.\n", STOCK_FILE);
        printf("      The existing stock file is left unchanged and is not overwritten.\n");
    }

    const int dishIngredients[DISH_COUNT * MAX_RECIPE_INGREDIENTS] = {
        0, 1, 2, -1, -1, -1,
        3, 4, 5, 6, 7, -1,
        8, 9, 1, -1, -1, -1,
        10, 11, 5, 6, -1, -1,
        12, 13, 14, 15, -1, -1,
        2, 16, 17, -1, -1, -1,
        18, 4, 19, 20, -1, -1,
        21, 22, 1, 23, -1, -1,
        24, 25, 26, 27, 28, 31,
        29, 27, 30, 32, -1, -1
    };

    double dailyRevenue = 0.0;
    double budget = 500.0;
    int confirm;
    int continueDay = 1;
    int reservedTables[3] = {0, 0, 0};

    struct Food foods[DISH_COUNT];
    for (int i = 0; i < DISH_COUNT; i++) {
        foods[i].name[0] = '\0';
        foods[i].cost = 0;
        foods[i].serviceFee = 0.0;
        foods[i].totalPaid = 0.0;
    }

    int menuReady = loadMenu(foods, DISH_COUNT);
    if (!menuReady) {
        printf("\n  [!] Warning: The food menu could not be loaded from %s.\n", MENU_FILE);
        printf("      Client ordering is not possible until the menu file is fixed.\n");
    }

    while (running == 1) {
        showMenu();
        int input = readInt(CLIENT_PORTAL, EXIT_SYSTEM);
        if (input == -1) {
            eofReached = 1;
            break;
        }
        role = (MainMenuOption)input;

        switch (role) {
            case CLIENT_PORTAL: {
                int reservation;
                int availableTable = 2;
                int foodChoice;
                double orderCost = 0.0;
                double orderServiceFee = 0.0;
                double orderTotal = 0.0;
                int dishQuantities[DISH_COUNT] = {0};
                int acceptedQuantities[DISH_COUNT] = {0};
                int acceptedItems = 0;

                DEBUG_LOG("Client portal opened.");
                if (!menuReady) {
                    DEBUG_LOG("Client ordering blocked; menu not loaded.");
                    printf("\n  [Error] The food menu is not available. Ordering is not possible.\n");
                    break;
                }
                clientReservation();
                reservation = readInt(1, 2);
                if (reservation == -1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }

                if (reservation != 1) {
                    tableAvailability();
                    availableTable = readInt(1, 2);
                    if (availableTable == -1) {
                        eofReached = 1;
                        running = 0;
                        break;
                    }
                }

                if (reservation != 1 && availableTable != 1) {
                    DEBUG_LOG("No available tables.");
                    printf("\n  [!] Notice: No table is available at the moment. Returning to main menu...\n");
                    break;
                }

                printf("\n  * Success: The client is seated.\n");
                DEBUG_LOG("Client seated successfully.");
                printf("  * The waiter presents the culinary menu.\n\n");

                foodMenu(foods, menuReady);

                while (1) {
                    printf("\nChoose a dish [1-10], or 0 to finish:\n> ");
                    foodChoice = readInt(0, DISH_COUNT);
                    if (foodChoice == -1) {
                        eofReached = 1;
                        running = 0;
                        break;
                    }
                    if (foodChoice == 0) {
                        break;
                    }
                    dishQuantities[foodChoice - 1]++;
                    printf("  Added to order: %s\n", foods[foodChoice - 1].name);
                }
                if (eofReached) {
                    break;
                }

                printf("\n  [Press 1 to check ingredients for the whole order]:\n> ");
                confirm = readInt(1, 1);
                if (confirm == -1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }

                for (foodChoice = 1; foodChoice <= DISH_COUNT && !eofReached; foodChoice++) {
                    int dishIdx = foodChoice - 1;

                    for (int serving = 0;
                         serving < dishQuantities[dishIdx] && !eofReached;
                         serving++) {
                        int totalCost = 0;
                        int hasIngredients = 1;

                        printf("\n  > Waiter writes [ %s] on order slip.\n", foods[dishIdx].name);
                        printf("\n  > Order transmitted to the kitchen chef.\n");
                        printf("\n  [Ingredient Inventory Check Status]\n");

                        foods[dishIdx].serviceFee = foods[dishIdx].cost * SERVICE_FEE_RATE;
                        foods[dishIdx].totalPaid = foods[dishIdx].cost + foods[dishIdx].serviceFee;

                        for (int r = 0; r < MAX_RECIPE_INGREDIENTS; r++) {
                            int ingIdx = dishIngredients[dishIdx * MAX_RECIPE_INGREDIENTS + r];
                            if (ingIdx == -1) {
                                break;
                            }
                            const struct Ingredient *item = ingredients + ingIdx;
                            int quantityToAdd = 0;
                            int refillCost = 0;

                            calculateRefill(item, &quantityToAdd, &refillCost);

                            int low = quantityToAdd > 0;
                            if (low) {
                                hasIngredients = 0;
                                totalCost += refillCost;
                            }
                            const char *stockStatus = "[v]";
                            if (low) {
                                stockStatus = "[!]";
                            }
                            printf("  - %s %s %d/%d\n",
                                   ingredients[ingIdx].name,
                                   stockStatus,
                                   item->quantity,
                                   LOW_STOCK_THRESHOLD);
                        }

                        if (hasIngredients == 0) {
                            DEBUG_LOG("Low ingredient stock detected.");
                            printf("\n  [!] Stock below minimum level. Restocking required\n");
                            printf("  > Administrator calculated supplier cost: %d EUR\n", totalCost);

                            if (!canAffordPurchase(budget, (double)totalCost)) {
                                DEBUG_LOG("Insufficient budget for restocking.");
                                printf("  [!] Not enough money to buy ingredients.\n");
                                continue;
                            }

                            printf("  [Press 1 to confirm paying the supplier]:\n> ");
                            confirm = readInt(1, 1);
                            if (confirm == -1) {
                                eofReached = 1;
                                running = 0;
                                break;
                            }

                            printf("  > Administrator pays supplier: %d EUR\n", totalCost);
                            budget -= totalCost;
                            DEBUG_LOG("Supplier payment completed.");

                            for (int r = 0; r < MAX_RECIPE_INGREDIENTS; r++) {
                                int ingIdx = dishIngredients[dishIdx * MAX_RECIPE_INGREDIENTS + r];

                                if (ingIdx == -1) {
                                    break;
                                }

                                int quantityToAdd = 0;
                                int refillCost = 0;

                                calculateRefill(ingredients + ingIdx,
                                                &quantityToAdd,
                                                &refillCost);

                                if (quantityToAdd > 0) {
                                    (ingredients + ingIdx)->quantity += quantityToAdd;
                                }
                            }
                        }

                        for (int r = 0; r < MAX_RECIPE_INGREDIENTS; r++) {
                            int ingIdx = dishIngredients[dishIdx * MAX_RECIPE_INGREDIENTS + r];
                            if (ingIdx == -1) {
                                break;
                            }
                            ingredients[ingIdx].quantity--;
                        }

                        orderCost += foods[dishIdx].cost;
                        orderServiceFee += foods[dishIdx].serviceFee;
                        orderTotal += foods[dishIdx].totalPaid;
                        acceptedQuantities[dishIdx]++;
                        acceptedItems++;

                        printf("\n  Added: %s\n", foods[dishIdx].name);
                        printf("  Current order total: %.2f EUR\n", orderTotal);
                    }
                }

                if (eofReached) {
                    break;
                }

                if (orderCost == 0.0) {
                    printf("\n  No dishes ordered. Returning to main menu...\n");
                    break;
                }

                printf("\n  * Ingredient checks finished for the whole order.\n");

                printf("  [Press 1 to confirm cooking & serving]:\n> ");
                confirm = readInt(1, 1);
                if (confirm == -1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }

                printf("  * Chef starts cooking the whole order...\n");
                printf("  * Food is ready! Waiter brings the order to the table.\n");
                DEBUG_LOG("Order preparation completed.");

                printf("  +---------------------------------------------------+\n");
                printf("  |                   BILL & PAYMENT                  |\n");
                printf("  +---------------------------------------------------+\n");
                printf("  | Dish Price:  %10.2f EUR%23s|\n", orderCost, "");
                printf("  | Service Fee: %10.2f EUR%23s|\n", orderServiceFee, "");
                printf("  | TOTAL PAID:  %10.2f EUR%23s|\n", orderTotal, "");
                printf("  +---------------------------------------------------+\n");

                printf("  [Press 1 to confirm payment]:\n> ");
                confirm = readInt(1, 1);
                if (confirm == -1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }

                if (confirm == 1) {
                    budget += orderTotal;
                    dailyRevenue += orderTotal;
                    DEBUG_LOG("Client payment completed.");

                    struct OrderRecord orderRecord;
                    buildOrderSummary(foods, acceptedQuantities, DISH_COUNT,
                                      orderRecord.dishes, sizeof(orderRecord.dishes));
                    orderRecord.totalItems = acceptedItems;
                    orderRecord.dishPrice = orderCost;
                    orderRecord.serviceFee = orderServiceFee;
                    orderRecord.totalPaid = orderTotal;

                    if (appendOrderRecord(ORDER_HISTORY_FILE, &orderRecord)) {
                        printf("\n  * Order saved to %s.\n", ORDER_HISTORY_FILE);
                        DEBUG_LOG("Completed order saved to order history.");
                    } else {
                        printf("  [!] Accepted payment and stock updates were kept in memory.\n");
                    }
                }

                printf("\n  * Current Daily Revenue: %.2f EUR\n", dailyRevenue);
                printf("  (Balance: %.2f EUR)\n", budget);

                printf("\n  Do you want to continue to the next client?\n");
                printf("    [1] Yes\n");
                printf("    [2] No (End Day)\n");
                printf("Choose an option:\n> ");
                continueDay = readInt(1, 2);
                if (continueDay == -1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }

                if (continueDay != 1) {
                    running = 0;
                }
                break;
            }

            case STAFF_MANAGEMENT: {
                char passwordAnswer[30];
                int ch;

                DEBUG_LOG("Staff portal opened.");
                printf("\nEnter the Staff Password:\n> ");
                if (scanf("%29s", passwordAnswer) != 1) {
                    eofReached = 1;
                    running = 0;
                    break;
                }
                int passwordTooLong = 0;
                int passwordLength = (int)strlen(passwordAnswer);
                while ((ch = getchar()) != '\n' && ch != EOF) {
                    if (passwordLength == 29 && ch != ' ' && ch != '\t' && ch != '\r') {
                        passwordTooLong = 1;
                    }
                }

                if (passwordTooLong) {
                    printf("\n  [Error] Password must be at most 29 characters.\n");
                    break;
                }

                if (strcmp(passwordAnswer, STAFF_PASSWORD) == 0) {
                    DEBUG_LOG("Staff authentication successful.");
                    staffSystem();
                    staffRole = readInt(RESERVE_TABLE, STAFF_BACK);
                    if (staffRole == -1) {
                        eofReached = 1;
                        running = 0;
                        break;
                    }

                    switch (staffRole) {
                        case RESERVE_TABLE: {
                            int t;
                            printf("\nEnter table number to reserve [1-3]:\n> ");
                            t = readInt(1, 3);
                            if (t == -1) {
                                eofReached = 1;
                                running = 0;
                                break;
                            }
                            if (reservedTables[t - 1] == 1) {
                                DEBUG_LOG("Attempt to reserve an already reserved table.");
                                printf("\n  [!] Table %d is already reserved.\n", t);
                            } else {
                                reservedTables[t - 1] = 1;
                                printf("\n  * Table %d reserved for tomorrow.\n", t);
                                DEBUG_LOG("Table reserved successfully.");
                            }

                            printf("\n[Press 1 to return to the main menu]:\n> ");
                            confirm = readInt(1, 1);
                            if (confirm == -1) {
                                eofReached = 1;
                                running = 0;
                                break;
                            }
                            break;
                        }

                        case WAREHOUSE: {
                            int warehouseRunning = 1;
                            int warehouseChoice;

                            DEBUG_LOG("Warehouse opened.");
                            while (warehouseRunning == 1) {
                                warehouseMenu();
                                warehouseChoice = readInt(VIEW_STOCK, WAREHOUSE_BACK);
                                if (warehouseChoice == -1) {
                                    eofReached = 1;
                                    running = 0;
                                    break;
                                }

                                if (warehouseChoice == VIEW_STOCK) {
                                    displayIngredientArray(ingredients, ingredientCount);
                                    DEBUG_LOG("Warehouse stock viewed.");
                                    printf("\n  * Stored ingredients: %d | Allocated capacity: %d\n",
                                           ingredientCount, ingredientCapacity);
                                } else if (warehouseChoice == RESTOCK_LOW_ITEMS) {
                                    int totalRestockCost = 0;

                                    for (int i = 0; i < ingredientCount; i++) {
                                        int quantityToAdd = 0;
                                        int refillCost = 0;

                                        calculateRefill(ingredients + i, &quantityToAdd, &refillCost);
                                        totalRestockCost += refillCost;
                                    }

                                    if (totalRestockCost == 0) {
                                        DEBUG_LOG("No ingredients require restocking.");
                                        printf("\n  * Nothing to restock!\n");
                                    } else if (!canAffordPurchase(budget, (double)totalRestockCost)) {
                                        DEBUG_LOG("Insufficient budget for restocking.");
                                        printf("\n  [Error] Not enough cash! Needed: %d EUR, Available: %.2f EUR\n",
                                               totalRestockCost, budget);
                                    } else {
                                        for (int i = 0; i < ingredientCount; i++) {
                                            struct Ingredient *item = ingredients + i;
                                            int quantityToAdd = 0;
                                            int refillCost = 0;
                                            calculateRefill(item, &quantityToAdd, &refillCost);

                                            if (quantityToAdd > 0) {
                                                printf("  - %s: %d -> %d\n",
                                                       item->name,
                                                       item->quantity,
                                                       item->quantity + quantityToAdd);

                                                item->quantity += quantityToAdd;
                                            }
                                        }

                                        budget -= totalRestockCost;
                                        DEBUG_LOG("Ingredients restocked successfully.");

                                        printf("\n  Total Bill: %d EUR\n", totalRestockCost);
                                        printf("  Remaining Balance: %.2f EUR\n", budget);
                                    }
                                } else if (warehouseChoice == ADD_STOCK) {
                                    int itemChoice;
                                    int addAmount;
                                    double billCost;

                                    printf("\nEnter ingredient number [1-%d]:\n> ", ingredientCount);
                                    itemChoice = readInt(1, ingredientCount);
                                    if (itemChoice == -1) {
                                        eofReached = 1;
                                        running = 0;
                                        break;
                                    }

                                    printf("Enter quantity to add [1-1000]:\n> ");
                                    addAmount = readInt(1, 1000);
                                    if (addAmount == -1) {
                                        eofReached = 1;
                                        running = 0;
                                        break;
                                    }

                                    struct Ingredient *selected = ingredients + (itemChoice - 1);
                                    billCost = (double)addAmount * selected->cost;

                                    if (!canAffordPurchase(budget, billCost)) {
                                        DEBUG_LOG("Insufficient budget for adding stock.");
                                        printf("\n  [Error] Not enough cash!\n");
                                    } else {
                                        selected->quantity += addAmount;
                                        budget -= billCost;
                                        DEBUG_LOG("Stock added successfully.");

                                        printf("\n  * %s is now: %d\n",
                                               selected->name,
                                               selected->quantity);
                                        printf("  Total Bill: %.2f EUR\n", billCost);
                                        printf("  Remaining Balance: %.2f EUR\n", budget);
                                    }
                                } else if (warehouseChoice == ADD_INGREDIENT) {
                                    char newName[30];
                                    int newCost;
                                    int newQty;

                                    while (1) {
                                        printf("\nEnter new ingredient name (max 29 chars):\n> ");
                                        if (!readNonEmptyString(newName, sizeof(newName))) {
                                            eofReached = 1;
                                            running = 0;
                                            break;
                                        }

                                        if (strchr(newName, '|') != NULL) {
                                            DEBUG_LOG("Ingredient name rejected: it contains '|'.");
                                            printf("\n  [Error] The name cannot contain '|' because it separates fields in %s.\n",
                                                   STOCK_FILE);
                                            printf("  Please enter another name.\n");
                                            continue;
                                        }

                                        break;
                                    }

                                    if (eofReached) {
                                        break;
                                    }

                                    printf("Enter wholesale unit cost in EUR [1-1000]:\n> ");
                                    newCost = readInt(1, 1000);
                                    if (newCost == -1) {
                                        eofReached = 1;
                                        running = 0;
                                        break;
                                    }

                                    printf("Enter initial stock quantity [0-1000]:\n> ");
                                    newQty = readInt(0, 1000);
                                    if (newQty == -1) {
                                        eofReached = 1;
                                        running = 0;
                                        break;
                                    }

                                    if (ingredientCount >= ingredientCapacity) {
                                        printf("\n  * Capacity reached (%d/%d). Doubling dynamic ingredient array...\n",
                                               ingredientCount, ingredientCapacity);
                                        int newCapacity = doubleIngredientArray(&ingredients, ingredientCapacity);
                                        if (newCapacity == -1) {
                                            printf("  [Error] Failed to resize ingredient array. Existing %d records preserved.\n",
                                                   ingredientCount);
                                        } else {
                                            ingredientCapacity = newCapacity;
                                            printf("  * Array resized safely using realloc: new capacity is %d.\n",
                                                   ingredientCapacity);
                                        }
                                    }

                                    if (ingredientCount < ingredientCapacity) {
                                        struct Ingredient *newItem = ingredients + ingredientCount;
                                        strcpy(newItem->name, newName);
                                        (*(ingredients + ingredientCount)).cost = newCost;
                                        newItem->quantity = newQty;
                                        ingredientCount++;

                                        printf("\n  * Added ingredient [%d]: %s (Cost: %d EUR, Qty: %d)\n",
                                               ingredientCount,
                                               ingredients[ingredientCount - 1].name,
                                               (*(ingredients + ingredientCount - 1)).cost,
                                               newItem->quantity);
                                        printf("  * Stored ingredients: %d | Allocated capacity: %d\n",
                                               ingredientCount, ingredientCapacity);
                                        DEBUG_LOG("New ingredient added successfully.");
                                    }
                                } else if (warehouseChoice == WAREHOUSE_BACK) {
                                    printf("\n  > Returning to Main Menu...\n");
                                    DEBUG_LOG("Warehouse closed.");
                                    warehouseRunning = 0;
                                }

                                if (warehouseRunning == 1 && !eofReached) {
                                    printf("\n[Press 1 to continue]:\n> ");
                                    confirm = readInt(1, 1);
                                    if (confirm == -1) {
                                        eofReached = 1;
                                        running = 0;
                                        break;
                                    }
                                }
                            }
                            break;
                        }

                        case VIEW_ORDER_HISTORY:
                            displayOrderHistory(ORDER_HISTORY_FILE);

                            printf("\n[Press 1 to return to the main menu]:\n> ");
                            confirm = readInt(1, 1);
                            if (confirm == -1) {
                                eofReached = 1;
                                running = 0;
                                break;
                            }
                            break;

                        case STAFF_BACK:
                            printf("\n  > Returning to Main Menu...\n");
                            break;

                        default:
                            printf("\n  [Error] Invalid option! Enter 1, 2, 3 or 4.\n");
                            break;
                    }
                } else {
                    DEBUG_LOG("Staff authentication failed.");
                    printf("\n  [Error] Incorrect Password Access Denied!\n");

                    printf("\n[Press 1 to return to the main menu]:\n> ");
                    confirm = readInt(1, 1);
                    if (confirm == -1) {
                        eofReached = 1;
                        running = 0;
                        break;
                    }
                }
                break;
            }

            case EXIT_SYSTEM:
                printf("\n  Exiting program. Goodbye!\n");
                running = 0;
                break;

            default:
                printf("\n  [Error] Invalid option! Please enter 1, 2, or 3.\n");
                break;
        }
    }

    if (!eofReached) {
        printf("\n  * Day Ended. Final Total Revenue: %.2f EUR.\n", dailyRevenue);
        printf("\n  * Current cash balance: %.2f EUR.\n", budget);
        int anyReserved = 0;
        for (int i = 0; i < 3; i++) {
            if (reservedTables[i] == 1) {
                anyReserved = 1;
            }
        }
        printf("  * Reserved table numbers for tomorrow: ");
        if (anyReserved == 1) {
            for (int i = 0; i < 3; i++) {
                if (reservedTables[i] == 1) {
                    printf("%d ", i + 1);
                }
            }
        } else {
            printf("None");
        }
        printf("\n");
    }

    if (stockFileUsable) {
        if (!saveStock(ingredients, ingredientCount)) {
            printf("\n  [Error] Could not save stock to %s.\n", STOCK_FILE);
        }
    } else {
        DEBUG_LOG("Stock saving skipped to protect the existing stock file.");
    }

    free(ingredients);
    ingredients = NULL;

    DEBUG_LOG("Memory released.");
    DEBUG_LOG("Restaurant system terminated.");
    return 0;
}
