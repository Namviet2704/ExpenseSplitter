#include<bits/stdc++.h>
#include<fstream>
#include<sstream>
#include "database.h"

#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

using namespace std;

void UI(User* &user, User** &users, int &userCount, Group** &groups, int &groupCount, DatabaseManager &db) {
    cout << "Login successful! Welcome, " << user->getUserName() << "!" << endl;
    char choice;
    while (true) {
        cout << "Please select an option:" << endl;
        cout << "1. Create Group" << endl;
        cout << "2. Add Member to Group" << endl;
        cout << "3. Create Expense" << endl;
        cout << "4. Make Payment" << endl;
        cout << "5. View Debts" << endl;
        cout << "6. Logout" << endl;
        cin >> choice;
        if (choice == '1') {
            string groupName;
            cout << "Enter group name: ";
            cin >> groupName;
            Group** newGroups = new Group*[groupCount + 1];
            for (int i = 0; i < groupCount; i++)
                newGroups[i] = groups[i];
            newGroups[groupCount] = user->createGroup(groupName);
            delete[] groups;
            groups = newGroups;
            groupCount++;
            db.saveGroup(groups[groupCount - 1]);
            cout << "Group created successfully!" << endl;
        } else if(choice == '2') {
            string groupName;
            cout << "Enter group name: ";
            cin >> groupName;
            Group* group = nullptr;
            for (int i = 0; i < user->getGroupCount(); i++) {
                if (user->getGroups()[i]->getGroupName() == groupName) {
                    group = user->getGroups()[i];
                    break;
                }
            }
            if(group == nullptr) {
                cout << "Group not found. Please try again." << endl;
                continue;
            }
            cout << "Enter username of the member to add: ";
            string memberName;
            cin >> memberName;
            bool find = false;
            for (int i = 0; i < userCount; i++) {
                if (users[i]->getUserName() == memberName) {
                    group->addMember(users[i]);
                    db.saveMembership(users[i], db.getGroupId(group->getGroupName()));
                    find = true;
                    break;
                }
            }
            if(!find) {
                cout << "User not found. Please try again." << endl;
                continue;
            }
            cout << "Member added successfully!" << endl;
        } else if (choice == '3') {
            string description;
            double amount;
            Group* group = nullptr; // To track which group the expense belongs to
            User** sharedBy; // To track who shares the expense
            User* paidBy = nullptr; // The user who is creating the expense is the one who paid for it
            int sharedByCount;
            string groupName, paidByName;
            cout << "Enter expense description: ";
            cin.ignore(); // To ignore the newline character left in the input buffer
            getline(cin, description);
            cout << "Enter expense amount: ";
            cin >> amount;
            cout << "Enter group name: ";
            cin >> groupName;
            for (int i = 0; i < user->getGroupCount(); i++) {
                if (user->getGroups()[i]->getGroupName() == groupName) {
                    group = user->getGroups()[i];
                    break;
                }
            }
            if(group == nullptr) {
                cout << "Group not found. Please try again." << endl;
                continue;
            }
            cout << "Enter username of the person who paid for the expense: ";
            cin >> paidByName;
            bool found = false;
            for (int i = 0; i < group->getMemberCount(); i++) {
                if (group->getMembers()[i]->getUserName() == paidByName) {
                    paidBy = group->getMembers()[i];
                    found = true;
                    break;
                }
            }
            if (!found) {
                cout << "User who paid for the expense not found in the group. Please try again." << endl;
                continue;
            }
            cout << "Enter number of people sharing the expense: ";
            cin >> sharedByCount;
            sharedBy = new User*[sharedByCount];
            for (int i = 0; i < sharedByCount; i++) {
                cout << "Enter username of person sharing the expense: ";
                string sharedByName;
                cin >> sharedByName;
                bool found = false;
                for (int j = 0; j < group->getMemberCount(); j++) {
                    if (group->getMembers()[j]->getUserName() == sharedByName) {
                        sharedBy[i] = group->getMembers()[j];
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    cout << "User not found in the group. Please try again." << endl;
                    delete[] sharedBy;
                    sharedBy = nullptr;
                    break;
                }
            }
            if (sharedBy == nullptr) {
                continue;
            }
            Expense* expense = new Expense(description, amount, paidBy, group, sharedBy, sharedByCount);
            group->addExpense(expense);
            group->calculateDebts(); // Recalculate debts after adding a new expense
            int groupId = db.getGroupId(group->getGroupName());
            db.saveExpense(expense, groupId);
            // delete[] sharedBy; // Clean up the temporary sharedBy array
            cout << "Expense created successfully!" << endl;
        } else if (choice == '5') {
            user->listDebts();
        } else if (choice == '4') {
            string groupName, paidByName, paidToName;
            double amount;
            Group* group = nullptr;
            User* paidBy = nullptr;
            User* paidTo = nullptr;
            cout << "Enter group name: ";
            cin >> groupName;
            for (int i = 0; i < user->getGroupCount(); i++) {
                if (user->getGroups()[i]->getGroupName() == groupName) {
                    group = user->getGroups()[i];
                    break;
                }
            }
            if(group == nullptr) {
                cout << "Group not found. Please try again." << endl;
                continue;
            }
            cout << "Enter username of the person who made the payment: ";
            cin >> paidByName;
            bool found = false;
            for (int i = 0; i < group->getMemberCount(); i++) {
                if (group->getMembers()[i]->getUserName() == paidByName) {
                    paidBy = group->getMembers()[i];
                    found = true;
                    break;
                }
            }
            if (!found) {
                cout << "User not found in the group. Please try again." << endl;
                continue;
            }
            cout << "Enter username of the person who received the payment: ";
            cin >> paidToName;
            found = false;
            for (int i = 0; i < group->getMemberCount(); i++) {
                if (group->getMembers()[i]->getUserName() == paidToName) {
                    paidTo = group->getMembers()[i];
                    found = true;
                    break;
                }
            }
            if (!found) {
                cout << "User not found in the group. Please try again." << endl;
                continue;
            }
            cout << "Enter payment amount: ";
            cin >> amount;
            Payment* payment = new Payment(paidBy, paidTo, amount, group);
            group->addPayment(payment);
            group->calculateDebts(); // Recalculate debts after adding a new payment
            int groupId = db.getGroupId(group->getGroupName());
            db.savePayment(payment, groupId);
            cout << "Payment recorded successfully!" << endl;
        } else if(choice == '6') {
            cout << "Logging out..." << endl;
            break;
        } else {
            cout << "Invalid choice. Please try again." << endl;
        }
    }
    return;
}

int main() {
    DatabaseManager db("D:\\University\\PersonalProject\\ExpenseSplitter\\expense_app.db");
    User** users = nullptr;// To store the users in the app
    Group** groups = nullptr; // To store the groups in the app
    int userCount = 0, groupCount = 0;
    db.loadUsers(users, userCount);
    db.loadGroups(groups, groupCount, users, userCount);
    // Tính lại debts sau khi đã gán xong
    for (int i = 0; i < groupCount; i++) {
        groups[i]->calculateDebts();
    }
    cout << "Welcome to the Expense Sharing App!" << endl;
    while(true) {
        cout << "Please select an option:" << endl;
        cout << "1. Create User" << endl;
        cout << "2. Login" << endl;
        cout << "3. Exit" << endl;
        cout << "4. Clear Data and Exit" << endl;
        char choice;
        cin >> choice;
        if (choice == '1') {
            string name, password;
            cout << "Enter name: ";
            cin >> name;
            cout << "Enter password: ";
            cin >> password;
            // Creating a user:
            User** newUsers = new User*[userCount + 1];
            for (int i = 0; i < userCount; i++)
                newUsers[i] = users[i];         // copy pointers, not objects
            newUsers[userCount] = new User(name, password);  // stable heap address
            delete[] users;
            users = newUsers;
            userCount++;
            db.saveUser(users[userCount - 1]);
            // Now &users[i] never moves — group member pointers stay valid
            cout << "User created successfully!" << endl;
        } 
        else if (choice == '2') {
            string name, password;
            cout << "Enter name: ";
            cin >> name;
            int found = 0;
            for(int i = 0; i < userCount; i++) {
                if (users[i]->getUserName() == name) {
                    found = 1;
                    int wrongAttempts = 0;
                    while (wrongAttempts <= 5) {
                        cout << "Enter password: ";
                        cin >> password;
                        if (users[i]->checkPassword(password)) {
                            found = 2;
                            UI(users[i], users, userCount, groups, groupCount, db);
                            break;
                        } else {
                            cout << "Incorrect password. Please try again." << endl;
                            wrongAttempts++;
                        }
                    }
                }
            }
            if(found == 0)
                cout << "User not found. Please register first." << endl;
            if(found == 1)
                cout << "You have entered 5 incorrect passwords. Please try again." << endl;
        }
        else if (choice == '3') {
            cout << "Exiting the app. Goodbye!" << endl;
            delete[] users;
            delete[] groups;
            break;
        } if (choice == '4') {
            cout << "Exiting the app. Goodbye!" << endl;
            delete[] users;
            delete[] groups;
            userCount = 0;
            groupCount = 0;
            const char* sql = R"(
                DELETE FROM expense_participants;
                DELETE FROM expenses;
                DELETE FROM payments;
                DELETE FROM group_members;
                DELETE FROM groups;
                DELETE FROM users;
            )";
            sqlite3_exec(db.getDb(), sql, nullptr, nullptr, nullptr);
            cout << "Data cleared!" << endl;
            break;
        } else {
            cout << "Invalid choice. Please try again." << endl;
        }
    }
    return 0;
}