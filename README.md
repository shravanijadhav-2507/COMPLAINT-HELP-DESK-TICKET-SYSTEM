# Complaint / Help-desk Ticket System (Group 7)

A menu-driven C console application for managing help-desk tickets, built with hand-written C data structures and **MySQL 8.0 (`helpdesk_db`)** for persistent storage.

MySQL stores the permanent data; all searching, queueing, ordering, and sorting run in memory using C data structures. Every mutation follows a **SQL-first (Prepare → Execute → Commit)** rule so a failed query or allocation never leaves RAM and MySQL out of sync.

---

## Features

| Menu | Feature | Summary |
| --- | --- | --- |
| `1` | Raise a ticket | Reads customer name, problem description, and priority (`1 = URGENT`, `2 = NORMAL`). MySQL assigns the `AUTO_INCREMENT` ticket ID. |
| `2` | Assign next ticket | Assigns the oldest waiting ticket — **urgent queue first**, then normal. Validates staff ID in C (`0` cancels). |
| `3` | Add a comment | Appends a comment to any existing ticket (`OPEN`, `ASSIGNED`, or `CLOSED`) in written order. |
| `4` | Close a ticket | Closes an `ASSIGNED` ticket and saves closing time (`OPEN` tickets must be assigned first; already-`CLOSED` tickets are rejected). |
| `5` | Search ticket by ID | Looks up the ticket in the BST (no SQL) and prints full details, assigned staff name, and all comments. |
| `6` | Show waiting tickets | Prints both `URGENT QUEUE` and `NORMAL QUEUE` in FIFO order without modifying them. |
| `7` | Closed-ticket report | Collects all `CLOSED` tickets into an array, sorts ascending by resolution time (`closedAt - createdAt`) using merge sort, and prints the average. |
| `0` | Exit | Frees queues, BST (with comments), and staff array, then closes the MySQL connection cleanly. |

---

## Data Structures & Complexity

| Structure | Module | Purpose | Time Complexity |
| --- | --- | --- | --- |
| Binary Search Tree (key: `ticket_id`) | `src/bst.c` | Single registry owning every `struct Ticket`. Balanced at startup via median insertion; rebuilt by relinking existing pointers (`rebuildBalanced`) when runtime ascending inserts exceed depth threshold. No AVL/red-black trees. | Search/insert: `O(h)` (`O(n)` worst case; `O(log n)` when balanced). Rebuild: `O(n)`. |
| Two linked queues (`urgent`, `normal`) | `src/queue.c` | FIFO waiting order storing **non-owning** `struct Ticket *` pointers into the BST. | Enqueue / dequeue / peek: `O(1)`. Display: `O(q)`. |
| Singly linked comment list (`head` + `tail`) | `src/comments.c` | Per-ticket comment history in written order. | Append: `O(1)`. Display / free: `O(k)`. |
| Merge sort (stable) | `src/sort.c`, `src/report.c` | Sorts closed-ticket report array fastest first, tie-broken by ascending ticket ID. | `O(n log n)` time, `O(n)` extra space. |
| Dynamic staff array | `src/staff.c` | Cached at startup so staff names and validation run in C without SQL `JOIN`s. | Lookup: `O(s)`. |

