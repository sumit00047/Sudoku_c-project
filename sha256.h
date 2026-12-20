#pragma once
#include <string>

// Returns the raw 32-byte SHA-256 digest of `data`.
std::string sha256_raw(const std::string& data);

// Returns the digest as a 64-character lowercase hex string.
std::string sha256_hex(const std::string& data);

// Converts arbitrary bytes to lowercase hex.
std::string to_hex(const std::string& bytes);
