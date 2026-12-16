#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX 100
#define HISTORY 10

struct Account {
    int accNo;
    char name[60];
    char father[60];
    int age;
    char gender[15];
    char phone[11];
    char email[70];
    char address[100];
    char city[40];
    char pinCode[7];
    char aadhaar[13];
    char pin[5];
    double balance;
    char history[HISTORY][100];
    int count;
};

struct Account accounts[MAX];
int total = 0;
int nextAcc = 1001;

// ---------- INPUT FUNCTIONS ----------

void readText(char *message, char *value, int size) {
    printf("%s", message);
    fgets(value, size, stdin);
    value[strcspn(value, "\n")] = '\0';
}

int readInt(char *message) {
    char input[50];
    int value;

    while (1) {
        readText(message, input, sizeof(input));

        char extra;
        if (sscanf(input, "%d %c", &value, &extra) == 1)
            return value;

        printf("Invalid input! Enter a valid number.\n");
    }
}

double readAmount(char *message) {
    char input[50];
    double value;
    char extra;

    while (1) {
        readText(message, input, sizeof(input));

        if (sscanf(input, "%lf %c", &value, &extra) == 1
            && value >= 0)
            return value;

        printf("Invalid amount! Try again.\n");
    }
}

int validDigits(char *s, int length) {
    if (strlen(s) != length)
        return 0;

    for (int i = 0; s[i]; i++) {
        if (s[i] < '0' || s[i] > '9')
            return 0;
    }

    return 1;
}

// ---------- ACCOUNT SEARCH ----------

int findAccount(int accNo) {
    for (int i = 0; i < total; i++) {
        if (accounts[i].accNo == accNo)
            return i;
    }

    return -1;
}

// ---------- TRANSACTION HISTORY ----------

void record(int i, char message[]) {
    if (accounts[i].count == HISTORY) {
        for (int j = 1; j < HISTORY; j++) {
            strcpy(accounts[i].history[j - 1],
                   accounts[i].history[j]);
        }
        accounts[i].count--;
    }

    strcpy(accounts[i].history[accounts[i].count++],
           message);
}

// ---------- ACCOUNT CREATION ----------

void createAccount() {
    if (total >= MAX) {
        printf("\nBank account capacity reached!\n");
        return;
    }

    struct Account temp = {0};

    printf("\n");
    printf("============================================\n");
    printf("          ABC BANK - CUSTOMER REGISTRATION\n");
    printf("============================================\n");

    readText("Enter Full Name          : ", temp.name,
             sizeof(temp.name));

    readText("Enter Father's Name      : ", temp.father,
             sizeof(temp.father));

    temp.age = readInt("Enter Age                : ");

    if (temp.age < 18 || temp.age > 120) {
        printf("\nRegistration restricted: age must be 18 or above.\n");
        return;
    }

    readText("Enter Gender             : ", temp.gender,
             sizeof(temp.gender));

    while (1) {
        readText("Enter 10-digit Mobile    : ", temp.phone,
                 sizeof(temp.phone));

        if (validDigits(temp.phone, 10))
            break;

        printf("Enter exactly 10 digits!\n");
    }

    readText("Enter Email Address      : ", temp.email,
             sizeof(temp.email));

    readText("Enter Full Address       : ", temp.address,
             sizeof(temp.address));

    readText("Enter City               : ", temp.city,
             sizeof(temp.city));

    while (1) {
        readText("Enter 6-digit PIN Code   : ", temp.pinCode,
                 sizeof(temp.pinCode));

        if (validDigits(temp.pinCode, 6))
            break;

        printf("Enter exactly 6 digits!\n");
    }

    printf("\n");
    printf("NOTE: Enter a fictional 12-digit Aadhaar value.\n");

    while (1) {
        readText("Enter Demo Aadhaar No.   : ", temp.aadhaar,
                 sizeof(temp.aadhaar));

        if (validDigits(temp.aadhaar, 12))
            break;

        printf("Enter exactly 12 digits!\n");
    }

    while (1) {
        readText("Create 4-digit Bank PIN  : ", temp.pin,
                 sizeof(temp.pin));

        if (validDigits(temp.pin, 4))
            break;

        printf("PIN must contain exactly 4 digits!\n");
    }

    temp.balance = readAmount("Enter Initial Deposit (Rs): ");

    printf("\n");
    printf("--------------------------------------------\n");
    printf("       CREATING YOUR BANK ACCOUNT...\n");
    printf("--------------------------------------------\n");
    printf("Validating customer information... OK\n");
    printf("Checking registration details... OK\n");
    printf("Generating account number... OK\n");
    printf("Setting up customer profile... OK\n");

    temp.accNo = nextAcc++;
    temp.count = 0;

    accounts[total] = temp;

    record(total, "Account successfully created");

    total++;

    printf("\n");
    printf("============================================\n");
    printf("       ACCOUNT CREATED SUCCESSFULLY!\n");
    printf("============================================\n");

    printf("Customer Name  : %s\n", temp.name);
    printf("Account Number : %d\n", temp.accNo);
    printf("Mobile Number  : %s\n", temp.phone);

    printf("Aadhaar Number : XXXX-XXXX-%c%c%c%c\n",
           temp.aadhaar[8], temp.aadhaar[9],
           temp.aadhaar[10], temp.aadhaar[11]);

    printf("Initial Balance: Rs. %.2f\n", temp.balance);

    printf("--------------------------------------------\n");
    printf("Please remember your account number.\n");
    printf("Thank you for choosing ABC BANK!\n");
}

