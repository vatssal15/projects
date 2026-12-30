#include "customer.h"
#include "account.h"
#include "deposit.h"
#include "withdrawal.h"
#include "transfer.h"
#include "transaction.h"
#include "interest.h"
#include "loan.h"
#include "statement.h"

static int adminLogin(void)
{
    char user[32], pass[32];
    printf("Admin Username: ");
    scanf(" %31s", user);
    printf("Admin Password: ");
    scanf(" %31s", pass);
    if (strcmp(user, "admin") == 0 && strcmp(pass, "admin123") == 0)
    {
        printf("Admin login successful.\n");
        return 1;
    }
    printf("Invalid admin credentials.\n");
    return 0;
}

int main(void)
{
    int choice = -1;
    int is_admin = 0;

    while (choice != 0)
    {
        printf("\nBANKING MANAGEMENT SYSTEM\n");
        printf("1. Add New Customer\n");
        printf("2. View Customer Details\n");
        printf("3. Create Bank Account\n");
        printf("4. View Account Details\n");
        printf("5. Deposit Money\n");
        printf("6. Withdraw Money\n");
        printf("7. Transfer Money\n");
        printf("8. Check Account Balance\n");
        printf("9. View Transaction History\n");
        printf("10. Calculate Savings Interest\n");
        printf("11. Loan EMI Calculator\n");
        printf("12. Generate Account Statement\n");
        printf("13. Search Account\n");
        printf("14. Update Customer Details\n");
        printf("15. Close Bank Account\n");
        printf("16. Display Bank Reports\n");
        printf("17. Admin Login\n");
        printf("0. Exit\n");
        printf("Enter Your Choice: ");

        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            continue;
        }

        switch (choice)
        {
            case 1:
                addCustomer();
                break;
            case 2:
                viewCustomers();
                break;
            case 3:
                createAccount();
                break;
            case 4:
                viewAccounts();
                break;
            case 5:
                depositMoney();
                break;
            case 6:
                withdrawMoney();
                break;
            case 7:
                transferFunds();
                break;
            case 8:
                checkBalance();
                break;
            case 9:
                viewTransactionHistory();
                break;
            case 10:
                calculateSavingsInterest();
                break;
            case 11:
                loanEmiCalculator();
                break;
            case 12:
                generateAccountStatement();
                break;
            case 13:
                searchAccount();
                break;
            case 14:
                updateCustomer();
                break;
            case 15:
                closeAccount();
                break;
            case 16:
                if (!is_admin)
                {
                    printf("Admin login required for bank reports.\n");
                }
                else
                {
                    displayBankReports();
                }
                break;
            case 17:
                is_admin = adminLogin();
                break;
            case 0:
                printf("Exiting.\n");
                break;
            default:
                printf("Invalid choice.\n");
                break;
        }
    }
    return 0;
}