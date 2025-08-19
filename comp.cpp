#include <cmath>
#include <iostream>
#include <memory>
#include <optional>
#include <readline/history.h>
#include <readline/readline.h>
#include <unordered_map>
#include <variant>
#include <vector>

enum class OperatorT {
  Plus,  // Prefix or infix
  Minus, // Prefix or infix
  Div,
  Mul,
  Exp,
  LParen,
  RParen,
  Equals,
  Factorial
};

using NumberT = float;
using VarT = std::string;

struct Span {
  size_t start, end;
  bool unknown{false};

  Span(size_t start, size_t end) : start(start), end(end) {}
  Span() : unknown{true} {}
};

struct Token {
  Span where;
  std::variant<OperatorT, NumberT, VarT> value;
};

struct Error {
  Span where;
  std::string what;
};

struct Fail {};

using LexerResult = std::variant<Token, Error, Fail>;

struct Lexer {
  std::string input;
  size_t cursor{0};

  char peek() {
    if (cursor >= input.length())
      return EOF;
    return input[cursor];
  }

  void bump() { cursor += 1; }

  std::string_view peekN(size_t N) {
    if (N >= input.length() - cursor)
      return {};

    return {input.data() + cursor, N};
  }

  void bumpN(size_t N) { cursor += N; }

  Lexer(std::string &&input) : input(std::move(input)) {}

  LexerResult parse_number() {
    size_t start = cursor;
    for (char c = peek(); isdigit(c); bump(), c = peek()) {
    }
    if (cursor == start)
      return Fail{};
    if (peek() == '.') {
      bump();
      size_t dot = cursor;
      for (char c = peek(); isdigit(c); bump(), c = peek()) {
      }
      if (dot == cursor)
        return Error{{dot - 1, dot}, "Trailing floating-point"};
    }

    std::string num = input.substr(start, cursor - start);
    try {
      return Token{{start, cursor}, std::stof(num)};
    } catch (...) {
      return Error{{start, cursor},
                   "Failed to parse number. Possibly too large."};
    }
  }

  bool is_symbol(char c) {
    return isalnum(c) || c == '_' || c == '\'' || c == '$';
  }

  LexerResult parse_symbol() {
    if (char c = peek(); !is_symbol(c))
      return Fail{};
    size_t start = cursor;
    for (char c = peek(); is_symbol(c); bump(), c = peek()) {
    }
    if (cursor == start)
      return Fail{};
    std::string sym = input.substr(start, cursor - start);
    return Token{{start, cursor}, sym};
  }

  LexerResult parse_operand() {
    char c = peek();
    if (c == EOF)
      return Fail{};
    switch (c) {
    case '+':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Plus};
    case '-':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Minus};
    case '*':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Mul};
    case '/':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Div};
    case '^':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Exp};
    case '(':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::LParen};
    case ')':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::RParen};
    case '=':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Equals};
    case '!':
      bump();
      return Token{{cursor - 1, cursor}, OperatorT::Factorial};
    default:
      return Fail{};
    }
  }

  // Doesn't return Fail
  LexerResult parse_one() {
    auto res = parse_number();
    if (!std::holds_alternative<Fail>(res))
      return res;
    res = parse_symbol();
    if (!std::holds_alternative<Fail>(res))
      return res;
    res = parse_operand();
    if (!std::holds_alternative<Fail>(res))
      return res;
    return Error{{cursor, cursor + 1}, "Unknown token type"};
  }

  std::variant<std::vector<Token>, Error> parse_all() {
    std::vector<Token> toks{};

    for (char c = peek(); c != EOF; c = peek()) {
      if (std::isspace(c)) {
        bump();
        continue;
      }
      auto res = parse_one();
      if (std::holds_alternative<Error>(res)) {
        return std::get<Error>(res);
      } else {
        toks.push_back(std::get<Token>(res));
      }
    }

    return toks;
  }
};

enum class Operator { Add, Sub, Mul, Div, Neg, Pos, Exp, Equals, Factorial };

int operator_value(OperatorT op) {
  switch (op) {
  case OperatorT::Plus:
    return 10;
  case OperatorT::Minus:
    return 10;
  case OperatorT::Div:
    return 20;
  case OperatorT::Mul:
    return 20;
  case OperatorT::Exp:
    return 30;
  case OperatorT::Factorial:
    return 40;
  case OperatorT::Equals:
    return 1;
  case OperatorT::LParen:
    return 0;
  case OperatorT::RParen:
    return 0;
  default:
    return -1;
  }
}

std::string op2str(Operator op) {
  switch (op) {
  case Operator::Add:
    return "Add";
  case Operator::Sub:
    return "Sub";
  case Operator::Mul:
    return "Mul";
  case Operator::Div:
    return "Div";
  case Operator::Neg:
    return "Neg";
  case Operator::Pos:
    return "Pos";
  case Operator::Exp:
    return "Exp";
  case Operator::Equals:
    return "Equals";
  case Operator::Factorial:
    return "Factorial";
  default:
    return "";
  }
}

struct Expr;

struct Binary {
  Operator op;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;
};

