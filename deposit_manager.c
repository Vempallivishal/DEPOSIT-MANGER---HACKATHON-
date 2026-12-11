#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define MAX 100
#define DATA_FILE "deposits.txt"

typedef struct {
    int id;
    char name[50];
    char type;              /* F = FD, R = RD */
    double amount;          /* FD principal or RD monthly installment */
    double rate;            /* Annual interest rate in percent */
    int months;
    int day, month, year;
} Deposit;

Deposit deposits[MAX];
int count = 0;
int nextId = 1001;

/* ---------- FILE HANDLING ---------- */

/* Load saved deposits when the program starts. */
void loadDeposits(void) {
    FILE *fp = fopen(DATA_FILE, "r");

    if (fp == NULL) {
        /* First run: the data file does not exist yet. */
        return;
    }

    count = 0;
    nextId = 1001;

    while (count < MAX) {
        Deposit d;
        int fields = fscanf(fp,
            "%d|%49[^|]|%c|%lf|%lf|%d|%d|%d|%d\n",
            &d.id, d.name, &d.type, &d.amount, &d.rate,
            &d.months, &d.day, &d.month, &d.year);

        if (fields == EOF)
            break;

        if (fields != 9) {
            printf("Warning: A damaged record in %s was skipped.\n",
                   DATA_FILE);
            break;
        }

        deposits[count++] = d;

        if (d.id >= nextId)
            nextId = d.id + 1;
    }

    fclose(fp);
}

/* Save all current deposits to the data file. */
int saveDeposits(void) {
    FILE *fp = fopen(DATA_FILE, "w");

    if (fp == NULL) {
        printf("Error: Could not save data to %s.\n", DATA_FILE);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d|%s|%c|%.2f|%.2f|%d|%d|%d|%d\n",
            deposits[i].id,
            deposits[i].name,
            deposits[i].type,
            deposits[i].amount,
            deposits[i].rate,
            deposits[i].months,
            deposits[i].day,
            deposits[i].month,
            deposits[i].year);
    }

    fclose(fp);
    return 1;
}

/* ---------- DATE FUNCTIONS ---------- */

void getToday(int *day, int *month, int *year) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    *day = t->tm_mday;
    *month = t->tm_mon + 1;
    *year = t->tm_year + 1900;
}

int daysInMonth(int month, int year) {
    int days[] = {31, 28, 31, 30, 31, 30,
                  31, 31, 30, 31, 30, 31};

    if (month == 2 &&
        ((year % 400 == 0) ||
         (year % 4 == 0 && year % 100 != 0))) {
        return 29;
    }

    return days[month - 1];
}

void maturityDate(Deposit d, int *day, int *month, int *year) {
    *day = d.day;
    *month = d.month + d.months;
    *year = d.year;

    *year += (*month - 1) / 12;
    *month = (*month - 1) % 12 + 1;

    int maxDay = daysInMonth(*month, *year);
    if (*day > maxDay)
        *day = maxDay;
}

/* ---------- INTEREST CALCULATIONS ---------- */

/* FD: quarterly-compounding estimate. */
double calculateFD(double principal, double rate, int months) {
    double years = months / 12.0;
    return principal * pow(1.0 + rate / 400.0, 4.0 * years);
}

/* RD: assumes each installment is deposited at the beginning
   of the month (annuity-due estimate). */
double calculateRD(double monthly, double rate, int months) {
    double r = rate / 1200.0;

    if (r == 0.0)
        return monthly * months;

    return monthly * ((pow(1.0 + r, months) - 1.0) / r)
                    * (1.0 + r);
}

double calculateAmount(Deposit d, int months, double rate) {
    if (d.type == 'F')
        return calculateFD(d.amount, rate, months);

    return calculateRD(d.amount, rate, months);
}

/* ---------- DEPOSIT OPERATIONS ---------- */

int findDeposit(int id) {
    for (int i = 0; i < count; i++) {
        if (deposits[i].id == id)
            return i;
    }
    return -1;
}