### Key Engineering Safeguards
- **Prepare → Execute → Commit:** Nodes are pre-allocated before SQL executes; a failed `malloc` or SQL query never leaves RAM ahead of MySQL.
- **Exact-queue assignment safety (`W-2`):** Validates `targetQueue`, front ticket pointer, `expectedId`, `STATUS_OPEN`, and queue priority before SQL. After SQL succeeds, verifies `queuePeek(targetQueue) == t` **before** dequeuing from that exact queue.
- **Safe numeric input (`D-11`):** Non-blocking empty-line check, bounded `scanf("%31s", token)`, trailing-character check + `clearInput()`, and `strtoll` with `errno == ERANGE`, `endptr`, and `[min, max]` checks before casting to `int`.
- **SQL escaping & truncation checks:** All text is escaped with `mysql_real_escape_string` and checked for `snprintf` truncation before execution.
- **Recovery (`resync`):** Rebuilds RAM from a shadow `App` load if an inconsistency or connection loss occurs, keeping existing RAM untouched if reload fails.
- **Ownership & cleanup:** Shutdown frees queues first (nodes only), then the BST (post-order, freeing each ticket's comments), then staff, then `mysql_close` + `mysql_library_end`.

---

## Prerequisites

- **MySQL Server 8.0** (running locally) and MySQL C client library (`libmysql` / `libmysqlclient`)
- **C99 compiler:**
  - Windows: GCC (e.g., Dev-Cpp MinGW64 — `C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\gcc.exe`)
  - Linux / WSL: `gcc` + `libmysqlclient-dev`
  - macOS: `clang` / `cc` + MySQL client headers/libs

---

## Database Setup

1. Ensure MySQL Server 8.0 is running.
2. Run `database.sql` in **MySQL Workbench** or the MySQL CLI:
   ```powershell
   & "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe" -u root -p < database.sql
   ```
   > **Warning:** `database.sql` starts with `DROP DATABASE IF EXISTS helpdesk_db;` and resets existing data in `helpdesk_db`.
3. Verify sample row counts: `staff` = **5**, `tickets` = **8**, `comments` = **6**.
   - Expected startup summary: `Loaded 8 ticket(s) (2 urgent waiting, 2 normal waiting), 6 comment(s), 5 staff.`
   - Expected waiting queues: `URGENT` (`#6`, `#8`), `NORMAL` (`#5`, `#7`).
   - Expected report (`7`): `#2` (`900 s`), `#1` (`3600 s`), average **`2250.00 s (37m 30s)`**.
4. *(Optional)* Create a dedicated database user scoped strictly to `helpdesk_db`:
   ```sql
   CREATE USER IF NOT EXISTS 'helpdesk_user'@'localhost' IDENTIFIED BY 'ChooseYourPassword';
   GRANT ALL PRIVILEGES ON helpdesk_db.* TO 'helpdesk_user'@'localhost';
   FLUSH PRIVILEGES;
   ```

---

## Configuration

Copy `config.example.h` to `config.h` and enter your local MySQL credentials (`config.h` is git-ignored so passwords are never committed):

```powershell
Copy-Item config.example.h config.h
```

```c
#define DB_HOST "localhost"
#define DB_USER "helpdesk_user"
#define DB_PASS "your_password"
#define DB_NAME "helpdesk_db"
#define DB_PORT 0
```

---

## Compile and Run

Run commands from inside the `Complaint Help-desk Ticket System/` directory.

### Windows (Dev-Cpp MinGW64 + MySQL Server 8.0)

```powershell
# Build
& "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\gcc.exe" -Wall -Wextra -std=c99 -g `
  -Isrc -I. -I"C:\Program Files\MySQL\MySQL Server 8.0\include" `
  src\*.c -o helpdesk.exe `
  -L"C:\Program Files\MySQL\MySQL Server 8.0\lib" -lmysql

# Run (ensure libmysql.dll is on PATH or next to helpdesk.exe)
$env:PATH = "C:\Program Files\MySQL\MySQL Server 8.0\lib;$env:PATH"
.\helpdesk.exe
```

### Linux / WSL

```sh
cc -Wall -Wextra -std=c99 -g -Isrc -I. src/*.c -o helpdesk $(mysql_config --cflags --libs)
./helpdesk
```

### macOS

```sh
cc -Wall -Wextra -std=c99 -g -Isrc -I. src/*.c -o helpdesk \
  -I/usr/local/mysql/include -L/usr/local/mysql/lib -lmysqlclient -Wl,-rpath,/usr/local/mysql/lib
./helpdesk
```

---

## Project Layout

```text
Complaint Help-desk Ticket System/
├── README.md
├── Makefile
├── .gitignore
├── config.example.h          # Copy to config.h (git-ignored)
├── database.sql              # Schema (unchanged from PDF) + sample rows
└── src/
    ├── model.h               # Core structs, constants, status codes
    ├── app.h                 # struct App runtime state container
    ├── utils.c / utils.h     # Bounded readInt (scanf + strtoll), readText, time helpers, appMalloc
    ├── comments.c / .h       # Per-ticket singly linked comment list (head + tail)
    ├── queue.c / .h          # Linked queues (urgent, normal), selectQueue, nextTicket
    ├── bst.c / .h            # BST registry, buildBalanced, rebuildBalanced, treeHeight
    ├── staff.c / .h          # Cached staff array lookup & display
    ├── sort.c / .h           # Stable hand-written merge sort
    ├── db.c / .h             # MySQL connection, escaping, SQL operations, startup load
    ├── ticket.c / .h         # Prepare-Execute-Commit workflows, resync, verifyInvariants
    ├── report.c / .h         # Closed-ticket report & average calculation
    └── main.c                # Menu loop & App lifecycle
```

---

## Member Contributions

*(Replace placeholders A–D with actual group member names and GitHub handles before submission.)*

| Member | Primary Ownership |
| --- | --- |
| Member A | `database.sql`, `db.c`, startup load, `resync` |
| Member B | `bst.c` (incl. `rebuildBalanced`), `sort.c`, `report.c`, `staff.c` |
| Member C | `queue.c`, `ticket.c` (raise, exact-queue assign, close), `nextTicket` |
| Member D | `comments.c`, `utils.c` (bounded `readInt` + `strtoll`), `main.c`, `README.md` |
