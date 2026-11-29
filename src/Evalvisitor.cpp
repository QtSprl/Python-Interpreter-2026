#include "Evalvisitor.h"

#include <cmath>
#include <cstdio>
#include <stdexcept>

// 按语句类型，解析语句，访问对应节点

std::any EvalVisitor::visitFile_input(Python3Parser::File_inputContext *ctx) {
  for (auto *stmt : ctx->stmt()) visit(stmt);
  return {};
}

std::any EvalVisitor::visitStmt(Python3Parser::StmtContext *ctx) {
  if (auto *s = ctx->simple_stmt()) return visit(s);
  return visit(ctx->compound_stmt());
}

std::any EvalVisitor::visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) {
  return visit(ctx->small_stmt());
}

std::any EvalVisitor::visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) {
  if (auto *e = ctx->expr_stmt()) return visit(e);
  return visit(ctx->flow_stmt());
}

std::any EvalVisitor::visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) {
  if (auto *i = ctx->if_stmt()) return visit(i);
  if (auto *w = ctx->while_stmt()) return visit(w);
  return visit(ctx->funcdef());
}

std::any EvalVisitor::visitSuite(Python3Parser::SuiteContext *ctx) {
  if (auto *s = ctx->simple_stmt()) return visit(s);
  for (auto *stmt : ctx->stmt()) visit(stmt);
  return {};
}

std::any EvalVisitor::visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) {
  if (auto *r = ctx->return_stmt()) return visit(r);
  if (auto *b = ctx->break_stmt()) return visit(b);
  return visit(ctx->continue_stmt());
}

std::any EvalVisitor::visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) {
  if (auto *t = ctx->testlist()) throw ReturnSignal{visit(t)};
  throw ReturnSignal{std::any(None{})};
}

std::any EvalVisitor::visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) {
  throw BreakSignal{};
}

std::any EvalVisitor::visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) {
  throw ContinueSignal{};
}

// 表达式求值

bool EvalVisitor::is_int(const std::any &a) { return a.type() == typeid(sjtu::int2048); }
bool EvalVisitor::is_float(const std::any &a) { return a.type() == typeid(double); }
bool EvalVisitor::is_bool(const std::any &a) { return a.type() == typeid(bool); }
bool EvalVisitor::is_str(const std::any &a) { return a.type() == typeid(std::string); }
bool EvalVisitor::is_none(const std::any &a) { return a.type() == typeid(None); }
bool EvalVisitor::is_tuple(const std::any &a) { return a.type() == typeid(std::vector<std::any>); }
bool EvalVisitor::is_func(const std::any &a) { return a.type() == typeid(std::shared_ptr<Function>); }
bool EvalVisitor::is_num(const std::any &a) { return is_int(a) || is_float(a) || is_bool(a); }

sjtu::int2048 EvalVisitor::to_int(const std::any &a) {
  if (is_bool(a)) return sjtu::int2048(std::any_cast<bool>(a) ? 1 : 0);
  return std::any_cast<const sjtu::int2048 &>(a);
}

double EvalVisitor::int_to_double(const sjtu::int2048 &x) {
  std::ostringstream oss;
  oss << x;
  return std::stod(oss.str());
}

double EvalVisitor::to_double(const std::any &a) {
  if (is_bool(a)) return std::any_cast<bool>(a) ? 1.0 : 0.0;
  if (is_float(a)) return std::any_cast<double>(a);
  return int_to_double(std::any_cast<const sjtu::int2048 &>(a));
}

bool EvalVisitor::truthy(const std::any &a) {
  if (is_none(a)) return false;
  if (is_bool(a)) return std::any_cast<bool>(a);
  if (is_int(a)) return !(std::any_cast<const sjtu::int2048 &>(a) == sjtu::int2048(0));
  if (is_float(a)) return std::any_cast<double>(a) != 0.0;
  if (is_str(a)) return !std::any_cast<const std::string &>(a).empty();
  throw std::runtime_error("truth value of tuple or function is undefined");
}

std::string EvalVisitor::to_display(const std::any &a) {
  if (is_none(a)) return "None";
  if (is_bool(a)) return std::any_cast<bool>(a) ? "True" : "False";
  if (is_int(a)) {
    std::ostringstream oss;
    oss << std::any_cast<const sjtu::int2048 &>(a);
    return oss.str();
  }
  if (is_float(a)) return std::to_string(std::any_cast<double>(a));
  if (is_str(a)) return std::any_cast<const std::string &>(a);
  if (is_tuple(a)) return "tuple";
  return "<function>";
}