// ---------- CUSTOMER LOGIN ----------

int login() {
    int accNo;
    char pin[50];

    printf("\n----------- CUSTOMER LOGIN -----------\n");

    accNo = readInt("Enter Account Number: ");

    int i = findAccount(accNo);

    if (i == -1) {
        printf("Account not found!\n");
        return -1;
    }

    readText("Enter 4-digit PIN: ", pin, sizeof(pin));

    if (strcmp(pin, accounts[i].pin) != 0) {
        printf("Incorrect PIN! Access denied.\n");
        return -1;
    }

    printf("\nLogin Successful! Welcome, %s.\n",
           accounts[i].name);

    return i;
}

// ---------- DEPOSIT ----------

void deposit(int i) {
    double amount;
    char msg[100];

    amount = readAmount("Enter Deposit Amount: Rs. ");

    if (amount <= 0) {
        printf("Deposit amount must be greater than zero.\n");
        return;
    }

    accounts[i].balance += amount;

    sprintf(msg, "Deposited Rs. %.2f", amount);
    record(i, msg);

    printf("\n");
    printf("================================\n");
    printf("       DEPOSIT SUCCESSFUL!\n");
    printf("================================\n");
    printf("Deposited Amount : Rs. %.2f\n", amount);
    printf("Available Balance: Rs. %.2f\n",
           accounts[i].balance);
}

// ---------- WITHDRAW ----------

void withdraw(int i) {
    double amount;
    char msg[100];

    amount = readAmount("Enter Withdrawal Amount: Rs. ");

    if (amount <= 0 || amount > accounts[i].balance) {
        printf("Invalid amount or insufficient balance!\n");
        return;
    }

    accounts[i].balance -= amount;

    sprintf(msg, "Withdrawn Rs. %.2f", amount);
    record(i, msg);

    printf("\n");
    printf("================================\n");
    printf("      WITHDRAWAL SUCCESSFUL!\n");
    printf("================================\n");
    printf("Withdrawn Amount : Rs. %.2f\n", amount);
    printf("Remaining Balance: Rs. %.2f\n",
           accounts[i].balance);
}

// ---------- BALANCE ENQUIRY ----------

void balanceEnquiry(int i) {
    printf("\n");
    printf("================================\n");
    printf("          BALANCE ENQUIRY\n");
    printf("================================\n");

    printf("Customer Name : %s\n", accounts[i].name);
    printf("Account Number: %d\n", accounts[i].accNo);
    printf("Bank Balance  : Rs. %.2f\n",
           accounts[i].balance);

    printf("================================\n");
}

// ---------- FUND TRANSFER ----------

void transfer(int i) {
    int receiver;
    double amount;
    char msg[100];

    receiver = readInt("Enter Receiver Account Number: ");

    int j = findAccount(receiver);

    if (j == -1 || j == i) {
        printf("Invalid receiver account!\n");
        return;
    }

    amount = readAmount("Enter Transfer Amount: Rs. ");

    if (amount <= 0 || amount > accounts[i].balance) {
        printf("Invalid amount or insufficient balance!\n");
        return;
    }

    accounts[i].balance -= amount;
    accounts[j].balance += amount;

    sprintf(msg, "Transferred Rs. %.2f to %d",
            amount, receiver);
    record(i, msg);

    sprintf(msg, "Received Rs. %.2f from %d",
            amount, accounts[i].accNo);
    record(j, msg);

    printf("\n");
    printf("================================\n");
    printf("       TRANSFER SUCCESSFUL!\n");
    printf("================================\n");
    printf("Receiver Account: %d\n", receiver);
    printf("Transfer Amount : Rs. %.2f\n", amount);
    printf("Remaining Balance: Rs. %.2f\n",
           accounts[i].balance);
}

// ---------- MINI STATEMENT ----------

