#pragma once
#include "sqlite3.h"
#include <string>
#include <iostream>

#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"

class DatabaseManager {
private:
    sqlite3* db;  // "cánh cửa" vào file .db

public:
    // Mở file database (tạo mới nếu chưa có)
    DatabaseManager(const std::string& path) {
        int result = sqlite3_open(path.c_str(), &db);
        if (result != SQLITE_OK) {
            std::cerr << "Không mở được database: "
                      << sqlite3_errmsg(db) << std::endl;
        } else {
            std::cout << "Database mở thành công!" << std::endl;
            createTables();
        }
    }

    // Đóng file database khi xong
    ~DatabaseManager() {
        sqlite3_close(db);
    }

    // ── SAVE USER ─────────────────────────────────────────────────
    void saveUser(User* user) {
        // INSERT OR IGNORE = nếu username đã tồn tại thì bỏ qua
        // không báo lỗi, tránh trùng lặp
        std::string sql = "INSERT OR IGNORE INTO users (username, password) VALUES ('"
            + user->getUserName() + "', '"
            + user->getPassword() + "');";

        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cerr << "Lỗi lưu user: " << errMsg << std::endl;
            sqlite3_free(errMsg);
        }
    }

    // ── LOAD USERS ────────────────────────────────────────────────
    void loadUsers(User** &users, int &userCount) {
        // Bước 1: "dịch" câu SQL, chưa chạy
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "SELECT username, password FROM users;", -1, &stmt, nullptr);

        // Dùng vector tạm để không cần biết trước số lượng
        std::vector<std::pair<std::string, std::string>> rows;

        // Bước 2: sqlite3_step() = lấy từng hàng một, như iterator
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string username = (char*)sqlite3_column_text(stmt, 0); // cột 0
            std::string password = (char*)sqlite3_column_text(stmt, 1); // cột 1
            rows.push_back({username, password});
        }

        // Bước 3: giải phóng stmt sau khi dùng xong
        sqlite3_finalize(stmt);

        // Chuyển từ vector sang mảng như code cũ của bạn
        userCount = rows.size();
        users = new User*[userCount];
        for (int i = 0; i < userCount; i++)
            users[i] = new User(rows[i].first, rows[i].second);
    }

    // ── SAVE GROUP ────────────────────────────────────────────────
    void saveGroup(Group* group) {
        // 1. Lưu group, lấy id vừa tạo
        std::string sql = "INSERT OR IGNORE INTO groups (group_name) VALUES ('"
            + group->getGroupName() + "');";
        char* errMsg = nullptr;
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        
        // Lấy id của group vừa insert
        int groupId = (int)sqlite3_last_insert_rowid(db);

        // 2. Lưu members
        for (int i = 0; i < group->getMemberCount(); i++) {
            sql = "INSERT OR IGNORE INTO group_members VALUES ("
                + std::to_string(groupId) + ", '"
                + group->getMembers()[i]->getUserName() + "');";
            sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
        }
    }

    // ── LOAD GROUPS ───────────────────────────────────────────────
    void loadGroups(Group** &groups, int &groupCount, User** users, int userCount) {
        // Helper: tìm User* từ username
        auto findUser = [&](const std::string& name) -> User* {
            for (int i = 0; i < userCount; i++)
                if (users[i]->getUserName() == name) return users[i];
            return nullptr;
        };

        sqlite3_stmt* stmt;

        // 1. Load tất cả groups
        sqlite3_prepare_v2(db, "SELECT id, group_name FROM groups;", -1, &stmt, nullptr);
        std::vector<std::pair<int, std::string>> groupRows;
        while (sqlite3_step(stmt) == SQLITE_ROW)
            groupRows.push_back({sqlite3_column_int(stmt, 0),
                                (char*)sqlite3_column_text(stmt, 1)});
        sqlite3_finalize(stmt);

        groupCount = groupRows.size();
        groups = new Group*[groupCount];

        for (int i = 0; i < groupCount; i++) {
            int gid = groupRows[i].first;
            groups[i] = new Group(groupRows[i].second);
            
            // 2. Load members của group này
            std::string sql = "SELECT username FROM group_members WHERE group_id="
                            + std::to_string(gid) + ";";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                User* u = findUser((char*)sqlite3_column_text(stmt, 0));
                if (u) groups[i]->addMember(u);
            }
            sqlite3_finalize(stmt);

            // 3. Load expenses của group này
            sql = "SELECT id, description, amount, paid_by FROM expenses WHERE group_id="
                + std::to_string(gid) + ";";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

            // Sửa lại tuple — bỏ int cuối
            std::vector<std::tuple<int, std::string, double, std::string>> expRows;
            while (sqlite3_step(stmt) == SQLITE_ROW)
                expRows.push_back({sqlite3_column_int(stmt, 0),
                                (char*)sqlite3_column_text(stmt, 1),
                                sqlite3_column_double(stmt, 2),
                                (char*)sqlite3_column_text(stmt, 3)});
            sqlite3_finalize(stmt);

            // Sửa lại vòng lặp — bỏ sharedByCount
            for (auto& [eid, desc, amt, paidByName] : expRows) {
                User* paidBy = findUser(paidByName);
                sql = "SELECT username FROM expense_participants WHERE expense_id="
                    + std::to_string(eid) + ";";
                sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
                std::vector<User*> shared;
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                    User* u = findUser((char*)sqlite3_column_text(stmt, 0));
                    if (u) shared.push_back(u);
                }
                sqlite3_finalize(stmt);

                // shared.size() thay cho sharedByCount
                User** sharedArr = new User*[shared.size()];
                for (int k = 0; k < (int)shared.size(); k++)
                    sharedArr[k] = shared[k];

                groups[i]->addExpense(
                    new Expense(desc, amt, paidBy, groups[i], sharedArr, (int)shared.size())
                );
            }

            // 4. Load payments của group này
            sql = "SELECT paid_by, paid_to, amount FROM payments WHERE group_id="
                + std::to_string(gid) + ";";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                User* paidBy = findUser((char*)sqlite3_column_text(stmt, 0));
                User* paidTo = findUser((char*)sqlite3_column_text(stmt, 1));
                double amt   = sqlite3_column_double(stmt, 2);
                groups[i]->addPayment(new Payment(paidBy, paidTo, amt, groups[i]));
            }
            sqlite3_finalize(stmt);

            groups[i]->calculateDebts();
        }
    }

    void saveExpense(Expense* e, int groupId) {
        std::string sql = "INSERT INTO expenses (group_id, description, amount, paid_by) VALUES ("
            + std::to_string(groupId) + ", '"
            + e->getDescription() + "', "
            + std::to_string(e->getAmount()) + ", '"
            + e->getPaidBy()->getUserName() + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);

        int expId = (int)sqlite3_last_insert_rowid(db);
        for (int k = 0; k < e->getSharedByCount(); k++) {
            sql = "INSERT OR IGNORE INTO expense_participants VALUES ("
                + std::to_string(expId) + ", '"
                + e->getSharedBy()[k]->getUserName() + "');";
            sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
        }
    }

    void savePayment(Payment* p, int groupId) {
        std::string sql = "INSERT INTO payments (group_id, paid_by, paid_to, amount) VALUES ("
            + std::to_string(groupId) + ", '"
            + p->getPaidBy()->getUserName() + "', '"
            + p->getPaidTo()->getUserName() + "', "
            + std::to_string(p->getAmount()) + ");";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
    }

    void saveMembership(User* u, int groupId) {
        std::string sql = "INSERT OR IGNORE INTO group_members VALUES ("
            + std::to_string(groupId) + ", '"
            + u->getUserName() + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
    }

    int getGroupId(const std::string& groupName, const std::string& username = "") {
        sqlite3_stmt* stmt;
        std::string sql;
        
        if (username.empty()) {
            sql = "SELECT id FROM groups WHERE group_name='" + groupName + "';";
        } else {
            // Chỉ lấy group mà user này là member
            sql = R"(
                SELECT g.id FROM groups g
                JOIN group_members gm ON g.id = gm.group_id
                WHERE g.group_name=')" + groupName + "' AND gm.username='" + username + "';";
        }
        
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        int id = -1;
        if (sqlite3_step(stmt) == SQLITE_ROW)
            id = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return id;
    }

    sqlite3* getDb() { return db; }

    // -------------------------------- server.cpp--------------------------------

    bool checkLogin(const std::string& username, const std::string& password) {
        sqlite3_stmt* stmt;
        std::string sql = "SELECT password FROM users WHERE username='" + username + "';";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

        bool success = false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string storedPassword = (char*)sqlite3_column_text(stmt, 0);
            success = (storedPassword == password);
        }
        sqlite3_finalize(stmt);
        return success;
    }

    // Tạo group mới và thêm user vào làm member
    void createGroup(const std::string& groupName, const std::string& username) {
        // Insert group
        std::string sql = "INSERT INTO groups (group_name) VALUES ('" + groupName + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);

        // Lấy id vừa tạo
        int groupId = (int)sqlite3_last_insert_rowid(db);

        // Thêm user vào group
        sql = "INSERT OR IGNORE INTO group_members VALUES ("
            + std::to_string(groupId) + ", '" + username + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
    }

    // Lấy danh sách tên group của 1 user
    std::vector<std::string> getGroupsByUser(const std::string& username) {
        sqlite3_stmt* stmt;
        std::string sql = R"(
            SELECT g.group_name 
            FROM groups g
            JOIN group_members gm ON g.id = gm.group_id
            WHERE gm.username = ')" + username + "';";

        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

        std::vector<std::string> groups;
        while (sqlite3_step(stmt) == SQLITE_ROW)
            groups.push_back((char*)sqlite3_column_text(stmt, 0));
        sqlite3_finalize(stmt);
        return groups;
    }

    // Lấy members của group
    std::vector<std::string> getMembersByGroup(const std::string& groupName) {
        sqlite3_stmt* stmt;
        std::string sql = R"(
            SELECT gm.username FROM group_members gm
            JOIN groups g ON g.id = gm.group_id
            WHERE g.group_name = ')" + groupName + "';";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        std::vector<std::string> members;
        while (sqlite3_step(stmt) == SQLITE_ROW)
            members.push_back((char*)sqlite3_column_text(stmt, 0));
        sqlite3_finalize(stmt);
        return members;
    }

    // Thêm member vào group
    bool addMemberToGroup(const std::string& groupName, const std::string& username) {
        // Kiểm tra user tồn tại không
        sqlite3_stmt* stmt;
        std::string sql = "SELECT id FROM users WHERE username='" + username + "';";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        bool userExists = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        if (!userExists) return false;

        // Lấy group id
        int groupId = getGroupId(groupName);
        if (groupId == -1) return false;

        // Thêm vào group_members
        sql = "INSERT OR IGNORE INTO group_members VALUES ("
            + std::to_string(groupId) + ", '" + username + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
        return true;
    }

    // Tạo expense
    void createExpense(const std::string& groupName, const std::string& desc,
                    double amount, const std::string& paidBy,
                    const std::vector<std::string>& sharedBy) {
        int groupId = getGroupId(groupName);
        if (groupId == -1) return;

        std::string sql = "INSERT INTO expenses (group_id, description, amount, paid_by) VALUES ("
            + std::to_string(groupId) + ", '"
            + desc + "', "
            + std::to_string(amount) + ", '"
            + paidBy + "');";
        sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);

        int expId = (int)sqlite3_last_insert_rowid(db);
        for (auto& u : sharedBy) {
            sql = "INSERT OR IGNORE INTO expense_participants VALUES ("
                + std::to_string(expId) + ", '" + u + "');";
            sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
        }
    }

    // Tạo payment
    void createPayment(const std::string& groupName, const std::string& paidBy,
                    const std::string& paidTo, double amount) {
        int groupId = getGroupId(groupName);
        if (groupId == -1) return;

        const char* sql = "INSERT INTO payments (group_id, paid_by, paid_to, amount) VALUES (?,?,?,?);";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, groupId);
        sqlite3_bind_text(stmt, 2, paidBy.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, paidTo.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 4, amount);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    // Tính và lấy debts của group
    std::vector<std::tuple<std::string,std::string,double>> getDebtsByGroup(const std::string& groupName) {
        int groupId = getGroupId(groupName);
        std::map<std::string, double> balance; // username → số dư

        // Tính balance từ expenses
        sqlite3_stmt* stmt;
        std::string sql = "SELECT id, amount, paid_by FROM expenses WHERE group_id="
            + std::to_string(groupId) + ";";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int expId      = sqlite3_column_int(stmt, 0);
            double amount  = sqlite3_column_double(stmt, 1);
            std::string paidBy = (char*)sqlite3_column_text(stmt, 2);

            // Lấy số người chia
            sqlite3_stmt* stmt2;
            std::string sql2 = "SELECT username FROM expense_participants WHERE expense_id="
                + std::to_string(expId) + ";";
            sqlite3_prepare_v2(db, sql2.c_str(), -1, &stmt2, nullptr);
            std::vector<std::string> participants;
            while (sqlite3_step(stmt2) == SQLITE_ROW)
                participants.push_back((char*)sqlite3_column_text(stmt2, 0));
            sqlite3_finalize(stmt2);

            if (participants.empty()) continue;
            double share = amount / participants.size();

            // Người trả được cộng tiền
            balance[paidBy] += amount;
            // Người chia bị trừ tiền
            for (auto& u : participants)
                balance[u] -= share;
        }
        sqlite3_finalize(stmt);

        // Tính balance từ payments
        sql = "SELECT paid_by, paid_to, amount FROM payments WHERE group_id="
            + std::to_string(groupId) + ";";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string paidBy = (char*)sqlite3_column_text(stmt, 0);
            std::string paidTo = (char*)sqlite3_column_text(stmt, 1);
            double amt         = sqlite3_column_double(stmt, 2);
            balance[paidBy] += amt; // người trả giảm nợ
            balance[paidTo] -= amt; // người nhận giảm credit
        }
        sqlite3_finalize(stmt);

        // Tính debts từ balance
        // Người có balance âm → nợ người có balance dương
        std::vector<std::tuple<std::string,std::string,double>> debts;
        std::vector<std::pair<std::string,double>> pos, neg;
        for (auto& [u, b] : balance) {
            if (b > 0.01)  pos.push_back({u, b});
            if (b < -0.01) neg.push_back({u, -b});
        }

        int i = 0, j = 0;
        while (i < (int)pos.size() && j < (int)neg.size()) {
            double settled = std::min(pos[i].second, neg[j].second);
            debts.push_back({neg[j].first, pos[i].first, settled});
            pos[i].second -= settled;
            neg[j].second -= settled;
            if (pos[i].second < 0.01) i++;
            if (neg[j].second < 0.01) j++;
        }

        return debts;
    }


