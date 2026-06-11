#ifndef DEBT_H
#define DEBT_H
#include <string>
using namespace std;

class User;
class Group;
class Expense;
class Payment;

class Debt {
    User* owedBy;
    User* owedTo;
    double amount;
    public:
        Debt(User* owedBy, User* owedTo, double amount);
        ~Debt();
        User* getOwedBy() { return owedBy; }
        User* getOwedTo() { return owedTo; }
        double getAmount() { return amount; }
};
#endif