std::string EvalVisitor::type_name(const std::any &a) {
  if (is_none(a)) return "NoneType";
  if (is_bool(a)) return "bool";
  if (is_int(a)) return "int";
  if (is_float(a)) return "float";
  if (is_str(a)) return "str";
  if (is_tuple(a)) return "tuple";
  return "function";
}

static std::string unescape_range(const std::string &raw, size_t begin, size_t end) {
  std::string out;
  if (end > begin) out.reserve(end - begin);
  size_t i = begin;
  while (i < end) {
    if (raw[i] != '\\') { out += raw[i]; ++i; continue; }
    ++i;
    if (i >= end) break;
    switch (raw[i]) {
      case 'n': out += '\n'; break;
      case 't': out += '\t'; break;
      case 'r': out += '\r'; break;
      case 'a': out += '\a'; break;
      case 'b': out += '\b'; break;
      case 'f': out += '\f'; break;
      case 'v': out += '\v'; break;
      case '?': out += '?'; break;
      case '\\': out += '\\'; break;
      case '\'': out += '\''; break;
      case '"': out += '"'; break;
      case 'x': {
        int val = 0, cnt = 0;
        while (i + 1 < end && cnt < 2) {
          const char c = raw[i + 1];
          int d;
          if (c >= '0' && c <= '9') d = c - '0';
          else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
          else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
          else break;
          val = val * 16 + d;
          ++i;
          ++cnt;
        }
        out += static_cast<char>(val);
        break;
      }
      default:
        if (raw[i] >= '0' && raw[i] <= '7') {
          int val = raw[i] - '0', cnt = 1;
          while (cnt < 3 && i + 1 < end && raw[i + 1] >= '0' && raw[i + 1] <= '7') {
            val = val * 8 + (raw[++i] - '0');
            ++cnt;
          }
          out += static_cast<char>(val);
        } else {
          out += raw[i];
        }
        break;
    }
    ++i;
  }
  return out;
}

std::string EvalVisitor::unquote(const std::string &raw) {
  size_t lead = 1, trail = 1;
  if (raw.size() >= 6 && raw.compare(0, 3, "'''") == 0 && raw.compare(raw.size() - 3, 3, "'''") == 0) {
    lead = trail = 3;
  } else if (raw.size() >= 6 && raw.compare(0, 3, "\"\"\"") == 0 && raw.compare(raw.size() - 3, 3, "\"\"\"") == 0) {
    lead = trail = 3;
  }
  if (raw.size() < lead + trail) return raw;
  return unescape_range(raw, lead, raw.size() - trail);
}

std::any EvalVisitor::parse_number(const std::string &text) {
  if (text.find('.') != std::string::npos) return std::any(std::stod(text));
  return std::any(sjtu::int2048(text));
}

std::any EvalVisitor::binary_op(const std::string &op, const std::any &l, const std::any &r) {
  if (op == "+" && (is_str(l) || is_str(r))) {
    if (!is_str(l) || !is_str(r)) throw std::runtime_error("unsupported operand type(s) for +");
    return std::any(std::any_cast<const std::string &>(l) + std::any_cast<const std::string &>(r));
  }
  if (op == "*" && (is_str(l) || is_str(r))) {
    if (is_str(l) && (is_int(r) || is_bool(r)))
      return std::any(repeat(std::any_cast<const std::string &>(l), to_int(r)));
    if (is_str(r) && (is_int(l) || is_bool(l)))
      return std::any(repeat(std::any_cast<const std::string &>(r), to_int(l)));
    throw std::runtime_error("unsupported operand type(s) for *");
  }

  if (op == "/") return std::any(to_double(l) / to_double(r));

  const bool fp = is_float(l) || is_float(r);
  if (op == "+") return fp ? std::any(to_double(l) + to_double(r)) : std::any(to_int(l) + to_int(r));
  if (op == "-") return fp ? std::any(to_double(l) - to_double(r)) : std::any(to_int(l) - to_int(r));
  if (op == "*") return fp ? std::any(to_double(l) * to_double(r)) : std::any(to_int(l) * to_int(r));

  if (op == "//") {
    if (fp) return std::any(std::floor(to_double(l) / to_double(r)));
    return std::any(to_int(l) / to_int(r));
  }
  if (op == "%") {
    if (fp) {
      double a = to_double(l), b = to_double(r);
      double m = std::fmod(a, b);
      if (m == 0.0) {
        m = std::copysign(0.0, b);
      } else if ((m < 0.0) != (b < 0.0)) {
        m += b;
      }
      return std::any(m);
    }
    return std::any(to_int(l) % to_int(r));
  }

  throw std::runtime_error("unknown operator: " + op);
}

