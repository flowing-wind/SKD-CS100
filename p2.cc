#ifndef EXPR_TYPE_CHECK_HPP
#define EXPR_TYPE_CHECK_HPP

#include "expr.hpp"

class TypeCheckVisitor : public ExprNodeVisitor
{
    static bool isNumeric(ExprType type)
    {
        return type == ExprType::Integer || type == ExprType::Float;
    }
    static bool isValue(ExprType type)
    {
        return isNumeric(type) || type == ExprType::Boolean;
    }
    static ExprType commonNumericType(ExprType left, ExprType right)
    {
        if (!isNumeric(left) || !isNumeric(right))
            return ExprType::ErrorType;
        return left == ExprType::Float || right == ExprType::Float
                   ? ExprType::Float
                   : ExprType::Integer;
    }

    void visitOperands(BinaryOperator &node)
    {
        node.getLHS().accept(*this);
        node.getRHS().accept(*this);
    }

public:
    void visit(Variable &) override {}
    void visit(IntegerConstant &) override {}
    void visit(FloatConstant &) override {}
    void visit(BooleanConstant &) override {}

    void visit(UnaryArithOp &node) override
    {
        node.getOperand().accept(*this);
        const auto type = node.getOperand().getType();
        node.setType(isNumeric(type) ? type : ExprType::ErrorType);
    }

    void visit(LogicalNotOp &node) override
    {
        node.getOperand().accept(*this);
        node.setType(node.getOperand().getType() == ExprType::Boolean
                         ? ExprType::Boolean
                         : ExprType::ErrorType);
    }

    void visit(BinaryArithOp &node) override
    {
        visitOperands(node);
        node.setType(commonNumericType(node.getLHS().getType(),
                                       node.getRHS().getType()));
    }

    void visit(EqualityOp &node) override
    {
        visitOperands(node);
        const auto left = node.getLHS().getType();
        const auto right = node.getRHS().getType();
        const bool valid = (left == right && isValue(left)) ||
                           (isNumeric(left) && isNumeric(right));
        node.setType(valid ? ExprType::Boolean : ExprType::ErrorType);
    }

    void visit(RelationalOp &node) override
    {
        visitOperands(node);
        const bool valid = isNumeric(node.getLHS().getType()) &&
                           isNumeric(node.getRHS().getType());
        node.setType(valid ? ExprType::Boolean : ExprType::ErrorType);
    }

    void visit(BinaryLogicalOp &node) override
    {
        visitOperands(node);
        const bool valid = node.getLHS().getType() == ExprType::Boolean &&
                           node.getRHS().getType() == ExprType::Boolean;
        node.setType(valid ? ExprType::Boolean : ExprType::ErrorType);
    }

    void visit(ConditionalOp &node) override
    {
        node.getCondition().accept(*this);
        node.getExprTrue().accept(*this);
        node.getExprFalse().accept(*this);

        const auto condition = node.getCondition().getType();
        const auto trueType = node.getExprTrue().getType();
        const auto falseType = node.getExprFalse().getType();

        if (condition != ExprType::Boolean)
        {
            node.setType(ExprType::ErrorType);
        }
        else if (trueType == falseType && isValue(trueType))
        {
            node.setType(trueType);
        }
        else
        {
            node.setType(commonNumericType(trueType, falseType));
        }
    }
};

/// @brief Performs type checking on the expression @c expr, including all of
/// its subexpressions.
/// @param expr The expression, which is the root of the AST.
void typeCheck(Expr &expr)
{
    TypeCheckVisitor visitor;
    expr.accept(visitor);
}

#endif // EXPR_TYPE_CHECK_HPP
