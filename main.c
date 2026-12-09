/*
 * Bank Management System
 * A small command-line bank account written in C as a first-year learning project.
 *
 * The PIN is read from bank_user_data.txt and the balance from saved_money.txt.
 * Money is kept in whole cents (a long) so amounts never pick up rounding errors.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define PIN_FILE          "bank_user_data.txt"
#define BALANCE_FILE      "saved_money.txt"
#define PIN_MAX_LEN       16
#define INPUT_MAX         32
#define MAX_PIN_ATTEMPTS  3
#define MAX_BALANCE_CENTS 1000000000L /* 10,000,000.00: fits in a 32-bit long */

/* Reads one line from stdin into buf, without the line ending.
 * Returns 1 on success, 0 at end of input, and -1 if the line was too long
 * (the rest of that line is read and thrown away). */
static int read_line(char *buf, size_t size)
{
    size_t len;
    int c;

    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') {
            buf[--len] = '\0';
        }
        return 1;
    }
    if (feof(stdin)) {
        return 1; /* last line, no newline after it */
    }
    while ((c = getchar()) != '\n' && c != EOF) {
        /* discard the rest of the line */
    }
    return -1;
}

/* Removes spaces and line endings from both ends of s, in place. */
static char *trim(char *s)
{
    size_t len;

    while (isspace((unsigned char)*s)) {
        s++;
    }
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

/* Parses an amount such as "250", "250.5" or "250.50" into cents.
 * Rejects signs, letters, more than two decimals and values over the limit.
 * Returns 1 on success, 0 if the text is not a valid amount. */
static int parse_amount(const char *text, long *cents)
{
    long whole = 0;
    long fraction = 0;
    int digits = 0;
    int decimals = 0;
    const char *p = text;

    while (isdigit((unsigned char)*p)) {
        whole = whole * 10 + (*p - '0');
        if (whole > MAX_BALANCE_CENTS / 100) {
            return 0;
        }
        digits++;
        p++;
    }
    if (*p == '.') {
        p++;
        while (isdigit((unsigned char)*p)) {
            if (decimals == 2) {
                return 0;
            }
            fraction = fraction * 10 + (*p - '0');
            decimals++;
            p++;
        }
        if (decimals == 0) {
            return 0;
        }
        if (decimals == 1) {
            fraction *= 10;
        }
    }
    if (*p != '\0' || digits == 0) {
        return 0;
    }
    *cents = whole * 100 + fraction;
    return *cents <= MAX_BALANCE_CENTS;
}

static void print_money(long cents)
{
    printf("$%ld.%02ld", cents / 100, cents % 100);
}

/* Loads the stored PIN into pin. Returns 1 on success, 0 on failure. */
static int load_pin(char *pin, size_t size)
{
    char line[PIN_MAX_LEN + 2];
    char *value;
    FILE *file = fopen(PIN_FILE, "r");

    if (file == NULL) {
        fprintf(stderr, "Error: could not open %s.\n", PIN_FILE);
        return 0;
    }
    if (fgets(line, sizeof line, file) == NULL) {
        fprintf(stderr, "Error: %s is empty.\n", PIN_FILE);
        fclose(file);
        return 0;
    }
    fclose(file);

    value = trim(line);
    if (*value == '\0' || strlen(value) >= size) {
        fprintf(stderr, "Error: %s does not hold a valid PIN.\n", PIN_FILE);
        return 0;
    }
    strcpy(pin, value);
    return 1;
}

/* Loads the balance in cents. Returns 1 on success, 0 on failure. */
static int load_balance(long *cents)
{
    char line[INPUT_MAX];
    FILE *file = fopen(BALANCE_FILE, "r");

    if (file == NULL) {
        fprintf(stderr, "Error: could not open %s.\n", BALANCE_FILE);
        return 0;
    }
    if (fgets(line, sizeof line, file) == NULL) {
        fprintf(stderr, "Error: %s is empty.\n", BALANCE_FILE);
        fclose(file);
        return 0;
    }
    fclose(file);

    if (!parse_amount(trim(line), cents)) {
        fprintf(stderr, "Error: %s does not hold a valid balance.\n", BALANCE_FILE);
        return 0;
    }
    return 1;
}

/* Writes the balance to the file. Returns 1 only if the write fully succeeded. */
static int save_balance(long cents)
{
    int ok;
    FILE *file = fopen(BALANCE_FILE, "w");

    if (file == NULL) {
        fprintf(stderr, "Error: could not open %s for writing.\n", BALANCE_FILE);
        return 0;
    }
    ok = fprintf(file, "%ld.%02ld\n", cents / 100, cents % 100) > 0;
    if (fclose(file) != 0) {
        ok = 0;
    }
    if (!ok) {
        fprintf(stderr, "Error: could not save the balance.\n");
    }
    return ok;
}

/* Compares two PINs without stopping at the first different character,
 * so the time taken does not reveal how much of the PIN was right. */
static int pins_match(const char *entered, const char *stored)
{
    size_t len_entered = strlen(entered);
    size_t len_stored = strlen(stored);
    size_t i;
    unsigned char diff = (unsigned char)(len_entered != len_stored);

    for (i = 0; i < len_stored; i++) {
        unsigned char c = (unsigned char)(i < len_entered ? entered[i] : 0);
        diff |= (unsigned char)(c ^ (unsigned char)stored[i]);
    }
    return diff == 0;
}

/* Asks for the PIN. Returns 1 if it is right, 0 if it is wrong,
 * and -1 at end of input. The PIN is never printed. */
static int ask_pin(const char *stored_pin)
{
    char entered[PIN_MAX_LEN + 2];
    int status;
    int match;

    printf("Enter your PIN: ");
    fflush(stdout);
    status = read_line(entered, sizeof entered);
    if (status == 0) {
        return -1;
    }
    match = status == 1 && pins_match(entered, stored_pin);
    memset(entered, 0, sizeof entered);
    return match;
}

/* Asks for an amount. Returns 1 with *cents set, 0 if invalid, -1 at end of input. */
static int ask_amount(const char *prompt, long *cents)
{
    char line[INPUT_MAX];
    int status;

    printf("%s", prompt);
    fflush(stdout);
    status = read_line(line, sizeof line);
    if (status == 0) {
        return -1;
    }
    if (status < 0 || !parse_amount(trim(line), cents) || *cents == 0) {
        printf("Enter an amount greater than 0 with at most two decimals, for example 250 or 99.50.\n");
        return 0;
    }
    return 1;
}

static void deposit(long *balance)
{
    long amount;

    if (ask_amount("Enter the amount to deposit: ", &amount) != 1) {
        return;
    }
    if (amount > MAX_BALANCE_CENTS - *balance) {
        printf("That deposit would take the balance over the limit of ");
        print_money(MAX_BALANCE_CENTS);
        printf(".\n");
        return;
    }
    if (save_balance(*balance + amount)) {
        *balance += amount;
        printf("Deposited ");
        print_money(amount);
        printf(". New balance: ");
        print_money(*balance);
        printf(".\n");
    }
}

static void withdraw(long *balance)
{
    long amount;

    if (ask_amount("Enter the amount to withdraw: ", &amount) != 1) {
        return;
    }
    /* Check the balance before opening the file, so a refused
     * withdrawal never changes what is stored. */
    if (amount > *balance) {
        printf("Insufficient funds. Your balance is ");
        print_money(*balance);
        printf(".\n");
        return;
    }
    if (save_balance(*balance - amount)) {
        *balance -= amount;
        printf("Withdrew ");
        print_money(amount);
        printf(". New balance: ");
        print_money(*balance);
        printf(".\n");
    }
}

int main(void)
{
    char stored_pin[PIN_MAX_LEN + 1];
    char line[INPUT_MAX];
    long balance;
    int wrong_pins = 0;

    if (!load_pin(stored_pin, sizeof stored_pin) || !load_balance(&balance)) {
        return EXIT_FAILURE;
    }

    printf("\n\t\tWelcome to MarsDwellers' Bank\n");
    printf("\t\t-----------------------------\n");

    for (;;) {
        int status;
        int choice;
        int pin_ok;
        char *text;

        printf("\n1. Deposit\n2. Withdraw\n3. Check balance\n4. Exit\n\nEnter your choice: ");
        fflush(stdout);
        status = read_line(line, sizeof line);
        if (status == 0) {
            printf("\nExiting.\n");
            break;
        }
        text = trim(line);
        if (status < 0 || strlen(text) != 1 || text[0] < '1' || text[0] > '4') {
            printf("Invalid choice. Enter a number from 1 to 4.\n");
            continue;
        }
        choice = text[0] - '0';
        if (choice == 4) {
            printf("Exiting.\n");
            break;
        }

        pin_ok = ask_pin(stored_pin);
        if (pin_ok < 0) {
            printf("\nExiting.\n");
            break;
        }
        if (!pin_ok) {
            wrong_pins++;
            if (wrong_pins >= MAX_PIN_ATTEMPTS) {
                printf("Wrong PIN. Too many wrong attempts, exiting.\n");
                return EXIT_FAILURE;
            }
            printf("Wrong PIN. %d attempt%s left.\n", MAX_PIN_ATTEMPTS - wrong_pins,
                   MAX_PIN_ATTEMPTS - wrong_pins == 1 ? "" : "s");
            continue;
        }

        switch (choice) {
        case 1:
            deposit(&balance);
            break;
        case 2:
            withdraw(&balance);
            break;
        default:
            printf("Your balance is ");
            print_money(balance);
            printf(".\n");
            break;
        }
    }
    memset(stored_pin, 0, sizeof stored_pin);
    return EXIT_SUCCESS;
}
