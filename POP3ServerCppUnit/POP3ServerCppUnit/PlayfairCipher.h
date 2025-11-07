#ifndef PLAYFAIRCIPHER_H
#define PLAYFAIRCIPHER_H

#include <string>

// Priprema teksta: uklanja nedozvoljene karaktere i formira digrame
std::string preprocessText(const std::string& text);

std::string postprocessText(const std::string& text);

// Šifrovanje pomoću Playfair algoritma
std::string encryptPlayfair(const std::string& plaintext);

// Dešifrovanje pomoću Playfair algoritma
std::string decryptPlayfair(const std::string& ciphertext);

#endif // PLAYFAIRCIPHER_H