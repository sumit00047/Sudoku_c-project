#include "auth.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>

#include "sha256.h"

namespace fs = std::filesystem;

namespace {

const int kIterations = 10000;   // key-stretching rounds
const size_t kSaltBytes = 16;

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string randomSalt() {
    std::random_device rd;
    std::string salt;
    for (size_t i = 0; i < kSaltBytes; ++i) salt.push_back(static_cast<char>(rd() & 0xff));
    return to_hex(salt);
}

// Salted + iterated hash: H(H(...H(salt + password)...)) mixed with salt each round.
std::string hashPassword(const std::string& password, const std::string& saltHex, int iterations) {
    std::string digest = sha256_raw(saltHex + password);
    for (int i = 1; i < iterations; ++i) digest = sha256_raw(digest + saltHex + password);
    return to_hex(digest);
}

// Compares without returning early, so timing does not leak where strings differ.
bool constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i) diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

}  // namespace

AuthManager::AuthManager(std::string dir) : dir_(std::move(dir)) {}

std::string AuthManager::pathFor(const std::string& username) const {
    // Usernames are validated to [A-Za-z0-9_], so this cannot escape dir_.
    return (fs::path(dir_) / (toLower(username) + ".user")).string();
}

bool AuthManager::validateUsername(const std::string& u, std::string& error) {
    if (u.size() < 3 || u.size() > 20) {
        error = "Username must be 3-20 characters long.";
        return false;
    }
    for (unsigned char c : u) {
        if (!(std::isalnum(c) || c == '_')) {
            error = "Username may contain only letters, digits and underscores.";
            return false;
        }
    }
    return true;
}

bool AuthManager::validatePassword(const std::string& p, std::string& error) {
    if (p.size() < 8) {
        error = "Password must be at least 8 characters long.";
        return false;
    }
    if (p.size() > 128) {
        error = "Password must be at most 128 characters long.";
        return false;
    }
    bool letter = false, digit = false;
    for (unsigned char c : p) {
        if (std::isalpha(c)) letter = true;
        if (std::isdigit(c)) digit = true;
    }
    if (!letter || !digit) {
        error = "Password must contain at least one letter and one digit.";
        return false;
    }
    return true;
}

AuthResult AuthManager::registerUser(const std::string& username, const std::string& password) const {
    std::string err;
    if (!validateUsername(username, err)) return {false, err};
    if (!validatePassword(password, err)) return {false, err};

    std::error_code ec;
    fs::create_directories(dir_, ec);
    if (ec) return {false, "Could not create the user storage directory."};

    const std::string path = pathFor(username);
    if (fs::exists(path, ec)) return {false, "That username is already taken."};

    const std::string salt = randomSalt();
    const std::string hash = hashPassword(password, salt, kIterations);

    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out) return {false, "Could not save your account. Please try again."};
    out << "version=1\n"
        << "iterations=" << kIterations << "\n"
        << "salt=" << salt << "\n"
        << "hash=" << hash << "\n";
    out.close();
    if (!out) return {false, "Could not save your account. Please try again."};

    // Best effort: make the file readable/writable by the owner only (no-op on Windows).
    fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write,
                    fs::perm_options::replace, ec);

    return {true, "Registration successful. Welcome, " + username + "!"};
}

AuthResult AuthManager::loginUser(const std::string& username, const std::string& password) const {
    // One generic message for every failure, so attackers cannot learn which usernames exist.
    const AuthResult fail{false, "Invalid username or password."};

    std::string err;
    if (!validateUsername(username, err)) return fail;

    std::ifstream in(pathFor(username));
    if (!in) return fail;

    std::map<std::string, std::string> fields;
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        fields[line.substr(0, eq)] = line.substr(eq + 1);
    }

    if (!fields.count("salt") || !fields.count("hash") || !fields.count("iterations")) {
        return {false, "Account data is corrupted."};
    }

    int iterations = 0;
    try {
        iterations = std::stoi(fields["iterations"]);
    } catch (...) {
        return {false, "Account data is corrupted."};
    }
    if (iterations < 1 || iterations > 10000000) return {false, "Account data is corrupted."};

    const std::string computed = hashPassword(password, fields["salt"], iterations);
    if (!constantTimeEquals(computed, fields["hash"])) return fail;

    return {true, "Login successful. Welcome back, " + username + "!"};
}
