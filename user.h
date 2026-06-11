#ifndef USER_H
#define USER_H
#include <string>
using namespace std;

class Group;
class Payment;
class Expense;
class Debt;

class User {
    private: 
        string userName;
        string password;
        Group** groups;
        int groupCount;
        Expense** expenses; // To manage the expenses associated with the user
        int expensesCount;

    public:
        User(string userName, string password);
        User();
        User(const User& other);
        ~User();
        string getUserName();
        string getPassword() { return password; } // For saving data to file
        bool checkPassword(string password); // For login authentication
        double getBalance();
        void addGroup(Group* group); // To add a group to the user's list of groups
        void removeGroup(Group* group); 
        Group* createGroup(string groupName); // To create a new group and add the user as a member
        void listDebts();
        int getGroupCount();
        Group** getGroups();
};
#endif