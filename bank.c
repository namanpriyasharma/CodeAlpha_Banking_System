#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ACC_FILE "accounts.txt"
#define TXN_FILE "transactions.txt"
#define NAME_LEN 100
#define MAX_ACCOUNTS 1000
#define LINE_LEN 256

typedef struct {
    int acc_no;
    char name[NAME_LEN];
    double balance;
    int active; 
 } Account;

Account accounts[MAX_ACCOUNTS];
int acc_count = 0;

void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n == 0) return;
    if (s[n-1] == '\n') s[n-1] = '\0';
}

void load_accounts() {
    acc_count = 0;
    FILE *f = fopen(ACC_FILE, "r");
    if (!f) return; 
    char line[LINE_LEN];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (strlen(line) == 0) continue;
        char *p = strtok(line, "|");
        if (!p) continue;
        accounts[acc_count].acc_no = atoi(p);

        p = strtok(NULL, "|");
        if (!p) continue;
        strncpy(accounts[acc_count].name, p, NAME_LEN-1);
        accounts[acc_count].name[NAME_LEN-1] = '\0';

        p = strtok(NULL, "|");
        if (!p) continue;
        accounts[acc_count].balance = atof(p);

        p = strtok(NULL, "|");
        accounts[acc_count].active = p ? atoi(p) : 1;

        acc_count++;
        if (acc_count >= MAX_ACCOUNTS) break;
    }
    fclose(f);
}
void save_accounts() {
    FILE *f = fopen(ACC_FILE, "w");
    if (!f) {
        perror("Unable to save accounts");
        return;
    }
    for (int i = 0; i < acc_count; ++i) {
        fprintf(f, "%d|%s|%.2f|%d\n",
                accounts[i].acc_no,
                accounts[i].name,
                accounts[i].balance,
                accounts[i].active);
    }
    fclose(f);
}

int next_account_number() {
    int max = 1000;
    for (int i = 0; i < acc_count; ++i) if (accounts[i].acc_no > max) max = accounts[i].acc_no;
    return max + 1;
}

int find_account_index(int acc_no, int include_inactive) {
    for (int i = 0; i < acc_count; ++i) {
        if (accounts[i].acc_no == acc_no) {
            if (!include_inactive && accounts[i].active == 0) return -1;
            return i;
        }
    }
    return -1;
}

void record_transaction(int acc_no, char type, double amount, const char *desc) {
    FILE *f = fopen(TXN_FILE, "a");
    if (!f) return;
    time_t t = time(NULL);
    char timebuf[64];
    struct tm *tm_info = localtime(&t);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);
    fprintf(f, "%s|%d|%c|%.2f|%s\n", timebuf, acc_no, type, amount, desc ? desc : "");
    fclose(f);
}

void create_account() {
    if (acc_count >= MAX_ACCOUNTS) {
        printf("Account limit reached.\n");
        return;
    }
    Account a;
    a.acc_no = next_account_number();
    a.balance = 0.0;
    a.active = 1;

    printf("Enter account holder name: ");
    getchar(); 
    if (!fgets(a.name, NAME_LEN, stdin)) { printf("Input error.\n"); return; }
    trim_newline(a.name);

    printf("Initial deposit (0 for none): ");
    if (scanf("%lf", &a.balance) != 1) { printf("Invalid amount.\n"); while (getchar() != '\n'); return; }

    accounts[acc_count++] = a;
    save_accounts();

    if (a.balance > 0) record_transaction(a.acc_no, 'D', a.balance, "Initial deposit");

    printf("Account created. Account number: %d\n", a.acc_no);
}

void deposit() {
    int acc_no; double amt;
    printf("Enter account number: ");
    if (scanf("%d", &acc_no) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }
    int idx = find_account_index(acc_no, 0);
    if (idx == -1) { printf("Account not found or closed.\n"); return; }

    printf("Enter amount to deposit: ");
    if (scanf("%lf", &amt) != 1 || amt <= 0) { printf("Invalid amount.\n"); while (getchar() != '\n'); return; }

    accounts[idx].balance += amt;
    save_accounts();
    record_transaction(acc_no, 'D', amt, "Deposit");
    printf("Deposited %.2f. New balance: %.2f\n", amt, accounts[idx].balance);
}

void withdraw() {
    int acc_no; double amt;
    printf("Enter account number: ");
    if (scanf("%d", &acc_no) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }
    int idx = find_account_index(acc_no, 0);
    if (idx == -1) { printf("Account not found or closed.\n"); return; }

    printf("Enter amount to withdraw: ");
    if (scanf("%lf", &amt) != 1 || amt <= 0) { printf("Invalid amount.\n"); while (getchar() != '\n'); return; }

    if (accounts[idx].balance < amt) { printf("Insufficient funds. Balance: %.2f\n", accounts[idx].balance); return; }

    accounts[idx].balance -= amt;
    save_accounts();
    record_transaction(acc_no, 'W', amt, "Withdrawal");
    printf("Withdrew %.2f. New balance: %.2f\n", amt, accounts[idx].balance);
}

