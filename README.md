# 💸 Expense Splitter

A group expense-splitting web app (Splitwise-style) — manage groups, log shared expenses, automatically calculate who owes whom, settle up, and view spending stats by category.

Backend written in **C++** (Crow framework + SQLite), frontend in plain **HTML/CSS/JavaScript** — no external frontend framework.

## Features

- User registration / login with session tokens
- Create groups, add members
- Log shared expenses — automatically split evenly and compute net balances between members
- Settle-up algorithm that reduces the number of payments needed to clear all debts
- Record payments between members
- Spending breakdown by category (donut chart) + full expense history
- Server-side validation: only actual group members can be assigned to an expense/payment

## Tech stack

| Layer     | Technology |
|-----------|-----------|
| Backend   | C++17, [Crow](https://github.com/CrowCpp/Crow) (HTTP framework), SQLite3 |
| Frontend  | HTML, CSS, Vanilla JavaScript (Fetch API) |
| Database  | SQLite |

## Getting started

### Requirements
- A C++17-capable compiler (MinGW-w64 g++ on Windows)
- `sqlite3` library (a prebuilt `sqlite3.o` is included in this repo)

### Build
```bash
g++ -std=c++17 -Iinclude -g server.cpp user.cpp group.cpp Expense.cpp payment.cpp debt.cpp monocypher.c sqlite3.o -o server.exe -lws2_32 -lmswsock
```

### Run
```bash
./server.exe
```
The server runs at `http://localhost:8080`. Open `web/index.html` in a browser (or via a Live Server extension) to use the UI.

## Project structure

```
ExpenseSplitter/
├── server.cpp          # API routes (Crow)
├── database.h          # All SQLite interaction
├── user.h / group.h / expense.h / payment.h / debt.h   # Domain models
├── web/
│   └── index.html       # Frontend (single-file HTML/CSS/JS)
└── include/              # Crow, Asio, SQLite headers
```

## Technical notes

- **Settle-up algorithm**: computes each member's net balance from all expenses + payments, then greedily matches debtors with creditors to **minimize the number of transactions** needed to settle the group, instead of tracking every pairwise debt individually.
- **SQL injection protection**: all queries that take user input use prepared statements with bound parameters.
- **Access control**: group routes return `403 Forbidden` to users who are not members of the group.
- **Password storage**: passwords are hashed with Argon2id (via [Monocypher](https://monocypher.org)) using a random salt per user.
- **XSS protection**: user-provided text is inserted into the page as text nodes, never as HTML.
- API routes use `group_id` (int) rather than group names in the URL, avoiding encoding issues with non-ASCII or space-containing names.
- Automatic, idempotent schema migration on startup (adds new columns to existing tables without losing data).

## Known limitations

- [ ] Session tokens do not expire until the server restarts

## License

MIT
