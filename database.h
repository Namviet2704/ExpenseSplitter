#pragma once
#include "sqlite3.h"
#include <string>
#include <iostream>
#include <vector>
#include <map>
#include <tuple>

#include "user.h"
#include "group.h"
#include "expense.h"
#include "payment.h"
#include "debt.h"
#include "password.h"

class DatabaseManager {
private:
    sqlite3* db;  // "cánh cửa" vào file .db

public:
    // Một dòng lịch sử chi tiêu, dùng để trả về cho API /expenses (GET)
    struct ExpenseRecord {
        int id;
        std::string description;
        double amount;
        std::string paidBy;
        std::string category;
        std::string createdAt;
        std::vector<std::string> sharedBy;
    };

    // Mở file database (tạo mới nếu chưa có)
    DatabaseManager(const std::string& path) {
        int result = sqlite3_open(path.c_str(), &db);
        if (result != SQLITE_OK) {
            std::cerr << "Không mở được database: "
                      << sqlite3_errmsg(db) << std::endl;
        } else {
            std::cout << "Database mở thành công!" << std::endl;
            createTables();
            migrateExpenseColumns();
        }
    }

    // Đóng file database khi xong
    ~DatabaseManager() {
        sqlite3_close(db);
    }

    // ── SAVE USER ─────────────────────────────────────────────────
    bool saveUser(User* user) {
        sqlite3_stmt* stmt;
        const char* sql = "INSERT INTO users (username, password) VALUES (?, ?);";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;

        std::string username = user->getUserName();
        std::string password = pw::hash(user->getPassword());
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        return ok;
    }