static sjtu::int2048 double_to_int2048(double d) {
  if (d == 0.0) return sjtu::int2048(0);
  char buf[512];
  std::snprintf(buf, sizeof(buf), "%.0f", d);
  return sjtu::int2048(std::string(buf));
}

bool EvalVisitor::compare(const std::string &op, const std::any &l, const std::any &r) {
  if (op == "==" || op == "!=") {
    bool eq = false;
    if (is_none(l) || is_none(r)) {
      eq = is_none(l) && is_none(r);
    } else if (is_str(l) && is_str(r)) {
      eq = std::any_cast<const std::string &>(l) == std::any_cast<const std::string &>(r);
    } else if (is_num(l) && is_num(r)) {
      // if (is_float(l) || is_float(r)) {
      //   const double d = is_float(l) ? to_double(l) : to_double(r);
      //   if (d < (1ll << 63) && d > -(1ll << 63)) {
      //     const sjtu::int2048 i = is_float(l) ? to_int(r) : to_int(l);
      //     if (d != std::floor(d)) eq = false;
      //     else eq = (i == sjtu::int2048(std::to_string(static_cast<long long>(d))));
      //   } else {
      //     eq = to_double(l) == to_double(r);
      //   }
      // }
      // else {
      //   eq = to_int(l) == to_int(r);
      // }
      if (is_float(l) && is_float(r)) {
        eq = std::any_cast<double>(l) == std::any_cast<double>(r);
      } else if (is_float(l) || is_float(r)) {
        const double d = is_float(l) ? std::any_cast<double>(l) : std::any_cast<double>(r);
        const sjtu::int2048 i = is_float(l) ? to_int(r) : to_int(l);
        if (d != std::floor(d)) {
          eq = false;
        } else {
          eq = (i == double_to_int2048(d));
        }
      } else {
        eq = to_int(l) == to_int(r);
      }
    }
    return op == "==" ? eq : !eq;
  }

  int c = 0;
  if (is_str(l) && is_str(r)) {
    const std::string &x = std::any_cast<const std::string &>(l);
    const std::string &y = std::any_cast<const std::string &>(r);
    c = (x < y) ? -1 : ((x > y) ? 1 : 0);
  } else if (is_float(l) && is_float(r)) {
    double x = to_double(l), y = to_double(r);
    c = (x < y) ? -1 : ((x > y) ? 1 : 0);
  } else if (is_float(l) || is_float(r)) {
    if (is_float(l)) {
      double x = to_double(l);
      if (x != std::floor(x)) {
        double y = to_double(r);
        c = (x < y) ? -1 : ((x > y) ? 1 : 0);
      } else {
        sjtu::int2048 xi = double_to_int2048(x);
        sjtu::int2048 yi = to_int(r);
        c = (xi < yi) ? -1 : ((xi > yi) ? 1 : 0);
      }
    } else {
      double y = to_double(r);
      if (y != std::floor(y)) {
        double x = to_double(l);
        c = (x < y) ? -1 : ((x > y) ? 1 : 0);
      } else {
        sjtu::int2048 xi = to_int(l);
        sjtu::int2048 yi = double_to_int2048(y);
        c = (xi < yi) ? -1 : ((xi > yi) ? 1 : 0);
      }
    }
  } else {
    sjtu::int2048 x = to_int(l), y = to_int(r);
    c = (x < y) ? -1 : ((y < x) ? 1 : 0);
  }
  if (op == "<") return c < 0;
  if (op == ">") return c > 0;
  if (op == "<=") return c <= 0;
  if (op == ">=") return c >= 0;

  throw std::runtime_error("unknown comparison: " + op);
}

std::any EvalVisitor::negate(const std::any &a) {
  if (is_float(a)) return std::any(-std::any_cast<double>(a));
  return std::any(-to_int(a));
}

std::string EvalVisitor::repeat(const std::string &s, sjtu::int2048 times) {
  std::string out;
  for (sjtu::int2048 i(0); i < times; i += sjtu::int2048(1)) out += s;
  return out;
}

bool EvalVisitor::is_builtin_name(const std::string &n) {
  return n == "print" || n == "int" || n == "float" || n == "str" || n == "bool";
}

