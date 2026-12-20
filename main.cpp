// Sudoku Solver with user registration and login.
#include <iostream>
#include <string>

#include "auth.h"
#include "sudoku.h"

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace {

const char* kSamplePuzzle =
    "530070000"
    "600195000"
    "098000060"
    "800060003"
    "400803001"
    "700020006"
    "060000280"
    "000419005"
    "000080079";

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt << std::flush;
    return static_cast<bool>(std::getline(std::cin, out));
}

// Reads a password without echoing it to the terminal.
bool readPassword(const std::string& prompt, std::string& out) {
    std::cout << prompt << std::flush;
#ifdef _WIN32
    out.clear();
    int ch;
    while ((ch = _getch()) != '\r' && ch != '\n' && ch != EOF) {
        if (ch == '\b') {
            if (!out.empty()) out.pop_back();
        } else {
            out.push_back(static_cast<char>(ch));
        }
    }
    std::cout << "\n";
    return true;
#else
    termios oldt{};
    const bool isTty = tcgetattr(STDIN_FILENO, &oldt) == 0;
    if (isTty) {
        termios newt = oldt;
        newt.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    bool ok = static_cast<bool>(std::getline(std::cin, out));
    if (isTty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        std::cout << "\n";
    }
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return ok;
#endif
}

void doRegister(const AuthManager& auth) {
    std::string user, pass, confirm;
    std::cout << "\n--- Register ---\n"
              << "Username: 3-20 letters, digits or underscores.\n"
              << "Password: at least 8 characters with a letter and a digit.\n";
    if (!readLine("Username: ", user)) return;
    user = trim(user);
    if (!readPassword("Password: ", pass)) return;
    if (!readPassword("Confirm password: ", confirm)) return;

    if (pass != confirm) {
        std::cout << "Error: passwords do not match.\n";
        return;
    }
    AuthResult r = auth.registerUser(user, pass);
    std::cout << (r.ok ? "Success: " : "Error: ") << r.message << "\n";
}

bool doLogin(const AuthManager& auth, std::string& loggedIn) {
    std::cout << "\n--- Login ---\n";
    for (int attempt = 1; attempt <= 3; ++attempt) {
        std::string user, pass;
        if (!readLine("Username: ", user)) return false;
        user = trim(user);
        if (!readPassword("Password: ", pass)) return false;

        AuthResult r = auth.loginUser(user, pass);
        std::cout << (r.ok ? "Success: " : "Error: ") << r.message << "\n";
        if (r.ok) {
            loggedIn = user;
            return true;
        }
        if (attempt < 3) std::cout << "Attempt " << attempt << " of 3. Try again.\n";
    }
    std::cout << "Too many failed attempts. Returning to the main menu.\n";
    return false;
}

void solveAndPrint(Grid grid) {
    std::string err;
    if (!sudoku::isValidPuzzle(grid, err)) {
        std::cout << "Error: " << err << "\n";
        return;
    }
    std::cout << "\nPuzzle:\n" << sudoku::format(grid);
    if (sudoku::solve(grid)) {
        std::cout << "\nSolution:\n" << sudoku::format(grid);
    } else {
        std::cout << "\nThis puzzle has no solution.\n";
    }
}

void solveSample() {
    Grid g{};
    std::string err;
    sudoku::parse(kSamplePuzzle, g, err);
    solveAndPrint(g);
}

void solveCustom() {
    std::cout << "\nEnter the puzzle as 9 rows of 9 characters.\n"
              << "Use digits 1-9 for given cells and 0 or . for blanks (spaces are ignored).\n";
    std::string all;
    for (int i = 1; i <= 9; ++i) {
        std::string row;
        if (!readLine("Row " + std::to_string(i) + ": ", row)) return;
        all += row;
    }
    Grid g{};
    std::string err;
    if (!sudoku::parse(all, g, err)) {
        std::cout << "Error: " << err << "\n";
        return;
    }
    solveAndPrint(g);
}

void solverMenu(const std::string& user) {
    while (true) {
        std::cout << "\n=== Sudoku Solver (logged in as " << user << ") ===\n"
                  << "1. Solve the built-in sample puzzle\n"
                  << "2. Enter my own puzzle\n"
                  << "3. Logout\n";
        std::string choice;
        if (!readLine("Choose: ", choice)) return;
        choice = trim(choice);
        if (choice == "1") solveSample();
        else if (choice == "2") solveCustom();
        else if (choice == "3") {
            std::cout << "Logged out. Goodbye, " << user << "!\n";
            return;
        } else std::cout << "Invalid choice.\n";
    }
}

}  // namespace

int main() {
    AuthManager auth("users");

    while (true) {
        std::cout << "\n=== Sudoku Solver ===\n"
                  << "1. Register\n"
                  << "2. Login\n"
                  << "3. Exit\n";
        std::string choice;
        if (!readLine("Choose: ", choice)) break;
        choice = trim(choice);

        if (choice == "1") {
            doRegister(auth);
        } else if (choice == "2") {
            std::string user;
            if (doLogin(auth, user)) solverMenu(user);
        } else if (choice == "3") {
            std::cout << "Goodbye!\n";
            break;
        } else {
            std::cout << "Invalid choice.\n";
        }
    }
    return 0;
}
