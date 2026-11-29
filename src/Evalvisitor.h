#pragma once
#ifndef PYTHON_INTERPRETER_EVALVISITOR_H
#define PYTHON_INTERPRETER_EVALVISITOR_H

#include <any>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

#include "int2048.h"
#include "Python3ParserBaseVisitor.h"

struct None {};

struct Function {
  bool is_builtin = false;
  std::string name;
  std::vector<std::string> params;
  std::vector<std::optional<std::any>> defaults;
  Python3Parser::SuiteContext *body = nullptr;
};

struct CallArg {
  std::string name;
  std::any value;
};

struct ReturnSignal { std::any value; };
struct BreakSignal {};
struct ContinueSignal {};

struct Scope {
  std::unordered_map<std::string, std::any> globals;
  std::vector<std::unordered_map<std::string, std::any>> frames;

  const std::any *find(const std::string &name) const {
    if (!frames.empty()) {
      auto it = frames.back().find(name);
      if (it != frames.back().end()) return &it->second;
    }
    auto g = globals.find(name);
    return g != globals.end() ? &g->second : nullptr;
  }

  void bind_param(const std::string &name, const std::any &v) {
    frames.back()[name] = v;
  }

  void assign(const std::string &name, const std::any &v) {
    if (!frames.empty()) {
      auto &top = frames.back();
      if (auto it = top.find(name); it != top.end()) {
        it->second = v;
        return;
      }
      if (auto g = globals.find(name); g != globals.end()) {
        g->second = v;
        return;
      }
      top.emplace(name, v);
      return;
    }
    globals[name] = v;
  }

  void push() { frames.emplace_back(); }
  void pop() { if (!frames.empty()) frames.pop_back(); }
};

class EvalVisitor : public Python3ParserBaseVisitor {
public:
  virtual std::any visitFile_input(Python3Parser::File_inputContext *ctx) override;

  virtual std::any visitStmt(Python3Parser::StmtContext *ctx) override;

  virtual std::any visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) override;

  virtual std::any visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) override;

  virtual std::any visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) override;

  virtual std::any visitSuite(Python3Parser::SuiteContext *ctx) override;

  virtual std::any visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) override;

  virtual std::any visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) override;

  virtual std::any visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) override;

  virtual std::any visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) override;

  virtual std::any visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) override;

  virtual std::any visitIf_stmt(Python3Parser::If_stmtContext *ctx) override;

  virtual std::any visitWhile_stmt(Python3Parser::While_stmtContext *ctx) override;

  virtual std::any visitTest(Python3Parser::TestContext *ctx) override;

  virtual std::any visitOr_test(Python3Parser::Or_testContext *ctx) override;

  virtual std::any visitAnd_test(Python3Parser::And_testContext *ctx) override;

  virtual std::any visitNot_test(Python3Parser::Not_testContext *ctx) override;

  virtual std::any visitComparison(Python3Parser::ComparisonContext *ctx) override;

  virtual std::any visitArith_expr(Python3Parser::Arith_exprContext *ctx) override;

  virtual std::any visitTerm(Python3Parser::TermContext *ctx) override;

  virtual std::any visitFactor(Python3Parser::FactorContext *ctx) override;

  virtual std::any visitAtom_expr(Python3Parser::Atom_exprContext *ctx) override;

  virtual std::any visitAtom(Python3Parser::AtomContext *ctx) override;

  virtual std::any visitFormat_string(Python3Parser::Format_stringContext *ctx) override;

  virtual std::any visitTestlist(Python3Parser::TestlistContext *ctx) override;

  virtual std::any visitFuncdef(Python3Parser::FuncdefContext *ctx) override;

  virtual std::any visitArgument(Python3Parser::ArgumentContext *ctx) override;

  virtual std::any visitAugassign(Python3Parser::AugassignContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParameters(Python3Parser::ParametersContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypedargslist(Python3Parser::TypedargslistContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTfpdef(Python3Parser::TfpdefContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitComp_op(Python3Parser::Comp_opContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAddorsub_op(Python3Parser::Addorsub_opContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitMuldivmod_op(Python3Parser::Muldivmod_opContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTrailer(Python3Parser::TrailerContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArglist(Python3Parser::ArglistContext *ctx) override {
    return visitChildren(ctx);
  }

private:
  Scope scope;

  static bool is_int(const std::any &a);
  static bool is_float(const std::any &a);
  static bool is_bool(const std::any &a);
  static bool is_str(const std::any &a);
  static bool is_none(const std::any &a);
  static bool is_tuple(const std::any &a);
  static bool is_func(const std::any &a);
  static bool is_num(const std::any &a);

  static sjtu::int2048 to_int(const std::any &a);
  static double to_double(const std::any &a);
  static double int_to_double(const sjtu::int2048 &a);
  static bool truthy(const std::any &a);
  static std::string to_display(const std::any &a);
  static std::string type_name(const std::any &a);

  static std::string repeat(const std::string &s, sjtu::int2048 times);
  static std::any binary_op(const std::string &op, const std::any &l, const std::any &r);
  static bool compare(const std::string &op, const std::any &l, const std::any &r);
  static std::any negate(const std::any &a);

  static bool is_builtin_name(const std::string &n);
  static std::any make_builtin(const std::string &n);
  std::any call(const std::any &callee, std::vector<CallArg> &args);
  std::any call_builtin(const std::string &name, std::vector<std::any> &args);

  static std::string unquote(const std::string &raw);
  static std::any parse_number(const std::string &text);
};

#endif//PYTHON_INTERPRETER_EVALVISITOR_H