std::any EvalVisitor::make_builtin(const std::string &n) {
  auto f = std::make_shared<Function>();
  f->is_builtin = true;
  f->name = n;
  return std::any(f);
}

std::any EvalVisitor::call(const std::any &callee, std::vector<CallArg> &args) {
  if (!is_func(callee)) throw std::runtime_error("object is not callable");
  auto fn = std::any_cast<std::shared_ptr<Function>>(callee);
  if (fn->is_builtin) {
    std::vector<std::any> vals;
    vals.reserve(args.size());
    for (auto &a : args) vals.push_back(a.value);
    return call_builtin(fn->name, vals);
  }

  // if (args.size() > fn->params.size()) throw std::runtime_error("too many arguments: " + fn->name);

  const size_t n = fn->params.size();
  std::vector<std::optional<std::any>> bound(n);
  size_t pos = 0;

  for (auto &arg : args) {
    if (arg.name.empty()) {
      if (pos >= n) throw std::runtime_error("too many arguments: " + fn->name);
      bound[pos++] = arg.value;
    } else {
      size_t idx = n;
      for (size_t i = 0; i < n; ++i) {
        if (fn->params[i] == arg.name) { idx = i; break; }
      } 
      if (idx == n) throw std::runtime_error("unexpected keyword argument: " + arg.name);
      if (bound[idx].has_value()) throw std::runtime_error("multiple values for argument: " + arg.name);
      bound[idx] = arg.value;
    }
  }

  for (size_t i = 0; i < n; ++i) {
    if (!bound[i].has_value()) {
      if (fn->defaults[i].has_value()) bound[i] = fn->defaults[i];
      else throw std::runtime_error("missing argument: " + fn->params[i]);
    }
  }

  scope.push();
  std::any ret = std::any(None{});
  try {
    for (size_t i = 0; i < fn->params.size(); ++i) {
      scope.bind_param(fn->params[i], *bound[i]);
      // if (i < args.size()) scope.bind_param(fn->params[i], args[i]);
      // else if (fn->defaults[i].has_value()) scope.bind_param(fn->params[i], *fn->defaults[i]);
      // else throw std::runtime_error("missing argument: " + fn->params[i]);
    }
    visit(fn->body);
  } catch (const ReturnSignal &r) {
    ret = r.value;
  } catch (...) {
    scope.pop();
    throw;
  }
  scope.pop();
  return ret;
}

std::any EvalVisitor::call_builtin(const std::string &name, std::vector<std::any> &args) {
  if (name == "print") {
    for (size_t i = 0; i < args.size(); ++i) {
      if (i) std::cout << ' ';
      std::cout << to_display(args[i]);
    }
    std::cout << '\n';
    return std::any(None{});
  }

  if (args.size() != 1) throw std::runtime_error(name + "() takes exactly one argument");

  if (name == "int") {
    if (is_bool(args[0])) return std::any(sjtu::int2048(std::any_cast<bool>(args[0]) ? 1 : 0));
    if (is_int(args[0])) return args[0];
    if (is_float(args[0]))
      return std::any(sjtu::int2048(static_cast<long long>(std::any_cast<double>(args[0]))));
    if (is_str(args[0])) return std::any(sjtu::int2048(std::any_cast<const std::string &>(args[0])));
  }

  if (name == "float") {
    if (is_str(args[0])) return std::any(std::stod(std::any_cast<const std::string &>(args[0])));
    return std::any(to_double(args[0]));
  }

  if (name == "str") return std::any(to_display(args[0]));
  if (name == "bool") return std::any(truthy(args[0]));
  throw std::runtime_error("unknown builtin: " + name);
}

std::any EvalVisitor::visitTest(Python3Parser::TestContext *ctx) {
  return visit(ctx->or_test());
}

std::any EvalVisitor::visitOr_test(Python3Parser::Or_testContext *ctx) {
  const auto kids = ctx->and_test();
  if (kids.size() == 1) return visit(kids[0]);
  for (auto *kid : kids)
    if (truthy(visit(kid))) return std::any(true);
  return std::any(false);
}

std::any EvalVisitor::visitAnd_test(Python3Parser::And_testContext *ctx) {
  const auto kids = ctx->not_test();
  if (kids.size() == 1) return visit(kids[0]);
  for (auto *kid : kids)
    if (!truthy(visit(kid))) return std::any(false);
  return std::any(true);
}

