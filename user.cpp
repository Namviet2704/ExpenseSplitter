#include<iostream>
#include <string>
#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

User::User(string userName, string password) {
    this->userName = userName;
    this->password = password;
    this->groups = nullptr;
    this->groupCount = 0;
    this->expenses = nullptr;
    this->expensesCount = 0;
}

User::User() {
    this->userName = "";
    this->password = "";
    this->groups = nullptr;
    this->groupCount = 0;
    this->expenses = nullptr;
    this->expensesCount = 0;
}

User::User(const User& other) {
    this->userName = other.userName;
    this->password = other.password;
    this->groupCount = other.groupCount;
    this->groups = new Group*[groupCount];
    for (int i = 0; i < groupCount; i++)
        this->groups[i] = other.groups[i];
    this->expensesCount = other.expensesCount;
    this->expenses = new Expense*[expensesCount];
    for (int i = 0; i < expensesCount; i++)
        this->expenses[i] = other.expenses[i];
}

User::~User() {
    delete[] groups;
    delete[] expenses;
}

string User::getUserName() {
    return userName;
}

bool User::checkPassword(string password) {
    return this->password == password;
}

double User::getBalance() {
    double balance = 0.0;
    for (int i = 0; i < expensesCount; i++) {
        if (expenses[i]->getPaidBy() == this) {
            balance += expenses[i]->getAmount();
        } else {
            User** sharedBy = expenses[i]->getSharedBy();
            int sharedByCount = expenses[i]->getSharedByCount();
            for (int j = 0; j < sharedByCount; j++) {
                if (sharedBy[j] == this) {
                    balance -= expenses[i]->getAmount() / sharedByCount;
                    break;
                }
            }
        }
    }
    return balance;
}

void User::addGroup(Group* group) {
    Group** newGroups = new Group*[groupCount + 1];
    for (int i = 0; i < groupCount; i++)
        newGroups[i] = groups[i];
    
    newGroups[groupCount] = group;

    delete[] groups;

    groups = newGroups;
    groupCount++;
    return;
}

void User::removeGroup(Group* group) {
    int index = -1;
    for (int i = 0; i < groupCount; i++) {
        if (groups[i] == group) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        Group** newGroups = new Group*[groupCount - 1];
        for (int i = 0, j = 0; i < groupCount; i++) {
            if (i != index) {
                newGroups[j++] = groups[i];
            }
        }
        delete[] groups;
        groups = newGroups;
        groupCount--;
    }
    return;
}

void User::listDebts() {
    // This function will list the debts of the user based on the groups they are part of
    // It will iterate through the groups and calculate the debts based on the expenses and payments in each group
    // The implementation of this function will depend on how you want to display the debts (e.g., print to console, return a list, etc.)
    cout << "Debts for user: " << userName << endl;
    for (int i = 0; i < groupCount; i++) {
        Group* group = groups[i];
        cout << "Group: " << group->getGroupName() << endl;
        Debt** debts = group->getDebts();
        for (int j = 0; j < group->getdebtsCount(); j++) {
            Debt* debt = debts[j];
            if (debt->getOwedBy() == this) {
                cout << "Owes " << debt->getOwedTo()->getUserName() << " $" << debt->getAmount() << " in group " << group->getGroupName() << endl;
            } else if (debt->getOwedTo() == this) {
                cout << "Is owed $" << debt->getAmount() << " by " << debt->getOwedBy()->getUserName() << " in group " << group->getGroupName() << endl;
            }
        }
    }
}

Group* User::createGroup(string groupName) {
    Group* newGroup = new Group(groupName);
    newGroup->addMember(this); // Add the user as a member of the new group
    return newGroup;
}

int User::getGroupCount() {
    return groupCount;
}

Group** User::getGroups() {
    return groups;
}