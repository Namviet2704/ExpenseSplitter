#include<iostream>
#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

Debt::Debt(User* owedBy, User* owedTo, double amount) {
    this->owedBy = owedBy;
    this->owedTo = owedTo;
    this->amount = amount;
}

Debt::~Debt() {
    // No dynamic memory to free in this class
}

