// Simple self-checking tests (no external framework needed).
#include <cstdlib>
#include <filesystem>
#include <iostream>

#include "auth.h"
#include "sha256.h"
#include "sudoku.h"

static int failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::cout << "FAIL line " << __LINE__ << ": " #cond "\n";        \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

int main() {
    // SHA-256 known-answer tests
    CHECK(sha256_hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256_hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    // Sudoku
    Grid g{};
    std::string err;
    CHECK(sudoku::parse("530070000600195000098000060800060003400803001700020006060000280000419005000080079", g, err));
    CHECK(sudoku::solve(g));
    CHECK(g[0][2] == 4 && g[8][8] == 9);
    CHECK(!sudoku::parse("123", g, err));
    CHECK(sudoku::parse("11" + std::string(79, '0'), g, err));
    CHECK(!sudoku::isValidPuzzle(g, err));  // two 1s in the same row

    // Auth
    const std::string dir = "test_users_tmp";
    std::filesystem::remove_all(dir);
    AuthManager auth(dir);
    CHECK(auth.registerUser("alice_1", "secret123").ok);
    CHECK(!auth.registerUser("Alice_1", "secret123").ok);  // duplicate (case-insensitive)
    CHECK(!auth.registerUser("ab", "secret123").ok);       // too short
    CHECK(!auth.registerUser("bad name", "secret123").ok); // invalid char
    CHECK(!auth.registerUser("../evil", "secret123").ok);  // path traversal blocked
    CHECK(!auth.registerUser("bob_22", "short1").ok);      // weak password
    CHECK(!auth.registerUser("bob_22", "onlyletters").ok); // no digit
    CHECK(auth.loginUser("alice_1", "secret123").ok);
    CHECK(!auth.loginUser("alice_1", "wrongpass1").ok);
    CHECK(!auth.loginUser("nobody", "secret123").ok);
    std::filesystem::remove_all(dir);

    std::cout << (failures == 0 ? "All tests passed.\n" : "Some tests failed.\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