    // ── LOAD USERS ────────────────────────────────────────────────
    void loadUsers(User** &users, int &userCount) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "SELECT username, password FROM users;", -1, &stmt, nullptr);

        std::vector<std::pair<std::string, std::string>> rows;

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string username = (char*)sqlite3_column_text(stmt, 0);
            std::string password = (char*)sqlite3_column_text(stmt, 1);
            rows.push_back({username, password});
        }

        sqlite3_finalize(stmt);

        userCount = rows.size();
        users = new User*[userCount];
        for (int i = 0; i < userCount; i++)
            users[i] = new User(rows[i].first, rows[i].second);
    }

    // ── SAVE GROUP ────────────────────────────────────────────────
    void saveGroup(Group* group) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, "INSERT INTO groups (group_name) VALUES (?);",
                               -1, &stmt, nullptr) != SQLITE_OK)
            return;
        std::string groupName = group->getGroupName();
        sqlite3_bind_text(stmt, 1, groupName.c_str(), -1, SQLITE_TRANSIENT);
        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        if (!ok) return;

        int groupId = (int)sqlite3_last_insert_rowid(db);
        for (int i = 0; i < group->getMemberCount(); i++)
            insertMember(groupId, group->getMembers()[i]->getUserName());
    }

    // ── LOAD GROUPS ───────────────────────────────────────────────
    void loadGroups(Group** &groups, int &groupCount, User** users, int userCount) {
        auto findUser = [&](const std::string& name) -> User* {
            for (int i = 0; i < userCount; i++)
                if (users[i]->getUserName() == name) return users[i];
            return nullptr;
        };

        sqlite3_stmt* stmt;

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

            std::string sql = "SELECT username FROM group_members WHERE group_id="
                            + std::to_string(gid) + ";";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                User* u = findUser((char*)sqlite3_column_text(stmt, 0));
                if (u) groups[i]->addMember(u);
            }
            sqlite3_finalize(stmt);

            sql = "SELECT id, description, amount, paid_by FROM expenses WHERE group_id="
                + std::to_string(gid) + ";";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

            std::vector<std::tuple<int, std::string, double, std::string>> expRows;
            while (sqlite3_step(stmt) == SQLITE_ROW)
                expRows.push_back({sqlite3_column_int(stmt, 0),
                                (char*)sqlite3_column_text(stmt, 1),
                                sqlite3_column_double(stmt, 2),
                                (char*)sqlite3_column_text(stmt, 3)});
            sqlite3_finalize(stmt);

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

                User** sharedArr = new User*[shared.size()];
                for (int k = 0; k < (int)shared.size(); k++)
                    sharedArr[k] = shared[k];

                groups[i]->addExpense(
                    new Expense(desc, amt, paidBy, groups[i], sharedArr, (int)shared.size())
                );
            }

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
        std::vector<std::string> sharedBy;
        for (int k = 0; k < e->getSharedByCount(); k++)
            sharedBy.push_back(e->getSharedBy()[k]->getUserName());
        createExpense(groupId, e->getDescription(), e->getAmount(),
                      e->getPaidBy()->getUserName(), sharedBy);
    }

    void savePayment(Payment* p, int groupId) {
        createPayment(groupId, p->getPaidBy()->getUserName(),
                      p->getPaidTo()->getUserName(), p->getAmount());
    }

    void saveMembership(User* u, int groupId) {
        insertMember(groupId, u->getUserName());
    }

    // Vẫn giữ lại bản tra theo tên (dùng nội bộ, ví dụ createGroup) —
    // nhưng các route API giờ không dùng hàm này nữa để tránh lỗi encode
    // URL với tên có dấu/khoảng trắng.
    int getGroupId(const std::string& groupName, const std::string& username = "") {
        const char* sql = username.empty()
            ? "SELECT id FROM groups WHERE group_name=?;"
            : "SELECT g.id FROM groups g "
              "JOIN group_members gm ON g.id = gm.group_id "
              "WHERE g.group_name=? AND gm.username=?;";

        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return -1;
        sqlite3_bind_text(stmt, 1, groupName.c_str(), -1, SQLITE_TRANSIENT);
        if (!username.empty())
            sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);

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
        const char* sql = "SELECT password FROM users WHERE username=?;";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

        bool success = false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string storedPassword = (const char*)sqlite3_column_text(stmt, 0);
            success = pw::verify(password, storedPassword);
        }
        sqlite3_finalize(stmt);
        return success;
    }

    // Tạo group, trả về id vừa tạo, hoặc -1 nếu lỗi
    int createGroup(const std::string& groupName, const std::string& username) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, "INSERT INTO groups (group_name) VALUES (?);",
                               -1, &stmt, nullptr) != SQLITE_OK)
            return -1;
        sqlite3_bind_text(stmt, 1, groupName.c_str(), -1, SQLITE_TRANSIENT);
        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        if (!ok) return -1;

        int groupId = (int)sqlite3_last_insert_rowid(db);
        return insertMember(groupId, username) ? groupId : -1;
    }

    // Trả về danh sách (id, tên) group của user — id dùng để gọi các API
    // khác, tên chỉ để hiển thị
    std::vector<std::pair<int, std::string>> getGroupsByUser(const std::string& username) {
        std::vector<std::pair<int, std::string>> groups;
        sqlite3_stmt* stmt;
        const char* sql =
            "SELECT g.id, g.group_name FROM groups g "
            "JOIN group_members gm ON g.id = gm.group_id "
            "WHERE gm.username=?;";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return groups;
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

        while (sqlite3_step(stmt) == SQLITE_ROW)
            groups.push_back({sqlite3_column_int(stmt, 0),
                             (const char*)sqlite3_column_text(stmt, 1)});
        sqlite3_finalize(stmt);
        return groups;
    }

    // ── Các hàm dưới đây nhận groupId (int) thay vì tên group ────────
    // An toàn tuyệt đối với tên group có dấu/khoảng trắng, vì id không
    // bao giờ cần encode URL.

    std::vector<std::string> getMembersByGroup(int groupId) {
        sqlite3_stmt* stmt;
        std::string sql = "SELECT username FROM group_members WHERE group_id="
            + std::to_string(groupId) + ";";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        std::vector<std::string> members;
        while (sqlite3_step(stmt) == SQLITE_ROW)
            members.push_back((char*)sqlite3_column_text(stmt, 0));
        sqlite3_finalize(stmt);
        return members;
    }

    bool isMemberOfGroup(int groupId, const std::string& username) {
        sqlite3_stmt* stmt;
        const char* sql = "SELECT 1 FROM group_members WHERE group_id=? AND username=?;";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_int(stmt, 1, groupId);
        sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);
        bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        return exists;
    }

    bool addMemberToGroup(int groupId, const std::string& username) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, "SELECT id FROM users WHERE username=?;",
                               -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        bool userExists = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        if (!userExists) return false;

        return insertMember(groupId, username);
    }

    // Tạo expense — nhận groupId trực tiếp, có thêm category (mặc định "Khác").
    // Trả về false nếu không lưu được.
    bool createExpense(int groupId, const std::string& desc,
                    double amount, const std::string& paidBy,
                    const std::vector<std::string>& sharedBy,
                    const std::string& category = "Khác") {
        std::string safeCategory = category.empty() ? "Khác" : category;

        sqlite3_stmt* stmt;
        const char* sql = "INSERT INTO expenses (group_id, description, amount, paid_by, category) "
                          "VALUES (?,?,?,?,?);";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_int(stmt, 1, groupId);
        sqlite3_bind_text(stmt, 2, desc.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 3, amount);
        sqlite3_bind_text(stmt, 4, paidBy.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, safeCategory.c_str(), -1, SQLITE_TRANSIENT);
        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        if (!ok) return false;

        int expId = (int)sqlite3_last_insert_rowid(db);
        for (auto& u : sharedBy) {
            if (sqlite3_prepare_v2(db, "INSERT OR IGNORE INTO expense_participants VALUES (?,?);",
                                   -1, &stmt, nullptr) != SQLITE_OK)
                return false;
            sqlite3_bind_int(stmt, 1, expId);
            sqlite3_bind_text(stmt, 2, u.c_str(), -1, SQLITE_TRANSIENT);
            ok = (sqlite3_step(stmt) == SQLITE_DONE) && ok;
            sqlite3_finalize(stmt);
        }
        return ok;
    }

    // Trả về false nếu không lưu được
    bool createPayment(int groupId, const std::string& paidBy,
                    const std::string& paidTo, double amount) {
        const char* sql = "INSERT INTO payments (group_id, paid_by, paid_to, amount) VALUES (?,?,?,?);";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_int(stmt, 1, groupId);
        sqlite3_bind_text(stmt, 2, paidBy.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, paidTo.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 4, amount);
        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        return ok;
    }

    // Tính và lấy debts của group
    std::vector<std::tuple<std::string,std::string,double>> getDebtsByGroup(int groupId) {
        std::map<std::string, double> balance;

        sqlite3_stmt* stmt;
        std::string sql = "SELECT id, amount, paid_by FROM expenses WHERE group_id="
            + std::to_string(groupId) + ";";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int expId      = sqlite3_column_int(stmt, 0);
            double amount  = sqlite3_column_double(stmt, 1);
            std::string paidBy = (char*)sqlite3_column_text(stmt, 2);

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

            balance[paidBy] += amount;
            for (auto& u : participants)
                balance[u] -= share;
        }
        sqlite3_finalize(stmt);

        sql = "SELECT paid_by, paid_to, amount FROM payments WHERE group_id="
            + std::to_string(groupId) + ";";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string paidBy = (char*)sqlite3_column_text(stmt, 0);
            std::string paidTo = (char*)sqlite3_column_text(stmt, 1);
            double amt         = sqlite3_column_double(stmt, 2);
            balance[paidBy] += amt;
            balance[paidTo] -= amt;
        }
        sqlite3_finalize(stmt);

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

    // ── LỊCH SỬ CHI TIÊU (cho tab Thống kê) ─────────────────────────
    std::vector<ExpenseRecord> getExpenseHistory(int groupId) {
        std::vector<ExpenseRecord> records;

        sqlite3_stmt* stmt;
        std::string sql = "SELECT id, description, amount, paid_by, category, created_at "
                        "FROM expenses WHERE group_id=" + std::to_string(groupId) +
                        " ORDER BY id DESC;";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            ExpenseRecord r;
            r.id          = sqlite3_column_int(stmt, 0);
            r.description = (char*)sqlite3_column_text(stmt, 1);
            r.amount      = sqlite3_column_double(stmt, 2);
            r.paidBy      = (char*)sqlite3_column_text(stmt, 3);

            const unsigned char* cat = sqlite3_column_text(stmt, 4);
            r.category = cat ? std::string((char*)cat) : "Khác";

            const unsigned char* dt = sqlite3_column_text(stmt, 5);
            r.createdAt = dt ? std::string((char*)dt) : "";

            records.push_back(r);
        }
        sqlite3_finalize(stmt);

        for (auto& r : records) {
            sqlite3_stmt* stmt2;
            std::string sql2 = "SELECT username FROM expense_participants WHERE expense_id="
                + std::to_string(r.id) + ";";
            sqlite3_prepare_v2(db, sql2.c_str(), -1, &stmt2, nullptr);
            while (sqlite3_step(stmt2) == SQLITE_ROW)
                r.sharedBy.push_back((char*)sqlite3_column_text(stmt2, 0));
            sqlite3_finalize(stmt2);
        }

        return records;
    }


