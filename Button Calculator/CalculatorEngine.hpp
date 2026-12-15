#pragma once

#include <istream>
#include <string>
#include <vector>

class Token {
public:
    char kind;
    double value;
    std::string name;

    explicit Token(char ch) : kind(ch), value(0.0) {}
    Token(char ch, double val) : kind(ch), value(val) {}
    Token(char ch, std::string n) : kind(ch), value(0.0), name(std::move(n)) {}
};

class Token_stream {
public:
    explicit Token_stream(std::istream& in) : input_(in), full_(false), buffer_(0) {}

    Token get();
    void putback(Token t);
    void ignore(char c);

private:
    std::istream& input_;
    bool full_;
    Token buffer_;
};

struct Variable {
    std::string name;
    double value;

    Variable(std::string n, double v) : name(std::move(n)), value(v) {}
};

void reset_variables_with_defaults();
double define_name(const std::string& var, double val);
double evaluate_line(const std::string& expr_line);