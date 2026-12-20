#pragma once
#include <array>
#include <string>

using Grid = std::array<std::array<int, 9>, 9>;  // 0 = empty cell

namespace sudoku {

// Parses 81 characters ('1'-'9' = given, '0' or '.' = blank). Spaces are ignored.
bool parse(const std::string& text, Grid& grid, std::string& error);

// Checks that the given digits do not already break a Sudoku rule.
bool isValidPuzzle(const Grid& grid, std::string& error);

// Solves in place using backtracking with the "fewest candidates first" heuristic.
// Returns false if there is no solution.
bool solve(Grid& grid);

// Pretty-prints the grid with box separators.
std::string format(const Grid& grid);

}  // namespace sudoku