struct Unary {
  Operator op;
  std::unique_ptr<Expr> val;
};

using Number = float;
using Var = std::string;

struct Expr {
  Span where;
  std::variant<Binary, Unary, Number, Var> value;

  std::string to_string() {
    if (std::holds_alternative<Number>(value)) {
      return std::to_string(std::get<Number>(value));
    } else if (std::holds_alternative<Var>(value)) {
      return std::get<Var>(value);
    } else if (std::holds_alternative<Unary>(value)) {
      auto &unary = std::get<Unary>(value);
      std::string op{"["};
      op += op2str(unary.op);
      op += " ";
      op += unary.val->to_string();
      op += "]";
      return op;
    } else if (std::holds_alternative<Binary>(value)) {
      auto &binary = std::get<Binary>(value);
      std::string op{"("};
      op += op2str(binary.op);
      op += " ";
      op += binary.left->to_string();
      op += " ";
      op += binary.right->to_string();
      op += ")";
      return op;
    } else {
      return "(unknown)";
    }
  }
};

using ParserResult = std::variant<Expr, Error>;

struct Parser {
  std::vector<Token> tokens;
  size_t cursor{0};
  Parser(std::vector<Token> &&tokens) : tokens(std::move(tokens)) {}

  std::optional<Token> peek() {
    if (cursor >= tokens.size())
      return std::nullopt;
    return tokens[cursor];
  }

  void bump() { cursor += 1; }

  ParserResult parse_expr(int precedence) {
    auto left = lval();
    if (std::holds_alternative<Error>(left))
      return left;
    Expr leftExp = std::move(std::get<Expr>(left));
    while (1) {
      auto tok = peek();
      if (!tok.has_value())
        break;
      if (!std::holds_alternative<OperatorT>(tok->value)) {
        return Error{tok->where, "Expected operator."};
      }
      auto op = std::get<OperatorT>(tok->value);
      if (operator_value(op) <= precedence)
        break;
      bump();
      auto res = rval(std::move(leftExp), op, tok->where);
      if (std::holds_alternative<Error>(res))
        return res;
      leftExp = std::move(std::get<Expr>(res));
    }
    return leftExp;
  }

