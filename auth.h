#pragma once
#include <string>

struct AuthResult {
    bool ok;
    std::string message;
};

// Handles user registration and login.
// Each user is stored in its own file: <dir>/<username>.user
// The file holds a random salt and a salted, iterated SHA-256 hash.
// The plain-text password is never written to disk.
class AuthManager {
public:
    explicit AuthManager(std::string dir = "users");

    AuthResult registerUser(const std::string& username, const std::string& password) const;
    AuthResult loginUser(const std::string& username, const std::string& password) const;

    // Validation helpers (public so they can be unit-tested).
    static bool validateUsername(const std::string& username, std::string& error);
    static bool validatePassword(const std::string& password, std::string& error);

private:
    std::string dir_;
    std::string pathFor(const std::string& username) const;
};