private:
    // Thêm một user vào group (bỏ qua nếu đã là thành viên)
    bool insertMember(int groupId, const std::string& username) {
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, "INSERT OR IGNORE INTO group_members VALUES (?,?);",
                               -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        sqlite3_bind_int(stmt, 1, groupId);
        sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);
        bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
        sqlite3_finalize(stmt);
        return ok;
    }

    bool columnExists(const std::string& table, const std::string& column) {
        sqlite3_stmt* stmt;
        std::string sql = "PRAGMA table_info(" + table + ");";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        bool found = false;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string colName = (char*)sqlite3_column_text(stmt, 1);
            if (colName == column) { found = true; break; }
        }
        sqlite3_finalize(stmt);
        return found;
    }

    void migrateExpenseColumns() {
        char* errMsg = nullptr;

        if (!columnExists("expenses", "category")) {
            errMsg = nullptr;
            int rc = sqlite3_exec(db,
                "ALTER TABLE expenses ADD COLUMN category TEXT DEFAULT 'Khác';",
                nullptr, nullptr, &errMsg);
            if (rc == SQLITE_OK) {
                std::cout << "Đã thêm cột 'category' vào bảng expenses." << std::endl;
            } else {
                std::cerr << "LỖI khi thêm cột 'category': " << (errMsg ? errMsg : "?") << std::endl;
                sqlite3_free(errMsg);
            }
        }

        if (!columnExists("expenses", "created_at")) {
            errMsg = nullptr;
            int rc = sqlite3_exec(db,
                "ALTER TABLE expenses ADD COLUMN created_at TEXT DEFAULT '';",
                nullptr, nullptr, &errMsg);
            if (rc == SQLITE_OK) {
                std::cout << "Đã thêm cột 'created_at' vào bảng expenses." << std::endl;
            } else {
                std::cerr << "LỖI khi thêm cột 'created_at': " << (errMsg ? errMsg : "?") << std::endl;
                sqlite3_free(errMsg);
            }
        }
    }

    void createTables() {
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
                paid_by     TEXT,
                category    TEXT DEFAULT 'Khác',
                created_at  TEXT DEFAULT CURRENT_TIMESTAMP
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
            sqlite3_free(errMsg);
        } else {
            std::cout << "Các bảng đã sẵn sàng!" << std::endl;
        }
    }
};