  ParserResult rval(Expr left, OperatorT op, Span pos) {
    switch (op) {
    case OperatorT::Plus: {
      auto res = parse_expr(operator_value(op));
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos,
                  Binary{Operator::Add, std::make_unique<Expr>(std::move(left)),
                         std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Minus: {
      auto res = parse_expr(operator_value(op));
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos,
                  Binary{Operator::Sub, std::make_unique<Expr>(std::move(left)),
                         std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Div: {
      auto res = parse_expr(operator_value(op));
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos,
                  Binary{Operator::Div, std::make_unique<Expr>(std::move(left)),
                         std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Mul: {
      auto res = parse_expr(operator_value(op));
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos,
                  Binary{Operator::Mul, std::make_unique<Expr>(std::move(left)),
                         std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Equals: {
      auto res = parse_expr(operator_value(op));
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos, Binary{Operator::Equals,
                              std::make_unique<Expr>(std::move(left)),
                              std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Exp: {
      auto res = parse_expr(operator_value(op) - 1);
      if (std::holds_alternative<Error>(res))
        return res;
      auto right = std::move(std::get<Expr>(res));
      return Expr{pos,
                  Binary{Operator::Exp, std::make_unique<Expr>(std::move(left)),
                         std::make_unique<Expr>(std::move(right))}};
    }
    case OperatorT::Factorial: {
      return Expr{pos, Unary{Operator::Factorial,
                             std::make_unique<Expr>(std::move(left))}};
    }
    default:
      return Error{peek().value_or(Token{}).where, "Unexpected rval."};
    }
  }

  ParserResult lval() {
    auto tok = peek();
    if (!tok.has_value())
      return Error{tokens[tokens.size() - 1].where,
                   "Expected token, found none."};
    auto val = tok->value;
    if (std::holds_alternative<NumberT>(val)) {
      bump();
      return Expr{tok->where, std::get<NumberT>(val)};
    } else if (std::holds_alternative<VarT>(val)) {
      bump();
      return Expr{tok->where, std::get<VarT>(val)};
    } else if (std::holds_alternative<OperatorT>(val)) {
      auto op = std::get<OperatorT>(val);
      switch (op) {
      case OperatorT::Plus: {
        bump();
        auto right = parse_expr(operator_value(op));
        if (std::holds_alternative<Error>(right))
          return right;
        auto &ex = std::get<Expr>(right);
        return Expr{tok->where, Unary{Operator::Pos,
                                      std::make_unique<Expr>(std::move(ex))}};
      }
      case OperatorT::Minus: {
        bump();
        auto right = parse_expr(operator_value(op));
        if (std::holds_alternative<Error>(right))
          return right;
        auto &ex = std::get<Expr>(right);
        return Expr{tok->where, Unary{Operator::Neg,
                                      std::make_unique<Expr>(std::move(ex))}};
      }
      case OperatorT::LParen: {
        bump();
        auto right = parse_expr(0);
        if (std::holds_alternative<Error>(right))
          return right; // Want to print error explicitly before parenthesis
                        // errors
        auto paren = peek();
        if (!paren.has_value() ||
            !std::holds_alternative<OperatorT>(paren->value) ||
            std::get<OperatorT>(paren->value) != OperatorT::RParen)
          return Error{tok->where, "Parenthesis opened but never closed."};
        bump();
        return right;
      }
      default:
        return Error{tok->where, "Expected lvalue"};
      }
    } else {
      return Error{tok->where,
                   "Unreachable (?) Forgot to handle newly added token."};
    }
  }
};

int factorial(int n) {
  int val = 1;
  for (int i = 1; i <= n; ++i) {
    val *= i;
  }
  return val;
}

using EvalResult = std::variant<float, Error>;
EvalResult evaluate(Expr &ex, std::unordered_map<std::string, float> &vars,
                    int depth) {
  if (std::holds_alternative<Number>(ex.value)) {
    return std::get<Number>(ex.value);
  } else if (std::holds_alternative<Var>(ex.value)) {
    auto var = std::get<Var>(ex.value);
    if (!vars.contains(var))
      return Error{ex.where, "Variable '" + var + "' not defined."};
    return vars[var];
  } else if (std::holds_alternative<Binary>(ex.value)) {
    auto &binary = std::get<Binary>(ex.value);
    if (binary.op == Operator::Equals) {
      if (depth != 0)
        return Error{ex.where, "Can only use '=' at the top-level."};
      if (!std::holds_alternative<Var>(binary.left->value))
        return Error{ex.where, "Expected variable on LHS of equals."};
      auto var = std::get<Var>(binary.left->value);
      auto resr = evaluate(*binary.right, vars, depth + 1);
      if (std::holds_alternative<Error>(resr))
        return resr;
      auto right = std::get<float>(resr);
      vars[var] = right;
      return right;
    }
    auto resl = evaluate(*binary.left, vars, depth + 1);
    if (std::holds_alternative<Error>(resl))
      return resl;
    auto left = std::get<float>(resl);
    auto resr = evaluate(*binary.right, vars, depth + 1);
    if (std::holds_alternative<Error>(resr))
      return resr;
    auto right = std::get<float>(resr);
    switch (binary.op) {
    case Operator::Add:
      return left + right;
    case Operator::Sub:
      return left - right;
    case Operator::Mul:
      return left * right;
    case Operator::Div: {
      if (right == 0)
        return Error{binary.right->where, "Division by zero."};
      return left / right;
    }
    case Operator::Exp:
      return powf(left, right);
    default:
      return Error{{}, "Unreachable"};
    }
  } else if (std::holds_alternative<Unary>(ex.value)) {
    auto &unary = std::get<Unary>(ex.value);
    auto resr = evaluate(*unary.val, vars, depth + 1);
    if (std::holds_alternative<Error>(resr))
      return resr;
    auto right = std::get<float>(resr);
    switch (unary.op) {
    case Operator::Neg:
      return right * -1;
    case Operator::Pos:
      return right;
    case Operator::Factorial: {
      if (right < 0) {
        return Error{unary.val->where, "Factorial is defined on >=0."};
      }
      return static_cast<float>(factorial(std::floor(right)));
    }
    default:
      return Error{{}, "Unreachable"};
    }
  } else {
    return Error{{}, "Unimplemented expression case."};
  }
}

void print_error(Error err, std::string &input) {
  std::cout << input << std::endl;
  if (!err.where.unknown) {
    for (size_t i = 0; i < err.where.start; ++i) {
      std::cout << " ";
    }
    for (size_t i = 0; i < err.where.end - err.where.start; ++i) {
      std::cout << "^";
    }
    std::cout << std::endl;
  }
  std::cout << "Error: " << err.what << std::endl;
}

int main() {
  char *input;
  std::unordered_map<std::string, float> vars{{"PI", 3.14159}};
  while ((input = readline("$> ")) != nullptr) {
    if (strlen(input) == 0) {
      continue;
    }
    add_history(input);
    Lexer lex{std::move(input)};
    auto res = lex.parse_all();
    if (std::holds_alternative<Error>(res)) {
      auto err = std::get<Error>(res);
      print_error(err, lex.input);
      free(input);
      continue;
    }
    auto tokens = std::get<std::vector<Token>>(res);
    Parser prs{std::move(tokens)};
    auto res2 = prs.parse_expr(0);
    if (std::holds_alternative<Error>(res2)) {
      auto err = std::get<Error>(res2);
      print_error(err, lex.input);
      free(input);
      continue;
    }
    auto expr = std::move(std::get<Expr>(res2));
    std::cout << "PARSED: " << expr.to_string() << std::endl;
    auto eval_res = evaluate(expr, vars, 0);
    if (std::holds_alternative<Error>(eval_res)) {
      auto err = std::get<Error>(eval_res);
      print_error(err, lex.input);
      free(input);
      continue;
    }
    auto val = std::get<float>(eval_res);
    std::cout << "=> " << val << std::endl;
    vars["$0"] = val;
    free(input);
  }
  return 0;
}
