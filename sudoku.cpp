#include "sudoku.h"

#include <bitset>
#include <sstream>

namespace sudoku {

namespace {

inline int boxOf(int r, int c) { return (r / 3) * 3 + c / 3; }

// rows[r], cols[c], boxes[b] are bitmasks: bit d set means digit d is already used.
bool rec(Grid& g, int* rows, int* cols, int* boxes) {
    int bestR = -1, bestC = -1, bestCount = 10, bestMask = 0;

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            if (g[r][c] != 0) continue;
            int mask = ~(rows[r] | cols[c] | boxes[boxOf(r, c)]) & 0x3FE;  // bits 1..9
            int count = static_cast<int>(std::bitset<10>(mask).count());
            if (count == 0) return false;  // dead end
            if (count < bestCount) {
                bestCount = count;
                bestR = r;
                bestC = c;
                bestMask = mask;
            }
        }
    }
    if (bestR == -1) return true;  // no empty cells left: solved

    const int b = boxOf(bestR, bestC);
    for (int d = 1; d <= 9; ++d) {
        if (!(bestMask & (1 << d))) continue;
        g[bestR][bestC] = d;
        rows[bestR] |= 1 << d;
        cols[bestC] |= 1 << d;
        boxes[b] |= 1 << d;

        if (rec(g, rows, cols, boxes)) return true;

        g[bestR][bestC] = 0;
        rows[bestR] &= ~(1 << d);
        cols[bestC] &= ~(1 << d);
        boxes[b] &= ~(1 << d);
    }
    return false;
}

}  // namespace

bool parse(const std::string& text, Grid& grid, std::string& error) {
    std::string cells;
    for (char ch : text) {
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '|' || ch == '-' || ch == '+')
            continue;
        cells.push_back(ch);
    }
    if (cells.size() != 81) {
        error = "A puzzle needs exactly 81 cells (got " + std::to_string(cells.size()) + ").";
        return false;
    }
    for (int i = 0; i < 81; ++i) {
        char ch = cells[i];
        if (ch == '.' || ch == '0') {
            grid[i / 9][i % 9] = 0;
        } else if (ch >= '1' && ch <= '9') {
            grid[i / 9][i % 9] = ch - '0';
        } else {
            error = std::string("Invalid character '") + ch + "'. Use 1-9, 0 or '.'.";
            return false;
        }
    }
    return true;
}

bool isValidPuzzle(const Grid& g, std::string& error) {
    int rows[9] = {0}, cols[9] = {0}, boxes[9] = {0};
    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            int d = g[r][c];
            if (d == 0) continue;
            int bit = 1 << d;
            int b = boxOf(r, c);
            if ((rows[r] & bit) || (cols[c] & bit) || (boxes[b] & bit)) {
                error = "Digit " + std::to_string(d) + " at row " + std::to_string(r + 1) +
                        ", column " + std::to_string(c + 1) + " conflicts with another digit.";
                return false;
            }
            rows[r] |= bit;
            cols[c] |= bit;
            boxes[b] |= bit;
        }
    }
    return true;
}

bool solve(Grid& g) {
    std::string err;
    if (!isValidPuzzle(g, err)) return false;

    int rows[9] = {0}, cols[9] = {0}, boxes[9] = {0};
    for (int r = 0; r < 9; ++r)
        for (int c = 0; c < 9; ++c)
            if (g[r][c]) {
                rows[r] |= 1 << g[r][c];
                cols[c] |= 1 << g[r][c];
                boxes[boxOf(r, c)] |= 1 << g[r][c];
            }
    return rec(g, rows, cols, boxes);
}

std::string format(const Grid& g) {
    std::ostringstream out;
    for (int r = 0; r < 9; ++r) {
        if (r % 3 == 0) out << "+-------+-------+-------+\n";
        for (int c = 0; c < 9; ++c) {
            if (c % 3 == 0) out << "| ";
            out << (g[r][c] ? char('0' + g[r][c]) : '.') << ' ';
        }
        out << "|\n";
    }
    out << "+-------+-------+-------+\n";
    return out.str();
}

}  // namespace sudoku
