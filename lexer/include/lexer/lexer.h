#pragma once
#include <bits/stdc++.h>
using namespace std;

struct Token {
    string lexeme; // original word
    int number;    // token type number
    int line;
    int col;
    Token(string Lexeme, int Number, int Line, int Col){
        lexeme = Lexeme;
        number = Number;
        line = Line;
        col = Col;
    }
};

void init_lexer();
queue<Token> lexical_analyze(const string& in_file_name);
