#ifndef LOAN_H
#define LOAN_H

#include <stdio.h>
#include <math.h>

static void loanEmiCalculator(void)
{
    double principal, annual_rate;
    int months;

    printf("Loan Principal: ");
    scanf("%lf", &principal);
    printf("Annual Interest Rate (%%): ");
    scanf("%lf", &annual_rate);
    printf("Duration (months): ");
    scanf("%d", &months);

    if (principal <= 0.0 || months <= 0)
    {
        printf("Invalid loan parameters.\n");
        return;
    }

    double r = (annual_rate / 100.0) / 12.0;
    double emi;
    if (r == 0.0)
    {
        emi = principal / months;
    }
    else
    {
        double factor = pow(1.0 + r, months);
        emi = (principal * r * factor) / (factor - 1.0);
    }

    printf("Monthly EMI: %.2f\n", emi);
    double balance = principal;
    for (int m = 1; m <= months; m++)
    {
        double interest_part = balance * r;
        double principal_part = emi - interest_part;
        balance -= principal_part;
        if (balance < 0.0)
        {
            balance = 0.0;
        }
        printf("Month %2d | EMI: %.2f | Interest: %.2f | Principal: %.2f | Rem: %.2f\n",
               m, emi, interest_part, principal_part, balance);
    }
}

#endif