void miniStatement(int i) {
    printf("\n");
    printf("============================================\n");
    printf("              ABC BANK STATEMENT\n");
    printf("============================================\n");

    printf("Customer Name : %s\n", accounts[i].name);
    printf("Account Number: %d\n", accounts[i].accNo);

    printf("--------------------------------------------\n");

    if (accounts[i].count == 0)
        printf("No transactions available.\n");

    for (int j = 0; j < accounts[i].count; j++) {
        printf("%d. %s\n",
               j + 1, accounts[i].history[j]);
    }

    printf("--------------------------------------------\n");
    printf("Available Balance: Rs. %.2f\n",
           accounts[i].balance);
    printf("============================================\n");
}

// ---------- CUSTOMER DETAILS ----------

void customerDetails(int i) {
    printf("\n");
    printf("============================================\n");
    printf("             CUSTOMER INFORMATION\n");
    printf("============================================\n");

    printf("Full Name      : %s\n", accounts[i].name);
    printf("Father's Name  : %s\n", accounts[i].father);
    printf("Age            : %d\n", accounts[i].age);
    printf("Gender         : %s\n", accounts[i].gender);
    printf("Mobile Number  : %s\n", accounts[i].phone);
    printf("Email          : %s\n", accounts[i].email);
    printf("Address        : %s\n", accounts[i].address);
    printf("City           : %s\n", accounts[i].city);
    printf("PIN Code       : %s\n", accounts[i].pinCode);

    printf("Aadhaar Number : XXXX-XXXX-%c%c%c%c\n",
           accounts[i].aadhaar[8],
           accounts[i].aadhaar[9],
           accounts[i].aadhaar[10],
           accounts[i].aadhaar[11]);

    printf("Account Number : %d\n", accounts[i].accNo);

    printf("============================================\n");
}

// ---------- DISPLAY ALL ACCOUNTS ----------

void displayAll() {
    if (total == 0) {
        printf("No customer accounts found!\n");
        return;
    }

    printf("\n");
    printf("============== ALL BANK ACCOUNTS ==============\n");

    for (int i = 0; i < total; i++) {
        printf("\nAccount Number: %d\n", accounts[i].accNo);
        printf("Customer Name : %s\n", accounts[i].name);
        printf("Mobile Number : %s\n", accounts[i].phone);
        printf("Balance       : Rs. %.2f\n",
               accounts[i].balance);
    }

    printf("===============================================\n");
}

// ---------- MAIN FUNCTION ----------

int main() {
    int choice, i;

    printf("\n");
    printf("********************************************\n");
    printf("*                                          *\n");
    printf("*          WELCOME TO ABC BANK             *\n");
    printf("*       BANKING MANAGEMENT SYSTEM           *\n");
    printf("*                                          *\n");
    printf("********************************************\n");

    do {
        printf("\n");
        printf("============================================\n");
        printf("              ABC BANK DASHBOARD\n");
        printf("============================================\n");

        printf(" 1. Create New Bank Account\n");
        printf(" 2. Deposit Money\n");
        printf(" 3. Withdraw Money\n");
        printf(" 4. Balance Enquiry\n");
        printf(" 5. Fund Transfer\n");
        printf(" 6. Mini Statement\n");
        printf(" 7. Customer Details\n");
        printf(" 8. Display All Accounts\n");
        printf(" 9. Search Account\n");
        printf("10. Exit Banking System\n");

        printf("============================================\n");

        choice = readInt("Enter Your Choice: ");

        switch (choice) {

            case 1:
                createAccount();
                break;

            case 2:
                i = login();
                if (i != -1)
                    deposit(i);
                break;

            case 3:
                i = login();
                if (i != -1)
                    withdraw(i);
                break;

            case 4:
                i = login();
                if (i != -1)
                    balanceEnquiry(i);
                break;

            case 5:
                i = login();
                if (i != -1)
                    transfer(i);
                break;

            case 6:
                i = login();
                if (i != -1)
                    miniStatement(i);
                break;

            case 7:
                i = login();
                if (i != -1)
                    customerDetails(i);
                break;

            case 8:
                displayAll();
                break;

            case 9: {
                int accNo = readInt("Enter Account Number: ");
                i = findAccount(accNo);

                if (i != -1) {
                    printf("\nAccount Found Successfully!\n");
                    customerDetails(i);
                } else {
                    printf("Account not found!\n");
                }
                break;
            }

            case 10:
                printf("\n");
                printf("============================================\n");
                printf("       THANK YOU FOR USING ABC BANK!\n");
                printf("          HAVE A NICE DAY!\n");
                printf("============================================\n");
                break;

            default:
                printf("Invalid choice! Please try again.\n");
        }

    } while (choice != 10);

    return 0;
}
