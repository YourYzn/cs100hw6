#ifndef EXPR_TYPE_CHECK_HPP
#define EXPR_TYPE_CHECK_HPP

#include "expr.hpp"

class TypeCheckVisitor;

/// @brief Performs type checking on the expression @c expr, including all of
/// its subexpressions.
/// @param expr The expression, which is the root of the AST.
inline void typeCheck(Expr &expr);

class TypeCheckVisitor : public ExprNodeVisitor {
  static bool isNumeric(ExprType t) {
    return t == ExprType::Integer || t == ExprType::Float;
  }

  static bool isError(ExprType t) {
    return t == ExprType::ErrorType || t == ExprType::Unevaluated;
  }

  // 两个数值类型的公共类型：都是 Integer 才是 Integer，否则 Float
  static ExprType joinNumeric(ExprType a, ExprType b) {
    return (a == ExprType::Integer && b == ExprType::Integer)
               ? ExprType::Integer
               : ExprType::Float;
  }

  static ExprType checkArith(ExprType a, ExprType b) {
    if (isError(a) || isError(b) || !isNumeric(a) || !isNumeric(b))
      return ExprType::ErrorType;
    return joinNumeric(a, b);
  }

  static ExprType checkCompare(ExprType a, ExprType b) {
    if (isError(a) || isError(b) || !isNumeric(a) || !isNumeric(b))
      return ExprType::ErrorType;
    return ExprType::Boolean;
  }

public:
  void visit(Variable &) override {}

  void visit(IntegerConstant &c) override { c.setType(ExprType::Integer); }

  void visit(FloatConstant &c) override { c.setType(ExprType::Float); }

  void visit(BooleanConstant &c) override { c.setType(ExprType::Boolean); }

  void visit(UnaryArithOp &op) override {
    op.getOperand().accept(*this);
    const ExprType t = op.getOperand().getType();
    if (isError(t) || !isNumeric(t))
      op.setType(ExprType::ErrorType);
    else
      op.setType(t);
  }

  void visit(LogicalNotOp &op) override {
    op.getOperand().accept(*this);
    op.setType(op.getOperand().getType() == ExprType::Boolean
                   ? ExprType::Boolean
                   : ExprType::ErrorType);
  }

  void visit(BinaryArithOp &op) override {
    op.getLHS().accept(*this);
    op.getRHS().accept(*this);
    op.setType(checkArith(op.getLHS().getType(), op.getRHS().getType()));
  }

  void visit(RelationalOp &op) override {
    op.getLHS().accept(*this);
    op.getRHS().accept(*this);
    op.setType(checkCompare(op.getLHS().getType(), op.getRHS().getType()));
  }

  void visit(EqualityOp &op) override {
    op.getLHS().accept(*this);
    op.getRHS().accept(*this);
    const ExprType l = op.getLHS().getType();
    const ExprType r = op.getRHS().getType();

    if (isError(l) || isError(r)) {
      op.setType(ExprType::ErrorType);
    } else if (l == r) {
      op.setType(ExprType::Boolean);
    } else if (isNumeric(l) && isNumeric(r)) {
      op.setType(ExprType::Boolean);
    } else {
      op.setType(ExprType::ErrorType);
    }
  }

  void visit(BinaryLogicalOp &op) override {
    op.getLHS().accept(*this);
    op.getRHS().accept(*this);
    const ExprType l = op.getLHS().getType();
    const ExprType r = op.getRHS().getType();
    op.setType((l == ExprType::Boolean && r == ExprType::Boolean)
                   ? ExprType::Boolean
                   : ExprType::ErrorType);
  }

  void visit(ConditionalOp &op) override {
    op.getCondition().accept(*this);
    op.getExprTrue().accept(*this);
    op.getExprFalse().accept(*this);

    const ExprType cond = op.getCondition().getType();
    const ExprType t = op.getExprTrue().getType();
    const ExprType f = op.getExprFalse().getType();

    if (isError(cond) || cond != ExprType::Boolean || isError(t) || isError(f)) {
      op.setType(ExprType::ErrorType);
    } else if (t == f) {
      op.setType(t);
    } else if (isNumeric(t) && isNumeric(f)) {
      op.setType(joinNumeric(t, f));
    } else {
      op.setType(ExprType::ErrorType);
    }
  }
};

inline void typeCheck(Expr &expr) {
  TypeCheckVisitor visitor;
  expr.accept(visitor);
}

#endif // EXPR_TYPE_CHECK_HPP
