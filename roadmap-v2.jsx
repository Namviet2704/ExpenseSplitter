import { useState } from "react";

const phases = [
  {
    id: 1,
    title: "Phase 1 — Cấu trúc File & Class Skeleton",
    emoji: "📁",
    duration: "~1–2 ngày",
    color: "#38bdf8",
    description: "Tạo khung project, tách file .h và .cpp cho từng class",
    files: ["User.h / User.cpp", "Group.h / Group.cpp", "Member.h / Member.cpp", "Expense.h / Expense.cpp", "main.cpp"],
    tasks: [
      {
        id: "1a",
        label: "Tạo User.h — khai báo class User (username, password, Group* groups[])",
        required: "OOP ✅",
        note: "User là trung tâm — sở hữu danh sách Group",
      },
      {
        id: "1b",
        label: "Tạo Group.h — khai báo class Group (tên, owner, Member* members[], Expense* expenses[])",
        required: "OOP ✅",
        note: "Group thuộc về 1 User, chứa nhiều Member và Expense",
      },
      {
        id: "1c",
        label: "Tạo Member.h — khai báo class Member (id, tên, balance)",
        required: "OOP ✅",
        note: "Member chỉ tồn tại trong phạm vi 1 Group",
      },
      {
        id: "1d",
        label: "Tạo Expense.h — khai báo class Expense (mô tả, số tiền, người trả, danh sách chia)",
        required: "OOP ✅",
        note: "Expense liên kết với Member trong cùng Group",
      },
    ],
  },
  {
    id: 2,
    title: "Phase 2 — User Authentication",
    emoji: "🔐",
    duration: "~2 ngày",
    color: "#f472b6",
    description: "Đăng ký, đăng nhập, lưu nhiều User trong mảng động",
    files: ["main.cpp", "User.cpp"],
    tasks: [
      {
        id: "2a",
        label: "Mảng User* users[] trong main — lưu tất cả user đã đăng ký",
        required: "new/delete ✅",
        note: "new User(...) khi register, delete khi xóa tài khoản",
      },
      {
        id: "2b",
        label: "Hàm registerUser() — thêm User mới vào mảng, kiểm tra username trùng",
        required: "OOP ✅",
        note: "Throw DuplicateUsernameException nếu trùng",
      },
      {
        id: "2c",
        label: "Hàm loginUser() — tìm User theo username + password",
        required: "try/catch ✅",
        note: "Throw InvalidCredentialsException nếu sai",
      },
      {
        id: "2d",
        label: "Lưu/đọc danh sách User từ file users.txt",
        required: "File I/O ✅",
        note: "Load khi khởi động, save mỗi khi có thay đổi",
      },
    ],
  },
  {
    id: 3,
    title: "Phase 3 — Quản lý Group",
    emoji: "👥",
    duration: "~2 ngày",
    color: "#fb923c",
    description: "Mỗi User có danh sách Group riêng, CRUD đầy đủ",
    files: ["Group.cpp", "User.cpp"],
    tasks: [
      {
        id: "3a",
        label: "User::createGroup() — tạo Group mới, thêm vào groups[] của User",
        required: "new/delete ✅",
        note: "new Group(...), gán owner = currentUser",
      },
      {
        id: "3b",
        label: "Group::addMember() / removeMember() — quản lý thành viên nhóm",
        required: "OOP ✅ + new/delete ✅",
        note: "delete Member khi remove, dồn mảng lại",
      },
      {
        id: "3c",
        label: "Exception khi thao tác sai — Group không tồn tại, Member đã có...",
        required: "try/catch ✅",
        note: "Tạo custom exception classes: GroupNotFoundException, etc.",
      },
      {
        id: "3d",
        label: "Lưu/đọc Group từ file groups.txt (liên kết với User qua username)",
        required: "File I/O ✅",
        note: "Mỗi dòng ghi: username | groupName | members...",
      },
    ],
  },
  {
    id: 4,
    title: "Phase 4 — Chi Tiêu & Chia Tiền",
    emoji: "🧮",
    duration: "~2–3 ngày",
    color: "#4ade80",
    description: "Thêm expense, thuật toán tính ai nợ ai",
    files: ["Expense.cpp", "Group.cpp"],
    tasks: [
      {
        id: "4a",
        label: "Group::addExpense() — thêm chi tiêu, chọn người trả và người chia",
        required: "OOP ✅ + new/delete ✅",
        note: "Expense lưu con trỏ tới các Member liên quan",
      },
      {
        id: "4b",
        label: "Tính balance cho từng Member sau mỗi Expense",
        required: "Algorithm ✅",
        note: "balance += nếu trả tiền, balance -= phần chia của người đó",
      },
      {
        id: "4c",
        label: "Thuật toán settle() — tính ai cần trả ai bao nhiêu để hết nợ",
        required: "Algorithm ✅",
        note: "Greedy: người nợ nhiều nhất trả cho người được nợ nhiều nhất",
      },
      {
        id: "4d",
        label: "Lưu Expense vào file expenses.txt",
        required: "File I/O ✅",
        note: "Liên kết với Group qua groupId",
      },
    ],
  },
  {
    id: 5,
    title: "Phase 5 — Bonus Techniques ⭐",
    emoji: "🚀",
    duration: "~2–3 ngày",
    color: "#a78bfa",
    description: "Các kỹ thuật nâng cao để lấy điểm cộng",
    files: ["TripGroup.h", "ProjectGroup.h", "Group.h"],
    tasks: [
      {
        id: "5a",
        label: "Inheritance: TripGroup (thêm địa điểm, ngày đi) và ProjectGroup (deadline) kế thừa Group",
        required: "Inheritance ⭐",
        note: "class TripGroup : public Group { string destination; };",
      },
      {
        id: "5b",
        label: "Polymorphism: virtual getSummary() — in thông tin khác nhau theo loại Group",
        required: "Polymorphism ⭐",
        note: "Group là abstract class với pure virtual function",
      },
      {
        id: "5c",
        label: "Operator overloading: << in Expense/Member, == so sánh User",
        required: "Operator overload ⭐",
        note: "Global operator<< cho cout << expense; tiện hơn nhiều",
      },
      {
        id: "5d",
        label: "Template: SplitCalculator<T> — tính chia với int (VND) hoặc double (USD)",
        required: "Templates ⭐",
        note: "template<typename T> class SplitCalculator { ... };",
      },
    ],
  },
  {
    id: 6,
    title: "Phase 6 — Testing & Docs",
    emoji: "📝",
    duration: "~1–2 ngày",
    color: "#facc15",
    description: "Test các scenario thực tế, viết tài liệu cho buổi bảo vệ",
    files: ["test.cpp", "README.md"],
    tasks: [
      {
        id: "6a",
        label: "Test register/login nhiều user, sai password, username trùng",
        required: "Testing ✅",
        note: "Đảm bảo exception được throw và catch đúng chỗ",
      },
      {
        id: "6b",
        label: "Test scenario: 4 người đi Đà Lạt, 6 khoản chi, ai trả ai",
        required: "Testing ✅",
        note: "Verify kết quả settle() bằng tay trước",
      },
      {
        id: "6c",
        label: "Viết documentation — liệt kê kỹ thuật nào implement ở file nào",
        required: "Documentation ✅",
        note: "Giám khảo sẽ hỏi thẳng vào đây ở buổi bảo vệ",
      },
    ],
  },
];

