#ifndef PAYMENT_H
#define PAYMENT_H
#include <string>
using namespace std;

class Group;
class User;
class Expense;
class Debt;

class Payment {
    private:
        User* paidBy; // To track who made the payment
        User* paidTo; // To track who received the payment
        double amount; // To track the amount of the payment
        Group* group; // To track which group the payment belongs to
    public:
        Payment(User* paidBy, User* paidTo, double amount, Group* group);
        ~Payment();
        User* getPaidBy();
        User* getPaidTo();
        double getAmount();
        Group* getGroup();
};
#endif