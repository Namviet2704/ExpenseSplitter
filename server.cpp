#define CROW_MAIN
#define ASIO_STANDALONE
#include "crow_all.h"
#include "database.h"
#include <map>
#include <ctime>

// Lưu token → username (trong RAM, đủ dùng cho project này)
std::map<std::string, std::string> sessions;

// Tạo token ngẫu nhiên
std::string generateToken() {
    std::string chars = "abcdefghijklmnopqrstuvwxyz0123456789";
    std::string token = "";
    srand(time(nullptr));
    for (int i = 0; i < 32; i++)
        token += chars[rand() % chars.size()];
    return token;
}

// Hàm lấy username từ token
std::string getUsername(const crow::request& req) {
    auto token = req.get_header_value("Authorization");
    if (sessions.count(token))
        return sessions[token];
    return ""; // token không hợp lệ
}

int main() {
    crow::App<crow::CORSHandler> app;
    DatabaseManager db("D:\\University\\PersonalProject\\ExpenseSplitter\\expense_app.db");

    // Cấu hình CORS
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .headers("Content-Type", "Authorization")  // ← thêm Authorization
        .methods("POST"_method, "GET"_method)
        .origin("*");

    // ── TEST ─────────────────────────────────────────────────────
    CROW_ROUTE(app, "/hello")
    ([&]() {
        return crow::response(200, "Server is running!");
    });

    // ── ĐĂNG KÝ ──────────────────────────────────────────────────
    // POST /api/register
    // Body: {"username": "alice", "password": "abc123"}
    CROW_ROUTE(app, "/api/register").methods("POST"_method)
    ([&](const crow::request& req) {
        // 1. Đọc JSON từ request
        auto body = crow::json::load(req.body);
        if (!body) {
            return crow::response(400, "Invalid JSON");
        }

        // 2. Lấy username và password
        std::string username = body["username"].s();
        std::string password = body["password"].s();

        if (username.empty() || password.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Username và password không được để trống";
            return crow::response(400, res);
        }

        // 3. Lưu vào database
        User* newUser = new User(username, password);
        db.saveUser(newUser);
        delete newUser;

        // 4. Trả về kết quả
        crow::json::wvalue res;
        res["success"] = true;
        res["message"] = "Đăng ký thành công!";
        return crow::response(200, res);
    });

    // ── ĐĂNG NHẬP ────────────────────────────────────────────────
    // POST /api/login
    // Body: {"username": "alice", "password": "abc123"}
    CROW_ROUTE(app, "/api/login").methods("POST"_method)
    ([&](const crow::request& req) {
        auto body = crow::json::load(req.body);
        std::string username = body["username"].s();
        std::string password = body["password"].s();

        if (db.checkLogin(username, password)) {
            // Tạo token và lưu lại
            std::string token = generateToken();
            sessions[token] = username;

            crow::json::wvalue res;
            res["success"] = true;
            res["token"] = token;  // gửi token về cho JS
            return crow::response(200, res);
        } else {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Sai username hoặc password!";
            return crow::response(401, res);
        }
    });

    // ── TẠO GROUP ────────────────────────────────────────────────
    // POST /api/groups
    // Body: {"groupName": "DuLich"}
    CROW_ROUTE(app, "/api/groups").methods("POST"_method)
    ([&](const crow::request& req) {
        // 1. Kiểm tra token
        std::string username = getUsername(req);
        if (username.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Chưa đăng nhập!";
            return crow::response(401, res);
        }

        // 2. Đọc tên group
        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");
        std::string groupName = body["groupName"].s();

        // 3. Tạo group trong database
        db.createGroup(groupName, username);

        crow::json::wvalue res;
        res["success"] = true;
        res["message"] = "Tạo group thành công!";
        return crow::response(200, res);
    });

    // ── LẤY DANH SÁCH GROUP ──────────────────────────────────────
    // GET /api/groups
    CROW_ROUTE(app, "/api/groups").methods("GET"_method)
    ([&](const crow::request& req) {
        // 1. Kiểm tra token
        std::string username = getUsername(req);
        if (username.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Chưa đăng nhập!";
            return crow::response(401, res);
        }

        // 2. Lấy danh sách groups từ database
        std::vector<std::string> groups = db.getGroupsByUser(username);

        // 3. Chuyển sang JSON
        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)groups.size(); i++)
            res["groups"][i] = groups[i];
        return crow::response(200, res);
    });

    // ── LẤY MEMBERS CỦA GROUP ────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<string>/members").methods("GET"_method)
    ([&](const crow::request& req, std::string groupName) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized");

        std::vector<std::string> members = db.getMembersByGroup(groupName);
        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)members.size(); i++)
            res["members"][i] = members[i];
        return crow::response(200, res);
    });

    // ── THÊM MEMBER VÀO GROUP ────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<string>/members").methods("POST"_method)
    ([&](const crow::request& req, std::string groupName) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");
        std::string newMember = body["username"].s();

        bool ok = db.addMemberToGroup(groupName, newMember);
        crow::json::wvalue res;
        res["success"] = ok;
        if (!ok) res["error"] = "User không tồn tại!";
        return crow::response(200, res);
    });

    // ── TẠO EXPENSE ──────────────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<string>/expenses").methods("POST"_method)
    ([&](const crow::request& req, std::string groupName) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");

        std::string desc   = body["description"].s();
        double amount      = body["amount"].d();
        std::string paidBy = body["paidBy"].s();

        // Đọc mảng sharedBy
        std::vector<std::string> sharedBy;
        for (auto& u : body["sharedBy"])
            sharedBy.push_back(u.s());

        db.createExpense(groupName, desc, amount, paidBy, sharedBy);

        crow::json::wvalue res;
        res["success"] = true;
        return crow::response(200, res);
    });

    // ── LẤY DEBTS CỦA GROUP ──────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<string>/debts").methods("GET"_method)
    ([&](const crow::request& req, std::string groupName) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized");

        std::vector<std::tuple<std::string,std::string,double>> debts
            = db.getDebtsByGroup(groupName);

        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)debts.size(); i++) {
            res["debts"][i]["from"]   = std::get<0>(debts[i]);
            res["debts"][i]["to"]     = std::get<1>(debts[i]);
            res["debts"][i]["amount"] = std::get<2>(debts[i]);
        }
        return crow::response(200, res);
    });

    // ── THANH TOÁN NỢ ────────────────────────────────────────────
    // POST /api/groups/:name/payments
    // Body: {"paidBy": "alice", "paidTo": "bob", "amount": 50}
    CROW_ROUTE(app, "/api/groups/<string>/payments").methods("POST"_method)
    ([&](const crow::request& req, std::string groupName) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");

        std::string paidBy = body["paidBy"].s();
        std::string paidTo = body["paidTo"].s();
        double amount      = body["amount"].d();

        db.createPayment(groupName, paidBy, paidTo, amount);

        crow::json::wvalue res;
        res["success"] = true;
        return crow::response(200, res);
    });

    app.port(8080).multithreaded().run();
}