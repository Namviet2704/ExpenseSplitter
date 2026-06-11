#ifndef EXPENSE_H
#define EXPENSE_H
#include <string>
using namespace std;

class User;
class Debt;
class Group;
class Payment;

class Expense {
    private: 
        string description;
        double amount;
        User* paidBy; // To track who paid for the expense
        Group* group; // To track which group the expense belongs to
        User** sharedBy; // To track who shares the expense
        int sharedByCount; // To track the number of users sharing the expense
    public:
        Expense(string description, double amount, User* paidBy, Group* group, User** sharedBy, int sharedByCount);
        ~Expense();
        string getDescription();
        double getAmount();
        User* getPaidBy();
        Group* getGroup();
        User** getSharedBy();
        int getSharedByCount();
};
#endif