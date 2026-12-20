# Sudoku Solver with Secure Login (C++17)

A console application where users register and log in before using a Sudoku solver.

## Features

**Authentication**
- `registerUser(username, password)` validates input, rejects duplicate usernames (case-insensitive), and saves the account.
- `loginUser(username, password)` reads the stored record and verifies the password.
- Clear success and error messages for both flows.
- Username rules: 3-20 characters, letters, digits and `_` only (this also blocks path-traversal such as `../x`).
- Password rules: 8-128 characters with at least one letter and one digit.
- Passwords are typed without echo (terminal) and must be confirmed at registration.
- 3 login attempts per session before returning to the main menu.

**Secure storage**
- One file per user: `users/<username>.user`.
- Only a random 16-byte salt and an iterated (10,000 rounds) salted SHA-256 hash are stored. The password itself is never saved.
- Hash comparison runs in constant time, and login failures use one generic message so attackers cannot tell which usernames exist.
- Files are set to owner read/write only (on systems that support it).

**Sudoku solver**
- Backtracking with bitmask constraint tracking and the "fewest candidates first" heuristic, so even hard puzzles solve in milliseconds.
- Validates the input puzzle (81 cells, no conflicting digits) and reports unsolvable puzzles.
- Built-in sample puzzle, or enter your own as 9 rows (`0` or `.` for blanks).

## Build and run

```
make            # builds ./sudoku_solver
./sudoku_solver
make test       # runs unit tests (SHA-256 vectors, solver, auth)
```

Requires a C++17 compiler (g++ or clang++). On Windows with MinGW, use `mingw32-make`.

## Files

| File | Purpose |
|---|---|
| `main.cpp` | Menus and console I/O |
| `auth.h/.cpp` | Registration, login, validation, file storage |
| `sha256.h/.cpp` | Self-contained SHA-256 implementation |
| `sudoku.h/.cpp` | Parsing, validation and solver |
| `test_core.cpp` | Self-checking tests |

## Security note

SHA-256 with salt and 10,000 rounds is a reasonable learning-level design with no external libraries. Production systems should use a dedicated password hash such as Argon2id, bcrypt or scrypt (for example via libsodium).

## Possible extensions

- Hint mode (reveal one cell), or step-by-step solving
- Puzzle generator with difficulty levels
- Account lockout with timed back-off, password change
- Switch storage to SQLite
