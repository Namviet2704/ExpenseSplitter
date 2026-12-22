#define _WIN32_WINNT 0x0601
#define CROW_MAIN
#define ASIO_STANDALONE
#include "crow_all.h"
#include "database.h"
#include <map>
#include <iomanip>
#include <mutex>
#include <random>
#include <sstream>

std::map<std::string, std::string> sessions;
std::mutex sessionsMutex;

std::string generateToken() {
    std::random_device rd;
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (int i = 0; i < 8; i++)
        out << std::setw(8) << rd();
    return out.str();
}

std::string getUsername(const crow::request& req) {
    std::string token = req.get_header_value("Authorization");
    std::lock_guard<std::mutex> lock(sessionsMutex);
    auto it = sessions.find(token);
    return it == sessions.end() ? "" : it->second;
}

int main() {
    crow::App<crow::CORSHandler> app;
    DatabaseManager db("expense_app.db");

    // Cấu hình CORS
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .headers("Content-Type", "Authorization")
        .methods("POST"_method, "GET"_method)
        .origin("*");

    // ── TEST ─────────────────────────────────────────────────────
    CROW_ROUTE(app, "/hello")
    ([&]() {
        return crow::response(200, "Server is running!");
    });

    // ── ĐĂNG KÝ ──────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/register").methods("POST"_method)
    ([&](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body) {
            return crow::response(400, "Invalid JSON");
        }

        std::string username = body["username"].s();
        std::string password = body["password"].s();

        if (username.empty() || password.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Username và password không được để trống";
            return crow::response(400, res);
        }

        User newUser(username, password);
        if (!db.saveUser(&newUser)) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Username đã tồn tại!";
            return crow::response(409, res);
        }

        crow::json::wvalue res;
        res["success"] = true;
        res["message"] = "Đăng ký thành công!";
        return crow::response(200, res);
    });

    // ── ĐĂNG NHẬP ────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/login").methods("POST"_method)
    ([&](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");

        std::string username = body["username"].s();
        std::string password = body["password"].s();

        if (db.checkLogin(username, password)) {
            std::string token = generateToken();
            {
                std::lock_guard<std::mutex> lock(sessionsMutex);
                sessions[token] = username;
            }

            crow::json::wvalue res;
            res["success"] = true;
            res["token"] = token;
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
    // Body: {"groupName": "Đà Nẵng"}
    // Trả về luôn "id" của group vừa tạo
    CROW_ROUTE(app, "/api/groups").methods("POST"_method)
    ([&](const crow::request& req) {
        std::string username = getUsername(req);
        if (username.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Chưa đăng nhập!";
            return crow::response(401, res);
        }

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");
        std::string groupName = body["groupName"].s();

        int newId = db.createGroup(groupName, username);

        crow::json::wvalue res;
        res["success"] = true;
        res["message"] = "Tạo group thành công!";
        res["id"] = newId;
        return crow::response(200, res);
    });

    // ── LẤY DANH SÁCH GROUP ──────────────────────────────────────
    // GET /api/groups -> [{id, name}, ...]
    CROW_ROUTE(app, "/api/groups").methods("GET"_method)
    ([&](const crow::request& req) {
        std::string username = getUsername(req);
        if (username.empty()) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "Chưa đăng nhập!";
            return crow::response(401, res);
        }

        auto groups = db.getGroupsByUser(username);

        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)groups.size(); i++) {
            res["groups"][i]["id"]   = groups[i].first;
            res["groups"][i]["name"] = groups[i].second;
        }
        return crow::response(200, res);
    });

    // ── LẤY MEMBERS CỦA GROUP ────────────────────────────────────
    // GET /api/groups/<id>/members  (id là số, không còn dùng tên group nữa)
    CROW_ROUTE(app, "/api/groups/<int>/members").methods("GET"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        std::vector<std::string> members = db.getMembersByGroup(groupId);
        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)members.size(); i++)
            res["members"][i] = members[i];
        return crow::response(200, res);
    });

    // ── THÊM MEMBER VÀO GROUP ────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<int>/members").methods("POST"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");
        std::string newMember = body["username"].s();

        bool ok = db.addMemberToGroup(groupId, newMember);
        crow::json::wvalue res;
        res["success"] = ok;
        if (!ok) res["error"] = "User không tồn tại!";
        return crow::response(200, res);
    });

    // ── TẠO EXPENSE ──────────────────────────────────────────────
    // Body: {"description":..., "amount":..., "paidBy":..., "sharedBy":[...], "category":...}
    CROW_ROUTE(app, "/api/groups/<int>/expenses").methods("POST"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");

        std::string desc   = body["description"].s();
        double amount      = body["amount"].d();
        std::string paidBy = body["paidBy"].s();

        std::string category = "Khác";
        if (body.has("category")) {
            std::string c = body["category"].s();
            if (!c.empty()) category = c;
        }

        std::vector<std::string> sharedBy;
        for (auto& u : body["sharedBy"])
            sharedBy.push_back(u.s());

        // Chặn gán expense cho người không thuộc group
        if (!db.isMemberOfGroup(groupId, paidBy)) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "'" + paidBy + "' không phải thành viên của group này!";
            return crow::response(400, res);
        }
        for (auto& u : sharedBy) {
            if (!db.isMemberOfGroup(groupId, u)) {
                crow::json::wvalue res;
                res["success"] = false;
                res["error"] = "'" + u + "' không phải thành viên của group này!";
                return crow::response(400, res);
            }
        }

        db.createExpense(groupId, desc, amount, paidBy, sharedBy, category);

        crow::json::wvalue res;
        res["success"] = true;
        return crow::response(200, res);
    });

    // ── LẤY LỊCH SỬ EXPENSE CỦA GROUP (cho tab Thống kê) ──────────
    CROW_ROUTE(app, "/api/groups/<int>/expenses").methods("GET"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        auto records = db.getExpenseHistory(groupId);

        crow::json::wvalue res;
        res["success"] = true;
        for (int i = 0; i < (int)records.size(); i++) {
            res["expenses"][i]["description"] = records[i].description;
            res["expenses"][i]["amount"]       = records[i].amount;
            res["expenses"][i]["paidBy"]       = records[i].paidBy;
            res["expenses"][i]["category"]     = records[i].category;
            res["expenses"][i]["date"]         = records[i].createdAt;
            for (int k = 0; k < (int)records[i].sharedBy.size(); k++)
                res["expenses"][i]["sharedBy"][k] = records[i].sharedBy[k];
        }
        return crow::response(200, res);
    });

    // ── LẤY DEBTS CỦA GROUP ──────────────────────────────────────
    CROW_ROUTE(app, "/api/groups/<int>/debts").methods("GET"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        std::vector<std::tuple<std::string,std::string,double>> debts
            = db.getDebtsByGroup(groupId);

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
    // POST /api/groups/<id>/payments
    // Body: {"paidBy": "alice", "paidTo": "bob", "amount": 50}
    CROW_ROUTE(app, "/api/groups/<int>/payments").methods("POST"_method)
    ([&](const crow::request& req, int groupId) {
        std::string username = getUsername(req);
        if (username.empty()) return crow::response(401, "Unauthorized"); if (!db.isMemberOfGroup(groupId, username)) return crow::response(403, "Forbidden");

        auto body = crow::json::load(req.body);
        if (!body) return crow::response(400, "Invalid JSON");

        std::string paidBy = body["paidBy"].s();
        std::string paidTo = body["paidTo"].s();
        double amount      = body["amount"].d();

        if (!db.isMemberOfGroup(groupId, paidBy)) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "'" + paidBy + "' không phải thành viên của group này!";
            return crow::response(400, res);
        }
        if (!db.isMemberOfGroup(groupId, paidTo)) {
            crow::json::wvalue res;
            res["success"] = false;
            res["error"] = "'" + paidTo + "' không phải thành viên của group này!";
            return crow::response(400, res);
        }

        db.createPayment(groupId, paidBy, paidTo, amount);

        crow::json::wvalue res;
        res["success"] = true;
        return crow::response(200, res);
    });

    app.port(8080).multithreaded().run();
}