#include<iostream>
#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

Payment::Payment(User* paidBy, User* paidTo, double amount, Group* group) {
    this->paidBy = paidBy;
    this->paidTo = paidTo;
    this->amount = amount;
    this->group = group;
}

Payment::~Payment() {
    // No dynamic memory to free in this class
}

User* Payment::getPaidBy() {
    return paidBy;
}

User* Payment::getPaidTo() {
    return paidTo;
}

double Payment::getAmount() {
    return amount;
}

Group* Payment::getGroup() {
    return group;
}