void openDeposit(char type) {
    if (count >= MAX) {
        printf("\nDeposit storage is full!\n");
        return;
    }

    Deposit d;
    d.id = nextId++;
    d.type = type;

    printf("\nEnter customer name (maximum 49 characters): ");
    scanf(" %49[^\n]", d.name);

    printf("Enter %s amount: ",
           type == 'F' ? "FD lump-sum" : "RD monthly installment");
    if (scanf("%lf", &d.amount) != 1) {
        printf("Invalid amount.\n");
        return;
    }

    printf("Enter annual interest rate (%%): ");
    if (scanf("%lf", &d.rate) != 1) {
        printf("Invalid interest rate.\n");
        return;
    }

    printf("Enter deposit period in months: ");
    if (scanf("%d", &d.months) != 1) {
        printf("Invalid period.\n");
        return;
    }

    if (d.amount <= 0 || d.rate < 0 ||
        d.months <= 0 || d.months > 600) {
        printf("\nInvalid deposit details!\n");
        return;
    }

    getToday(&d.day, &d.month, &d.year);

    deposits[count++] = d;

    if (saveDeposits()) {
        printf("\nDeposit opened and saved successfully!\n");
    } else {
        printf("\nDeposit was added in memory, but could not be saved.\n");
    }

    printf("Deposit ID: %d\n", d.id);
    printf("Customer: %s\n", d.name);
    printf("Deposit Type: %s\n",
           type == 'F' ? "Fixed Deposit" : "Recurring Deposit");
}

void showMaturity(void) {
    int id;

    printf("\nEnter Deposit ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        return;
    }

    int index = findDeposit(id);
    if (index == -1) {
        printf("\nDeposit not found!\n");
        return;
    }

    Deposit d = deposits[index];
    double total = calculateAmount(d, d.months, d.rate);
    double invested = (d.type == 'F')
                    ? d.amount : d.amount * d.months;

    printf("\n----- MATURITY DETAILS -----\n");
    printf("Customer Name  : %s\n", d.name);
    printf("Deposit ID     : %d\n", d.id);
    printf("Deposit Type   : %s\n", d.type == 'F' ? "FD" : "RD");
    printf("Total Invested : Rs. %.2f\n", invested);
    printf("Interest Earned: Rs. %.2f\n", total - invested);
    printf("Maturity Amount: Rs. %.2f\n", total);
}

void closeEarly(void) {
    int id;

    printf("\nEnter Deposit ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        return;
    }

    int index = findDeposit(id);
    if (index == -1) {
        printf("\nDeposit not found!\n");
        return;
    }

    Deposit d = deposits[index];

    int day, month, year;
    getToday(&day, &month, &year);

    int md, mm, my;
    maturityDate(d, &md, &mm, &my);

    if (year > my ||
        (year == my && month > mm) ||
        (year == my && month == mm && day >= md)) {
        printf("\nThis deposit has already reached maturity.\n");
        return;
    }

    int elapsed = (year - d.year) * 12 + (month - d.month);
    if (day < d.day)
        elapsed--;

    if (elapsed <= 0) {
        printf("\nAt least one completed month is required "
               "for this educational calculation.\n");
        return;
    }

    if (elapsed > d.months)
        elapsed = d.months;

    /* Educational example: reduce the annual rate by 1 percentage point. */
    double adjustedRate = d.rate - 1.0;
    if (adjustedRate < 0.0)
        adjustedRate = 0.0;

    double payout = calculateAmount(d, elapsed, adjustedRate);
    double invested = (d.type == 'F')
                    ? d.amount : d.amount * elapsed;

    printf("\n----- EARLY CLOSURE DETAILS -----\n");
    printf("Customer        : %s\n", d.name);
    printf("Completed Months: %d\n", elapsed);
    printf("Original Rate   : %.2f%%\n", d.rate);
    printf("Penalty         : 1.00 percentage point\n");
    printf("Adjusted Rate   : %.2f%%\n", adjustedRate);
    printf("Invested Amount : Rs. %.2f\n", invested);
    printf("Closure Amount  : Rs. %.2f\n", payout);

    /* Remove the closed deposit and immediately save the updated list. */
    for (int i = index; i < count - 1; i++)
        deposits[i] = deposits[i + 1];

    count--;

    if (saveDeposits())
        printf("\nDeposit closed and changes saved successfully!\n");
    else
        printf("\nDeposit removed from memory, but saving failed!\n");
}