void transfer() {
    int from, to; double amt;
    printf("Enter FROM account number: ");
    if (scanf("%d", &from) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }
    printf("Enter TO account number: ");
    if (scanf("%d", &to) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }
    if (from == to) { printf("Cannot transfer to same account.\n"); return; }

    int idx_from = find_account_index(from, 0);
    int idx_to = find_account_index(to, 0);
    if (idx_from == -1 || idx_to == -1) { printf("One or both accounts not found or closed.\n"); return; }

    printf("Enter amount to transfer: ");
    if (scanf("%lf", &amt) != 1 || amt <= 0) { printf("Invalid amount.\n"); while (getchar() != '\n'); return; }

    if (accounts[idx_from].balance < amt) { printf("Insufficient funds in from-account. Balance: %.2f\n", accounts[idx_from].balance); return; }

    accounts[idx_from].balance -= amt;
    accounts[idx_to].balance += amt;
    save_accounts();

    char desc_from[LINE_LEN]; snprintf(desc_from, LINE_LEN, "Transfer to %d", to);
    char desc_to[LINE_LEN];   snprintf(desc_to, LINE_LEN, "Transfer from %d", from);
    record_transaction(from, 'T', amt, desc_from);
    record_transaction(to, 'R', amt, desc_to);

    printf("Transferred %.2f from %d to %d\n", amt, from, to);
}

void list_accounts() {
    if (acc_count == 0) { printf("No accounts.\n"); return; }

       printf("\n%-8s %-25s %15s %-10s\n", "AccNo", "Name", "Balance (INR)", "Status");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < acc_count; ++i) {
        char name_shown[26];
        strncpy(name_shown, accounts[i].name, 25);
        name_shown[25] = '\0';
        const char *status = accounts[i].active ? "Active" : "Closed";
        printf("%-8d %-25s %15.2f %-10s\n",
               accounts[i].acc_no,
               name_shown,
               accounts[i].balance,
               status);
    }
}

void view_transactions() {
    int acc_no;
    printf("Enter account number to view transactions: ");
    if (scanf("%d", &acc_no) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }

    FILE *f = fopen(TXN_FILE, "r");
    if (!f) { printf("No transactions yet.\n"); return; }

    char line[LINE_LEN];
    int found = 0;
    printf("\n%-19s  %-4s %12s  %-40s\n", "Timestamp", "Type", "Amount", "Description");
    printf("----------------------------------------------------------------------------------------\n");
    while (fgets(line, sizeof(line), f)) {
        char copy[LINE_LEN]; strncpy(copy, line, LINE_LEN-1); copy[LINE_LEN-1] = '\0';
        char *timep = strtok(copy, "|");
        char *accp = strtok(NULL, "|");
        char *typep = strtok(NULL, "|");
        char *amtp = strtok(NULL, "|");
        char *descp = strtok(NULL, "|");
        if (!timep || !accp || !typep || !amtp) continue;
        if (atoi(accp) == acc_no) {
            trim_newline(descp ? descp : "");
            char desc_shown[41];
            if (descp) {
                strncpy(desc_shown, descp, 40);
                desc_shown[40] = '\0';
            } else desc_shown[0] = '\0';

            printf("%-19s  %-4c %12.2f  %-40s\n",
                   timep,
                   typep[0],
                   atof(amtp),
                   desc_shown);
            found = 1;
        }
    }
    fclose(f);
    if (!found) printf("No transactions for account %d\n", acc_no);
}

void close_account() {
    int acc_no;
    printf("Enter account number to close: ");
    if (scanf("%d", &acc_no) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); return; }
    int idx = find_account_index(acc_no, 0);
    if (idx == -1) { printf("Account not found or already closed.\n"); return; }
    if (accounts[idx].balance != 0.0) { printf("Account balance must be 0 to close. Current balance: %.2f\n", accounts[idx].balance); return; }
    accounts[idx].active = 0;
    save_accounts();
    printf("Account %d closed.\n", acc_no);
}

void menu() {
    while (1) {
        printf("\n=== Simple Banking Menu ===\n");
        printf("1. Create Account\n2. Deposit\n3. Withdraw\n4. Transfer\n5. List Accounts\n6. View Transactions\n7. Close Account\n8. Exit\n");
        printf("Choose an option: ");
        int choice;
        if (scanf("%d", &choice) != 1) { printf("Invalid input.\n"); while (getchar() != '\n'); continue; }
        switch (choice) {
            case 1: create_account(); break;
            case 2: deposit(); break;
            case 3: withdraw(); break;
            case 4: transfer(); break;
            case 5: list_accounts(); break;
            case 6: view_transactions(); break;
            case 7: close_account(); break;
            case 8: printf("Thank You!\n"); return;
            default: printf("Choose 1-8.\n");
        }
    }
}

int main() {
    load_accounts();
    printf("Simple Banking System (text-file storage)\n");
    menu();
    return 0;
}