std::any EvalVisitor::visitNot_test(Python3Parser::Not_testContext *ctx) {
  if (auto *c = ctx->comparison()) return visit(c);
  return std::any(!truthy(visit(ctx->not_test())));
}

std::any EvalVisitor::visitComparison(Python3Parser::ComparisonContext *ctx) {
  const auto exprs = ctx->arith_expr();
  const auto ops = ctx->comp_op();

  std::any left = visit(exprs[0]);
  if (ops.empty()) return left;

  for (size_t i = 0; i < ops.size(); ++i) {
    std::any right = visit(exprs[i + 1]);
    if (!compare(ops[i]->getText(), left, right)) return std::any(false);
    left = std::move(right);
  }
  return std::any(true);
}

std::any EvalVisitor::visitArith_expr(Python3Parser::Arith_exprContext *ctx) {
  const auto terms = ctx->term();
  const auto ops = ctx->addorsub_op();

  std::any acc = visit(terms[0]);
  for (size_t i = 0; i < ops.size(); ++i) {
    acc = binary_op(ops[i]->getText(), acc, visit(terms[i + 1]));
  }
  return acc;
}

std::any EvalVisitor::visitTerm(Python3Parser::TermContext *ctx) {
  const auto factors = ctx->factor();
  const auto ops = ctx->muldivmod_op();

  std::any acc = visit(factors[0]);
  for (size_t i = 0; i < ops.size(); ++i) {
    acc = binary_op(ops[i]->getText(), acc, visit(factors[i + 1]));
  }
  return acc;
}

std::any EvalVisitor::visitFactor(Python3Parser::FactorContext *ctx) {
  if (auto *a = ctx->atom_expr()) return visit(a);
  std::any v = visit(ctx->factor());
  if (ctx->MINUS()) return negate(v);
  if (is_bool(v)) return std::any(to_int(v));
  return v;
}

std::any EvalVisitor::visitAtom_expr(Python3Parser::Atom_exprContext *ctx) {
  std::any callee = visit(ctx->atom());
  auto *tr = ctx->trailer();
  if (tr == nullptr) return callee;

  std::vector<CallArg> args;
  if (auto *arglist = tr->arglist()) {
    const auto arguments = arglist->argument();
    args.reserve(arguments.size());
    for (auto *arg : arguments) args.push_back(std::any_cast<CallArg>(visit(arg)));
  }
  return call(callee, args);
}

std::any EvalVisitor::visitAtom(Python3Parser::AtomContext *ctx) {
  if (auto *num = ctx->NUMBER()) return parse_number(num->getText());
  if (auto *name = ctx->NAME()) {
    const std::string n = name->getText();
    if (const std::any *v = scope.find(n)) return *v;
    if (is_builtin_name(n)) return make_builtin(n);
    throw std::runtime_error("name '" + n + "' is not defined");
  }
  if (ctx->TRUE()) return std::any(true);
  if (ctx->FALSE()) return std::any(false);
  if (ctx->NONE()) return std::any(None{});
  if (auto *t = ctx->test()) return visit(t);
  const auto strings = ctx->STRING();
  if (!strings.empty()) {
    std::string s;
    for (auto *piece : strings) s += unquote(piece->getText());
    return std::any(std::move(s));
  }
  if (auto *fs = ctx->format_string()) return visit(fs);
  throw std::runtime_error("unsupported atom: " + ctx->getText());
}

// 执行语句

std::any EvalVisitor::visitTestlist(Python3Parser::TestlistContext *ctx) {
  const auto tests = ctx->test();
  if (tests.size() == 1) return visit(tests[0]);
  std::vector<std::any> items;
  items.reserve(tests.size());
  for (auto *t : tests) items.push_back(visit(t));
  return std::any(std::move(items));
}

