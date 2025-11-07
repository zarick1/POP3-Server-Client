#include "PlayfairCipher.h"
#include <vector>
#include <map>
#include <cctype>
#include <cstring>
#include <cstdio>

static const std::string KEYWORD = "SECURITY";
static const char FILLER = 'X';

static char matrix[5][5];
static std::map<char, std::pair<int, int> > charPositions;

static void generateMatrix() {
    charPositions.clear();
    std::memset(matrix, 0, sizeof(matrix));

    std::string key = KEYWORD;
    std::string alphabet = "ABCDEFGHIKLMNOPQRSTUVWXYZ"; // J is excluded
    std::string used = "";

    for (size_t i = 0; i < key.size(); ++i) {
        char c = toupper(key[i]);
        if (c == 'J') c = 'I';
        if (used.find(c) == std::string::npos && isalpha(c)) used += c;
    }
    for (size_t i = 0; i < alphabet.size(); ++i) {
        char c = alphabet[i];
        if (used.find(c) == std::string::npos) used += c;
    }

    int k = 0;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            matrix[i][j] = used[k];
            charPositions[used[k]] = std::make_pair(i, j);
            ++k;
        }
    }

    // Debug ispis Playfair matrice
    //printf("[DEBUG] Playfair matrica (%s):\n", KEYWORD.c_str());
    //for (int i = 0; i < 5; ++i) {
    //    for (int j = 0; j < 5; ++j) {
    //        printf("%c ", matrix[i][j]);
    //    }
    //    printf("\n");
    //}
}

std::string preprocessText(const std::string& text) {
    std::string result;

    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];

        if (isalpha(c)) {
            c = toupper(c);
            if (c == 'J') c = 'I';
            result += c;
        } else if (isdigit(c)) {
            result += 'X'; // prefiks za cifru
            result += ('A' + (c - '0'));
        } else {
            switch (c) {
                case ' ': result += 'V'; break;
                case '\r': result += 'Y'; break;
                case '\n': result += 'Z'; break;
                case '+': result += 'P'; break;
                case '-': result += 'W'; break;
                default: result += 'X'; break;
            }
        }
    }

    // Playfair digrami
    std::string digrams;
    for (size_t i = 0; i < result.length(); ++i) {
        digrams += result[i];
        if (i + 1 == result.length() || result[i] == result[i + 1]) {
            digrams += 'X';
        } else {
            digrams += result[++i];
        }
    }

    return digrams;
}




std::string postprocessText(const std::string& text) {
    std::string result;

    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];

        // Dekodiraj cifru iz para 'X' + A–J
        if (c == 'X' && i + 1 < text.size()) {
            char next = text[i + 1];
            if (next >= 'A' && next <= 'J') {
                result += ('0' + (next - 'A'));
                i++; // preskoči sledeći znak jer je deo cifre
                continue;
            }
        }

        // Ignoriši padding X između istih slova
        if (c == 'X' && i > 0 && (i == text.size() - 1 || text[i - 1] == text[i + 1])) {
            continue;
        }

        switch (c) {
            case 'V': result += ' '; break;
            case 'Y': result += '\r'; break;
            case 'Z': result += '\n'; break;
            case 'W': result += '-'; break;
            case 'P':
                if (i + 2 < text.size() && text[i + 1] == 'O' && text[i + 2] == 'K') {
                    result += '+';
                } else {
                    result += 'P';
                }
                break;
            default:
                result += c;
                break;
        }
    }

    return result;
}


std::string encryptPlayfair(const std::string& plaintext) {
    generateMatrix();
    std::string pre = preprocessText(plaintext);
    std::string enc;

    for (size_t i = 0; i < pre.length(); i += 2) {
        std::pair<int, int> p1 = charPositions[pre[i]];
        std::pair<int, int> p2 = charPositions[pre[i + 1]];
        int x1 = p1.first, y1 = p1.second;
        int x2 = p2.first, y2 = p2.second;

        if (x1 == x2) {
            enc += matrix[x1][(y1 + 1) % 5];
            enc += matrix[x2][(y2 + 1) % 5];
        } else if (y1 == y2) {
            enc += matrix[(x1 + 1) % 5][y1];
            enc += matrix[(x2 + 1) % 5][y2];
        } else {
            enc += matrix[x1][y2];
            enc += matrix[x2][y1];
        }
    }
    return enc;
}

std::string decryptPlayfair(const std::string& ciphertext) {
    generateMatrix();
    std::string dec;

    for (size_t i = 0; i < ciphertext.length(); i += 2) {
        std::pair<int, int> p1 = charPositions[ciphertext[i]];
        std::pair<int, int> p2 = charPositions[ciphertext[i + 1]];
        int x1 = p1.first, y1 = p1.second;
        int x2 = p2.first, y2 = p2.second;

        if (x1 == x2) {
            dec += matrix[x1][(y1 + 4) % 5];
            dec += matrix[x2][(y2 + 4) % 5];
        } else if (y1 == y2) {
            dec += matrix[(x1 + 4) % 5][y1];
            dec += matrix[(x2 + 4) % 5][y2];
        } else {
            dec += matrix[x1][y2];
            dec += matrix[x2][y1];
        }
    }

    return postprocessText(dec);
}
