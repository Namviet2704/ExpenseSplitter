#ifndef GROUP_H
#define GROUP_H
#include <string>
using namespace std;

class User;
class Payment;
class Expense;
class Debt;

class Group {
    private: 
        string groupName;
        User** members; // To manage the members of the group
        int memberCount;
        Expense** expenses; // To manage the expenses associated with the group
        int expensesCount;
        Payment** payments; // To manage the payments associated with the group
        int paymentsCount;
        Debt** debts; // To manage the debts associated with the group (Who owes who)
        int debtsCount;
    public:
        Group(string groupName);
        ~Group();
        string getGroupName();
        void addMember(User* user); // To add a member to the group
        void removeMember(User* user);
        void addExpense(Expense* expense); // To add an expense to the group
        void removeExpense(Expense* expense); 
        void addPayment(Payment* payment); // To add a payment to the group
        void removePayment(Payment* payment);
        int getdebtsCount();
        Expense** getExpenses() { return expenses; }
        Payment** getPayments() { return payments; }
        int getExpenseCount() { return expensesCount; }
        int getPaymentCount() { return paymentsCount; }
        Debt** getDebts();
        void calculateDebts();
        int getMemberCount();
        User** getMembers();
};
#endif