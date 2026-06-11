#include<iostream>
#include <string>
#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

Expense::Expense(string description, double amount, User* paidBy, Group* group, User** sharedBy, int sharedByCount) {
    this->description = description;
    this->amount = amount;
    this->paidBy = paidBy;
    this->group = group;
    this->sharedBy = sharedBy;
    this->sharedByCount = sharedByCount;
}

Expense::~Expense() {
    delete[] sharedBy; // Clean up the dynamically allocated sharedBy array
    // No dynamic memory to free in this class
}

string Expense::getDescription() {
    return description;
}

double Expense::getAmount() {
    return amount;
}

User* Expense::getPaidBy() {
    return paidBy;
}

Group* Expense::getGroup() {
    return group;
}

User** Expense::getSharedBy() {
    return sharedBy;
}

int Expense::getSharedByCount() {
    return sharedByCount;
}