private:
    void createTables() {
        // Câu SQL tạo bảng — IF NOT EXISTS nghĩa là
        // "chỉ tạo nếu chưa có, không báo lỗi nếu đã tồn tại"
        const char* sql = R"(
            CREATE TABLE IF NOT EXISTS users (
                id       INTEGER PRIMARY KEY AUTOINCREMENT,
                username TEXT UNIQUE NOT NULL,
                password TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS groups (
                id         INTEGER PRIMARY KEY AUTOINCREMENT,
                group_name TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS group_members (
                group_id INTEGER,
                username TEXT,
                PRIMARY KEY (group_id, username)
            );
            CREATE TABLE IF NOT EXISTS expenses (
                id          INTEGER PRIMARY KEY AUTOINCREMENT,
                group_id    INTEGER,
                description TEXT,
                amount      REAL,
                paid_by     TEXT
            );
            CREATE TABLE IF NOT EXISTS expense_participants (
                expense_id INTEGER,
                username   TEXT,
                PRIMARY KEY (expense_id, username)
            );
            CREATE TABLE IF NOT EXISTS payments (
                id       INTEGER PRIMARY KEY AUTOINCREMENT,
                group_id INTEGER,
                paid_by  TEXT,
                paid_to  TEXT,
                amount   REAL
            );
        )";

        char* errMsg = nullptr;
        int result = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
        if (result != SQLITE_OK) {
            std::cerr << "Lỗi tạo bảng: " << errMsg << std::endl;
            sqlite3_free(errMsg);  // bắt buộc phải free sau khi dùng
        } else {
            std::cout << "Các bảng đã sẵn sàng!" << std::endl;
        }
    }
};