const techBadge = (text) => {
  const isBonus = text.includes("⭐");
  return (
    <span style={{
      fontSize: "0.62rem",
      fontWeight: 700,
      padding: "2px 8px",
      borderRadius: 999,
      background: isBonus ? "#2e1f4a" : "#0f2a3a",
      color: isBonus ? "#c084fc" : "#38bdf8",
      border: `1px solid ${isBonus ? "#7c3aed55" : "#0369a155"}`,
      whiteSpace: "nowrap",
      letterSpacing: "0.04em",
      fontFamily: "monospace",
    }}>{text}</span>
  );
};

export default function Roadmap() {
  const [checked, setChecked] = useState({});
  const [expanded, setExpanded] = useState({ 1: true });

  const toggle = (id) => setChecked(p => ({ ...p, [id]: !p[id] }));
  const togglePhase = (id) => setExpanded(p => ({ ...p, [id]: !p[id] }));

  const allTasks = phases.flatMap(p => p.tasks);
  const done = Object.values(checked).filter(Boolean).length;
  const pct = Math.round((done / allTasks.length) * 100);

  return (
    <div style={{
      minHeight: "100vh",
      background: "#080b12",
      color: "#e8e4df",
      fontFamily: "'Courier New', monospace",
      padding: "2rem 1.25rem",
    }}>
      {/* Grain overlay */}
      <div style={{
        position: "fixed", inset: 0, pointerEvents: "none", zIndex: 0,
        backgroundImage: "url(\"data:image/svg+xml,%3Csvg viewBox='0 0 256 256' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='noise'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='4' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23noise)' opacity='0.04'/%3E%3C/svg%3E\")",
        opacity: 0.4,
      }} />

      <div style={{ maxWidth: 700, margin: "0 auto", position: "relative", zIndex: 1 }}>

        {/* Header */}
        <div style={{ marginBottom: "0.25rem", fontSize: "0.7rem", color: "#445", letterSpacing: "0.2em", textTransform: "uppercase" }}>
          C++ Final Project · Hướng 1 — User-Centric
        </div>
        <h1 style={{
          fontSize: "clamp(1.8rem, 5vw, 2.8rem)",
          fontWeight: 900,
          margin: "0 0 0.25rem",
          lineHeight: 1.1,
          letterSpacing: "-0.02em",
        }}>
          <span style={{ color: "#38bdf8" }}>Split</span>
          <span style={{ color: "#f472b6" }}>Pay</span>
          <span style={{ color: "#666" }}>.cpp</span>
        </h1>
        <p style={{ color: "#556", fontSize: "0.85rem", margin: "0 0 0.5rem", fontFamily: "sans-serif" }}>
          App chia tiền nhóm · Multi-user · Register/Login · .h/.cpp structure
        </p>

        {/* Architecture pill */}
        <div style={{
          display: "inline-flex", gap: "0.4rem", flexWrap: "wrap",
          marginBottom: "1.75rem", fontSize: "0.7rem",
        }}>
          {["User* users[]", "→ Group* groups[]", "→ Member* members[]", "→ Expense* expenses[]"].map((t, i) => (
            <span key={i} style={{
              background: "#0f1520", border: "1px solid #1e2a3a",
              borderRadius: 6, padding: "3px 10px", color: "#38bdf8",
              fontFamily: "monospace",
            }}>{t}</span>
          ))}
        </div>

        {/* Progress */}
        <div style={{
          background: "#0d1117", border: "1px solid #1a2030",
          borderRadius: 12, padding: "1rem 1.25rem", marginBottom: "1.75rem",
        }}>
          <div style={{ display: "flex", justifyContent: "space-between", marginBottom: "0.6rem" }}>
            <span style={{ color: "#556", fontSize: "0.8rem", fontFamily: "sans-serif" }}>Tiến độ</span>
            <span style={{ color: "#38bdf8", fontWeight: 700, fontSize: "0.85rem" }}>
              {done}/{allTasks.length} tasks · {pct}%
            </span>
          </div>
          <div style={{ height: 6, background: "#1a2030", borderRadius: 99, overflow: "hidden" }}>
            <div style={{
              height: "100%", width: `${pct}%`,
              background: "linear-gradient(90deg, #38bdf8, #f472b6)",
              borderRadius: 99, transition: "width 0.4s ease",
            }} />
          </div>
          {/* Phase dots */}
          <div style={{ display: "flex", justifyContent: "space-between", marginTop: "0.6rem" }}>
            {phases.map(p => {
              const pDone = p.tasks.filter(t => checked[t.id]).length;
              const full = pDone === p.tasks.length;
              return (
                <div key={p.id} style={{ textAlign: "center" }}>
                  <div style={{
                    width: 8, height: 8, borderRadius: "50%",
                    background: full ? p.color : "#1a2030",
                    border: `1.5px solid ${p.color}`,
                    margin: "0 auto 2px",
                    transition: "background 0.3s",
                  }} />
                  <div style={{ fontSize: "0.6rem", color: "#334" }}>P{p.id}</div>
                </div>
              );
            })}
          </div>
        </div>

        {/* Phases */}
        {phases.map((phase) => {
          const pDone = phase.tasks.filter(t => checked[t.id]).length;
          const isOpen = expanded[phase.id];
          const allDone = pDone === phase.tasks.length;

          return (
            <div key={phase.id} style={{
              marginBottom: "0.75rem",
              border: `1px solid ${allDone ? phase.color + "44" : "#1a2030"}`,
              borderRadius: 12, overflow: "hidden",
              background: "#0d1117",
              transition: "border-color 0.3s",
            }}>
              {/* Phase header */}
              <button onClick={() => togglePhase(phase.id)} style={{
                width: "100%", background: "none", border: "none", cursor: "pointer",
                padding: "0.9rem 1.1rem",
                display: "flex", alignItems: "center", gap: "0.75rem",
                borderBottom: isOpen ? `1px solid #1a2030` : "none",
              }}>
                <span style={{
                  width: 36, height: 36, borderRadius: 8, flexShrink: 0,
                  background: phase.color + "18",
                  border: `1.5px solid ${phase.color}44`,
                  display: "flex", alignItems: "center", justifyContent: "center",
                  fontSize: "1.1rem",
                }}>{phase.emoji}</span>

                <div style={{ flex: 1, textAlign: "left" }}>
                  <div style={{ fontWeight: 700, color: "#d0ccc8", fontSize: "0.88rem", letterSpacing: "0.01em" }}>
                    {phase.title}
                  </div>
                  <div style={{ fontSize: "0.72rem", color: "#445", marginTop: 2, fontFamily: "sans-serif" }}>
                    {phase.duration} · {phase.description}
                  </div>
                </div>

                <div style={{ display: "flex", alignItems: "center", gap: "0.5rem", flexShrink: 0 }}>
                  <span style={{ fontSize: "0.72rem", color: allDone ? "#4ade80" : "#334", fontWeight: 700 }}>
                    {allDone ? "✓ Done" : `${pDone}/${phase.tasks.length}`}
                  </span>
                  <span style={{
                    color: "#334", fontSize: "0.75rem",
                    display: "inline-block",
                    transform: isOpen ? "rotate(180deg)" : "none", transition: "0.2s"
                  }}>▼</span>
                </div>
              </button>

              {/* Files involved */}
              {isOpen && (
                <div style={{ padding: "0.6rem 1.1rem 0", display: "flex", gap: "0.35rem", flexWrap: "wrap" }}>
                  {phase.files.map((f, i) => (
                    <span key={i} style={{
                      fontSize: "0.65rem", padding: "1px 8px", borderRadius: 4,
                      background: "#0a0f1a", border: "1px solid #1e2a3a",
                      color: "#556", fontFamily: "monospace",
                    }}>📄 {f}</span>
                  ))}
                </div>
              )}

              {/* Tasks */}
              {isOpen && (
                <div style={{ padding: "0.6rem 1.1rem 0.9rem" }}>
                  {phase.tasks.map((task) => (
                    <div key={task.id} onClick={() => toggle(task.id)} style={{
                      display: "flex", gap: "0.7rem", padding: "0.65rem 0.75rem",
                      borderRadius: 8, marginBottom: "0.35rem", cursor: "pointer",
                      background: checked[task.id] ? "#0a1a0f" : "#0a0f1a",
                      border: `1px solid ${checked[task.id] ? "#4ade8033" : "#1a2030"}`,
                      alignItems: "flex-start", transition: "all 0.15s",
                    }}>
                      <div style={{
                        width: 18, height: 18, borderRadius: 4, flexShrink: 0, marginTop: 1,
                        border: `2px solid ${checked[task.id] ? "#4ade80" : "#2a3040"}`,
                        background: checked[task.id] ? "#4ade80" : "transparent",
                        display: "flex", alignItems: "center", justifyContent: "center",
                        transition: "all 0.15s",
                      }}>
                        {checked[task.id] && <span style={{ color: "#080b12", fontSize: "0.65rem", fontWeight: 900 }}>✓</span>}
                      </div>
                      <div style={{ flex: 1 }}>
                        <div style={{
                          fontSize: "0.82rem", marginBottom: "0.3rem",
                          color: checked[task.id] ? "#334" : "#b0aca8",
                          textDecoration: checked[task.id] ? "line-through" : "none",
                        }}>
                          {task.label}
                        </div>
                        <div style={{ display: "flex", gap: "0.4rem", flexWrap: "wrap", alignItems: "center" }}>
                          {techBadge(task.required)}
                          <span style={{ fontSize: "0.68rem", color: "#445", fontFamily: "sans-serif" }}>
                            💡 {task.note}
                          </span>
                        </div>
                      </div>
                    </div>
                  ))}
                </div>
              )}
            </div>
          );
        })}

        {/* Legend */}
        <div style={{
          marginTop: "1.25rem", padding: "0.75rem 1rem",
          background: "#0d1117", border: "1px solid #1a2030", borderRadius: 10,
          display: "flex", gap: "1.25rem", flexWrap: "wrap", fontSize: "0.72rem",
          fontFamily: "sans-serif",
        }}>
          <span style={{ color: "#445" }}>
            <span style={{ background: "#0f2a3a", color: "#38bdf8", borderRadius: 4, padding: "1px 6px", fontFamily: "monospace", fontSize: "0.65rem", border: "1px solid #0369a155" }}>OOP ✅</span>
            {" "}Yêu cầu bắt buộc
          </span>
          <span style={{ color: "#445" }}>
            <span style={{ background: "#2e1f4a", color: "#c084fc", borderRadius: 4, padding: "1px 6px", fontFamily: "monospace", fontSize: "0.65rem", border: "1px solid #7c3aed55" }}>⭐</span>
            {" "}Điểm cộng
          </span>
          <span style={{ color: "#445" }}>📄 Files liên quan mỗi phase</span>
        </div>
      </div>
    </div>
  );
}
