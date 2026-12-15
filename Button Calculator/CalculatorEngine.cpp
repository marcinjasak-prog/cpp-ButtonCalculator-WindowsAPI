#include "CalculatorEngine.hpp"

#include <cctype>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

    constexpr char number = '8';
    constexpr char quit_tok = 'q';
    constexpr char print_tok = ';';
    constexpr char name_tok = 'a';
    constexpr char let_tok = 'L';
    const std::string declkey = "let";

    [[noreturn]] void error(const std::string& msg) {
        throw std::runtime_error(msg);
    }

    [[noreturn]] void error(const std::string& s1, const std::string& s2) {
        error(s1 + s2);
    }

    template <typename Target, typename Source>
    Target narrow_cast(Source src) {
        Target tgt = static_cast<Target>(src);
        if (static_cast<Source>(tgt) != src) {
            error("Invalid narrowing conversion");
        }
        return tgt;
    }

    std::vector<Variable> var_table;

    double get_value(const std::string& s) {
        for (const auto& v : var_table) {
            if (v.name == s) return v.value;
        }
        error("get: undefined variable ", s);
    }

    bool is_declared(const std::string& var) {
        for (const auto& v : var_table) {
            if (v.name == var) return true;
        }
        return false;
    }

    double expression(Token_stream& ts);

    double primary(Token_stream& ts) {
        Token t = ts.get();
        switch (t.kind) {
        case '(': {
            double d = expression(ts);
            t = ts.get();
            if (t.kind != ')') error("')' expected");
            return d;
        }
        case number:
            return t.value;
        case name_tok:
            return get_value(t.name);
        case '-':
            return -primary(ts);
        case '+':
            return primary(ts);
        default:
            error("Primary expected.");
        }
    }

    double term(Token_stream& ts) {
        double left = primary(ts);
        Token t = ts.get();

        while (true) {
            switch (t.kind) {
            case '*':
                left *= primary(ts);
                t = ts.get();
                break;
            case '/': {
                double d = primary(ts);
                if (d == 0.0) error("Division by zero.");
                left /= d;
                t = ts.get();
                break;
            }
            case '%': {
                int i1 = narrow_cast<int>(left);
                int i2 = narrow_cast<int>(primary(ts));
                if (i2 == 0) error("%: Division by zero.");
                left = static_cast<double>(i1 % i2);
                t = ts.get();
                break;
            }
            default:
                ts.putback(t);
                return left;
            }
        }
    }

    double expression(Token_stream& ts) {
        double left = term(ts);
        Token t = ts.get();

        while (true) {
            switch (t.kind) {
            case '+':
                left += term(ts);
                t = ts.get();
                break;
            case '-':
                left -= term(ts);
                t = ts.get();
                break;
            default:
                ts.putback(t);
                return left;
            }
        }
    }

    double declaration(Token_stream& ts) {
        Token t = ts.get();
        if (t.kind != name_tok) error("Name expected in declaration.");
        std::string var_name = t.name;

        Token t2 = ts.get();
        if (t2.kind != '=') error("'=' missing in declaration of ", var_name);

        double d = expression(ts);
        define_name(var_name, d);
        return d;
    }

    double statement(Token_stream& ts) {
        Token t = ts.get();
        switch (t.kind) {
        case let_tok:
            return declaration(ts);
        default:
            ts.putback(t);
            return expression(ts);
        }
    }

} // namespace

void Token_stream::putback(Token t) {
    if (full_) error("putback() into a full buffer.");
    buffer_ = std::move(t);
    full_ = true;
}

Token Token_stream::get() {
    if (full_) {
        full_ = false;
        return buffer_;
    }

    char ch;
    if (!(input_ >> ch)) {
        return Token(print_tok);
    }

    switch (ch) {
    case quit_tok:
    case print_tok:
    case '(':
    case ')':
    case '+':
    case '-':
    case '*':
    case '/':
    case '%':
    case '=':
        return Token(ch);
    case '.':
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9': {
        input_.putback(ch);
        double val = 0.0;
        input_ >> val;
        return Token(number, val);
    }
    default:
        if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
            std::string s;
            s += ch;
            while (input_.get(ch) && (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_')) {
                s += ch;
            }
            if (input_) {
                input_.putback(ch);
            }
            if (s == declkey) return Token(let_tok);
            return Token(name_tok, s);
        }
        error("Bad token: ", std::string(1, ch));
    }
}

void Token_stream::ignore(char c) {
    if (full_ && c == buffer_.kind) {
        full_ = false;
        return;
    }
    full_ = false;

    char ch = 0;
    while (input_ >> ch) {
        if (ch == c) return;
    }
}

double define_name(const std::string& var, double val) {
    if (is_declared(var)) error(var, " declared twice.");
    var_table.emplace_back(var, val);
    return val;
}

void reset_variables_with_defaults() {
    var_table.clear();
    define_name("pi", 3.1415926535);
    define_name("e", 2.7182818284);
}

double evaluate_line(const std::string& expr_line) {
    std::istringstream iss(expr_line + ";");
    Token_stream ts(iss);
    return statement(ts);
}