std::any EvalVisitor::visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) {
  const auto operands = ctx->testlist();
  const size_t n = operands.size();

  if (auto *aug = ctx->augassign()) {
    std::string op = aug->getText();
    op.pop_back();

    const auto targets = operands[0]->test();
    const bool tupleForm = !(targets.size() == 1 && operands[0]->COMMA().empty());

    if (!tupleForm) {
      const std::string name = targets[0]->getText();
      const std::any *old = scope.find(name);
      if (old == nullptr) throw std::runtime_error("undefined variable: " + name);
      scope.assign(name, binary_op(op, *old, visit(operands[1])));
      return {};
    }

    const auto rhsList = operands[1]->test();
    if (rhsList.size() != targets.size()) throw std::runtime_error("augassign unpack mismatch");

    std::vector<std::any> results;
    results.reserve(targets.size());
    for (size_t i = 0; i < targets.size(); ++i) {
      const std::string name = targets[i]->getText();
      const std::any *old = scope.find(name);
      if (old == nullptr) throw std::runtime_error("undefined variable: " + name);
      results.push_back(binary_op(op, *old, visit(rhsList[i])));
    }

    for (size_t i = 0; i < targets.size(); ++i) {
      scope.assign(targets[i]->getText(), results[i]);
    }
    return {};
  }

  if (!ctx->ASSIGN().empty()) {
    std::any rhs = visit(operands[n - 1]);
    for (size_t i = 0; i + 1 < n; ++i) {
      auto *target = operands[i];
      if (target->test().size() == 1 && target->COMMA().empty()) {
        scope.assign(target->getText(), rhs);
      } else {
        const auto names = target->test();
        const auto *tuple = std::any_cast<std::vector<std::any>>(&rhs);
        if (tuple == nullptr || tuple->size() != names.size())
          throw std::runtime_error("unpack mismatch");
        for (size_t k = 0; k < names.size(); ++k) scope.assign(names[k]->getText(), (*tuple)[k]);
      }
    }
    return {};
  }

  return visit(operands[0]);
}

std::any EvalVisitor::visitIf_stmt(Python3Parser::If_stmtContext *ctx) {
  const auto tests = ctx->test();
  const auto suites = ctx->suite();
  for (size_t i = 0; i < tests.size(); ++i) {
    if (truthy(visit(tests[i]))) return visit(suites[i]);
  }
  if (suites.size() > tests.size()) return visit(suites.back());
  return {};
}

std::any EvalVisitor::visitWhile_stmt(Python3Parser::While_stmtContext *ctx) {
  auto *cond = ctx->test();
  auto *body = ctx->suite();
  while (truthy(visit(cond))) {
    try {
      visit(body);
    } catch (const BreakSignal &) {
      break;
    } catch (const ContinueSignal &) {
      continue;
    }
  }
  return {};
}

std::any EvalVisitor::visitFuncdef(Python3Parser::FuncdefContext *ctx) {
  auto fn = std::make_shared<Function>();
  fn->name = ctx->NAME()->getText();

  if (auto *tal = ctx->parameters()->typedargslist()) {
    const auto names = tal->tfpdef();
    const auto defs = tal->test();
    const size_t n = names.size();
    const size_t d = defs.size();
    fn->params.reserve(n);
    fn->defaults.resize(n);
    for (size_t i = 0; i < n; ++i) {
      fn->params.push_back(names[i]->NAME()->getText());
      if (i + d >= n) fn->defaults[i] = visit(defs[i + d - n]);
    }
  }

  fn->body = ctx->suite();
  scope.assign(fn->name, std::any(fn));
  return {};
}

std::any EvalVisitor::visitArgument(Python3Parser::ArgumentContext *ctx) {
  const auto tests = ctx->test();
  CallArg arg;
  if (tests.size() == 1) {
    arg.value = visit(tests[0]);
  } else {
    arg.name = tests[0]->getText();
    arg.value = visit(tests[1]);
  }
  return std::any(arg);
}

std::any EvalVisitor::visitFormat_string(Python3Parser::Format_stringContext *ctx) {
  const auto lits = ctx->FORMAT_STRING_LITERAL();
  const auto braces = ctx->OPEN_BRACE();
  const auto exprs = ctx->testlist();

  std::string out;
  size_t i = 0, j = 0;
  while (i < lits.size() || j < exprs.size()) {
    bool takeLit;
    if (i >= lits.size()) takeLit = false;
    else if (j >= exprs.size()) takeLit = true;
    else takeLit = lits[i]->getSymbol()->getTokenIndex() < braces[j]->getSymbol()->getTokenIndex();

    if (takeLit) {
      const std::string piece = lits[i]->getText();
      const std::string unescaped = unescape_range(piece, 0, piece.size());
      for (size_t k = 0; k < unescaped.size(); ++k) {
        if (k + 1 < unescaped.size() && unescaped[k] == '{' && unescaped[k + 1] == '{') {
          out += '{';
          ++k;
        } else if (k + 1 < unescaped.size() && unescaped[k] == '}' && unescaped[k + 1] == '}') {
          out += '}';
          ++k;
        } else {
          out += unescaped[k];
        }
      }
      ++i;
    } else {
      out += to_display(visit(exprs[j]));
      ++j;
    }
  }
  return std::any(std::move(out));
}
