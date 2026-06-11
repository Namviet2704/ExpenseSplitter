#include<iostream>
#include<algorithm>
#include <string>
#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

Group::Group(string groupName) {
    this->groupName = groupName;
    this->members = nullptr;
    this->memberCount = 0;
    this->expenses = nullptr;
    this->expensesCount = 0;
    this->debts = nullptr;
    this->debtsCount = 0;
    this->payments = nullptr;
    this->paymentsCount = 0;
}

Group::~Group() {
    delete[] members;
    for (int i = 0; i < expensesCount; i++)
        delete expenses[i];
    delete[] expenses;
    for (int i = 0; i < debtsCount; i++)
        delete debts[i];
    delete[] debts;
    for (int i = 0; i < paymentsCount; i++)
        delete payments[i];
    delete[] payments;
}

string Group::getGroupName() {
    return groupName;
}   

void Group::addMember(User* user) {
    User** newMembers = new User*[memberCount + 1];
    for (int i = 0; i < memberCount; i++)
        newMembers[i] = members[i];
    
    newMembers[memberCount] = user;

    delete[] members;

    members = newMembers;
    memberCount++;

    user->addGroup(this); // Add this group to the user's list of groups
    return;
}

void Group::removeMember(User* user) {
    int index = -1;
    for (int i = 0; i < memberCount; i++) {
        if (members[i] == user) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        User** newMembers = new User*[memberCount - 1];
        for (int i = 0, j = 0; i < memberCount; i++) {
            if (i != index) {
                newMembers[j++] = members[i];
            }
        }
        delete[] members;
        members = newMembers;
        memberCount--;
    }
    return;
}

void Group::addExpense(Expense* expense) {
    Expense** newExpenses = new Expense*[expensesCount + 1];
    for (int i = 0; i < expensesCount; i++)
        newExpenses[i] = expenses[i];
    
    newExpenses[expensesCount] = expense;

    delete[] expenses;

    expenses = newExpenses;
    expensesCount++;
    return;
}

void Group::removeExpense(Expense* expense) {
    int index = -1;
    for (int i = 0; i < expensesCount; i++) {
        if (expenses[i] == expense) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        Expense** newExpenses = new Expense*[expensesCount - 1];
        for (int i = 0, j = 0; i < expensesCount; i++) {
            if (i != index) {
                newExpenses[j++] = expenses[i];
            }
        }
        delete[] expenses;
        expenses = newExpenses;
        expensesCount--;
    }
    return;
}

void Group::addPayment(Payment* payment) {
    Payment** newPayments = new Payment*[paymentsCount + 1];
    for (int i = 0; i < paymentsCount; i++)
        newPayments[i] = payments[i];
    
    newPayments[paymentsCount] = payment;

    delete[] payments;

    payments = newPayments;
    paymentsCount++;
    return;
}

void Group::removePayment(Payment* payment) {
    int index = -1;
    for (int i = 0; i < paymentsCount; i++) {
        if (payments[i] == payment) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        Payment** newPayments = new Payment*[paymentsCount - 1];
        for (int i = 0, j = 0; i < paymentsCount; i++) {
            if (i != index) {
                newPayments[j++] = payments[i];
            }
        }
        delete[] payments;
        payments = newPayments;
        paymentsCount--;
    }
    return;
}

void Group::calculateDebts() {
    // This function will calculate the debts based on the expenses and payments in the group
    // It will update the debts array accordingly
    // The implementation of this function will depend on the logic of how debts are calculated based on expenses and payments
    double* balances = new double[memberCount]();
    for(int i = 0; i < memberCount; i++) {
        balances[i] = 0.0;
    }

    for (int i = 0; i < expensesCount; i++) {
        Expense* expense = expenses[i];
        User* paidBy = expense->getPaidBy();
        User** sharedBy = expense->getSharedBy();
        int sharedByCount = expense->getSharedByCount();
        double amountPerPerson = expense->getAmount() / sharedByCount;
        for(int k = 0; k < memberCount; k++) {
            if (members[k] == paidBy) {
                balances[k] += expense->getAmount();
                break;
            }
        }
        for (int j = 0; j < sharedByCount; j++) {
            for (int k = 0; k < memberCount; k++) {
                if (members[k] == sharedBy[j]) {
                    balances[k] -= amountPerPerson;
                    break;
                }
            }
        }
    }
    
    for (int i = 0; i < paymentsCount; i++) {
        Payment* payment = payments[i];
        User* paidBy = payment->getPaidBy();
        User* paidTo = payment->getPaidTo();
        double amount = payment->getAmount();

        for (int j = 0; j < memberCount; j++) {
            if (members[j] == paidBy) {
                balances[j] += amount; // The payer's balance increases because they paid someone else, and balance is calculated as amount owed to others minus amount owed by others
            } else if (members[j] == paidTo) {
                balances[j] -= amount;
            }
        }
    }

    pair<User*, double>* userBalances = new pair<User*, double>[memberCount];
    for (int i = 0; i < memberCount; i++) {
        userBalances[i] = make_pair(members[i], balances[i]);
    }
    
    sort(userBalances, userBalances + memberCount, [](const pair<User*, double>& a, const pair<User*, double>& b) {
        return a.second < b.second;
    });

    for(int i = 0; i < debtsCount; i++) {
        delete debts[i];
    }
    delete[] debts;
    debts = nullptr;
    debtsCount = 0;

    int i = 0, j = memberCount - 1;
    while (i < j) {
        if (userBalances[i].second == 0) {
            i++;
            continue;
        }
        if (userBalances[j].second == 0) {
            j--;
            continue;
        }
        
        double amount = min(-userBalances[i].second, userBalances[j].second);
        userBalances[i].second += amount;
        userBalances[j].second -= amount;
        debtsCount++;
        Debt** newDebts = new Debt*[debtsCount];
        for (int k = 0; k < debtsCount - 1; k++) {
            newDebts[k] = debts[k];
        }
        newDebts[debtsCount - 1] = new Debt(userBalances[i].first, userBalances[j].first, amount);
        delete[] debts;
        debts = newDebts;
    }
    delete[] userBalances;
    delete[] balances;
    return;
}


Debt** Group::getDebts() {
    return debts;
}

int Group::getdebtsCount() {
    return debtsCount;
}

int Group::getMemberCount() {
    return memberCount;
}

User** Group::getMembers() {
    return members;
}