void monthlyMaturity(void) {
    int day, month, year;
    getToday(&day, &month, &year);

    int found = 0;
    printf("\n----- DEPOSITS MATURING THIS MONTH -----\n");

    for (int i = 0; i < count; i++) {
        int md, mm, my;
        maturityDate(deposits[i], &md, &mm, &my);

        if (mm == month && my == year) {
            printf("\nID: %d\n", deposits[i].id);
            printf("Customer: %s\n", deposits[i].name);
            printf("Type: %s\n",
                   deposits[i].type == 'F' ? "FD" : "RD");
            printf("Maturity Date: %02d-%02d-%04d\n", md, mm, my);
            printf("Maturity Amount: Rs. %.2f\n",
                   calculateAmount(deposits[i],
                                   deposits[i].months,
                                   deposits[i].rate));
            found = 1;
        }
    }

    if (!found)
        printf("No deposits are maturing this month.\n");
}

void compareDeposits(void) {
    double monthly, rate;
    int months;

    printf("\nEnter monthly investment amount: ");
    if (scanf("%lf", &monthly) != 1) {
        printf("Invalid amount.\n");
        return;
    }

    printf("Enter annual interest rate (%%): ");
    if (scanf("%lf", &rate) != 1) {
        printf("Invalid rate.\n");
        return;
    }

    printf("Enter period in months: ");
    if (scanf("%d", &months) != 1) {
        printf("Invalid period.\n");
        return;
    }

    if (monthly <= 0 || rate < 0 ||
        months <= 0 || months > 600) {
        printf("\nInvalid comparison details!\n");
        return;
    }

    /* Compare one lump-sum FD equal to all RD installments combined
       against an RD with the same total contribution. */
    double totalInvestment = monthly * months;
    double fd = calculateFD(totalInvestment, rate, months);
    double rd = calculateRD(monthly, rate, months);

    printf("\n----- FD VS RD COMPARISON -----\n");
    printf("Total Investment: Rs. %.2f\n", totalInvestment);
    printf("FD Maturity Amount: Rs. %.2f\n", fd);
    printf("FD Interest: Rs. %.2f\n", fd - totalInvestment);
    printf("RD Maturity Amount: Rs. %.2f\n", rd);
    printf("RD Interest: Rs. %.2f\n", rd - totalInvestment);

    if (fd > rd)
        printf("\nFD provides a higher estimated return.\n");
    else if (rd > fd)
        printf("\nRD provides a higher estimated return.\n");
    else
        printf("\nBoth provide equal estimated returns.\n");
}

void displayAll(void) {
    printf("\n----- ALL DEPOSITS -----\n");

    if (count == 0) {
        printf("No deposits available.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("\nID: %d\n", deposits[i].id);
        printf("Customer: %s\n", deposits[i].name);
        printf("Type: %s\n", deposits[i].type == 'F' ? "FD" : "RD");
        printf("Amount: Rs. %.2f\n", deposits[i].amount);
        printf("Rate: %.2f%%\n", deposits[i].rate);
        printf("Duration: %d months\n", deposits[i].months);
    }
}

/* ---------- MAIN PROGRAM ---------- */

int main(void) {
    int choice;

    loadDeposits();

    printf("====================================\n");
    printf("   FIXED AND RECURRING DEPOSIT\n");
    printf("             MANAGER\n");
    printf("====================================\n");
    printf("Loaded %d saved deposit(s).\n", count);

    do {
        printf("\n========== MAIN MENU ==========\n");
        printf("1. Open Fixed Deposit (FD)\n");
        printf("2. Open Recurring Deposit (RD)\n");
        printf("3. Calculate Maturity Amount\n");
        printf("4. Close Deposit Early\n");
        printf("5. Deposits Maturing This Month\n");
        printf("6. Compare FD and RD Returns\n");
        printf("7. Display All Deposits\n");
        printf("8. Exit\n");
        printf("\nEnter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("\nInvalid input. Please enter a number.\n");
            break;
        }

        switch (choice) {
            case 1:
                openDeposit('F');
                break;
            case 2:
                openDeposit('R');
                break;
            case 3:
                showMaturity();
                break;
            case 4:
                closeEarly();
                break;
            case 5:
                monthlyMaturity();
                break;
            case 6:
                compareDeposits();
                break;
            case 7:
                displayAll();
                break;
            case 8:
                /* Save once more before exiting. */
                saveDeposits();
                printf("\nData saved. Thank you for using Deposit Manager!\n");
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (choice != 8);

    return 0;
}
