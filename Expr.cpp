//
// Expr.cpp
//
// Basic expression evaluator
//
// Andrew Willmott
//

#include "Expr.hpp"

#include <math.h>
#include <stdint.h> // for int limits
#include <float.h>  // for float limits

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <stdio.h>  // for ReportError example

using namespace HL;

namespace
{
    typedef double ExprReal;
    typedef int ExprInt;

    const ExprReal kPi = 3.14159265358979323846;

    inline ExprReal RadiansFromDegrees(ExprReal degs)
    { return degs * (kPi / 180); }

    inline ExprReal DegreesFromRadians(ExprReal rads)
    { return rads * (180 / kPi); }

    inline ExprReal round(ExprReal s)
    { return floor(s + ExprReal(0.5)); }

    struct EvalContext
    {
        const char* s;
        EvalError* error;

        void Error(const char* message, size_t range = 0);
    };

    void EvalContext::Error(const char* message, size_t range)
    {
        if (error && !error->mMessage) // add only if 'error' exists and we haven't already recorded something
        {
            error->mMessage = message;
            error->mBegin   = s;
            error->mEnd     = s + range;
        }
    }

    inline void DiscardWhiteSpace(EvalContext* context)
    {
        while (isspace(*context->s))
            context->s++;
    }

    inline bool IsIdentifier(char c)
    {
        return isalnum(c) || c == '_';
    }

    ExprReal EvalRealExpression(EvalContext* context);
}

ExprReal HL::EvalExpressionDouble(const char* s, EvalError* error)
{
    EvalContext context = { s, error };

    if (*s == 0)
        context.Error("Empty expression");

    ExprReal result = EvalRealExpression(&context);

    if (*context.s != 0)
        // we didn't get to the end of the string.
        context.Error("Garbage at end of expression", strlen(context.s));

    return result;
}

float HL::EvalExpressionFloat(const char* s, EvalError* error)
{
    EvalContext context = { s, error };

    if (*s == 0)
        context.Error("Empty expression");

    ExprReal result = EvalRealExpression(&context);

    if (result < -FLT_MAX || result > FLT_MAX)
        context.Error("Float out of range");

    if (*context.s != 0)
        // we didn't get to the end of the string.
        context.Error("Garbage at end of expression", strlen(context.s));

    return float(result);
}

int32_t HL::EvalExpressionInt32(const char* s, EvalError* error)
{
    EvalContext context = { s, error };

    if (*s == 0)
        context.Error("Empty expression");

    ExprReal result = EvalRealExpression(&context);

    if (result < INT32_MIN || result > INT32_MAX)
        context.Error("Signed integer out of range");

    if (*context.s != 0)
        // we didn't get to the end of the string.
        context.Error("Garbage at end of expression", strlen(context.s));

    return int32_t(result);
}

uint32_t HL::EvalExpressionUInt32(const char* s, EvalError* error)
{
    EvalContext context = { s, error };

    if (*s == 0)
        context.Error("Empty expression");

    ExprReal result = EvalRealExpression(&context);

    if (result < 0 || result > UINT32_MAX)
        context.Error("Unsigned integer out of range");

    if (*context.s != 0)
        // we didn't get to the end of the string.
        context.Error("Garbage at end of expression", strlen(context.s));

    return uint32_t(result);
}

bool HL::ReportError(const EvalError& error)
{
    if (!error)
        return false;

    if (error.mBegin < error.mEnd)
        fprintf(stderr, "%s: %.*s\n", error.mMessage, int(error.mEnd - error.mBegin), error.mBegin);
    else if (error.mBegin[0])
        fprintf(stderr, "%s: %s\n", error.mMessage, error.mBegin);
    else
        fprintf(stderr, "%s\n", error.mMessage);

    return true;
}

// Utilities

namespace
{
    void EvalChar(EvalContext* context, char c)
    {
        DiscardWhiteSpace(context);

        if (*context->s != c)
        {
            static char sErrorMessage[] = "Expected '?'";

            sErrorMessage[10] = c;
            context->Error(sErrorMessage, 1);
            return;
        }

        context->s++;
    }

    inline bool EvalToken(const char* s0, const char* s1, const char* d)
    {
        for ( ; s0 < s1; s0++, d++)
            if (*s0 != *d)
                return false;

        return (s0 == s1) && *d==0;
    }
}


// ----------------------------------------------------------------------------
// Numerical expression parser
//
// Expression   -> Term [+|- Term]*
// Term         -> Factor [*/% Factor]*
// Factor       -> SignedNumber [^ Factor]
// SignedNumber ->    + SignedNumber
//                  | - SignedNumber
//                  | Number
//
// Number       ->    Function ( Expression )
//                  | Function ( Expression, Expression )
//                  | {. | digit} PositiveConstant
// ----------------------------------------------------------------------------

namespace
{
    ExprReal EvalRealTerm             (EvalContext* context);
    ExprReal EvalRealFactor           (EvalContext* context);
    ExprReal EvalSignedRealNumber     (EvalContext* context);
    ExprReal EvalRealNumber           (EvalContext* context);
    ExprReal EvalRealPositiveConstant (EvalContext* context);

    ExprReal EvalRealParentheses(EvalContext* context)
    {
        ExprReal result;

        EvalChar(context, '(');
        result = EvalRealExpression(context);
        EvalChar(context, ')');

        return result;
    }

    void EvalRealParentheses2(EvalContext* context, ExprReal& arg1, ExprReal& arg2)
    {
        EvalChar(context, '(');
        arg1 = EvalRealExpression(context);
        EvalChar(context, ',');
        arg2 = EvalRealExpression(context);
        EvalChar(context, ')');
    }

    ExprReal EvalRealSquareBrackets(EvalContext* context)
    {
        EvalChar(context, '[');
        ExprReal result = EvalRealExpression(context);
        EvalChar(context, ']');

        return result;
    }

    ExprReal EvalRealExpression(EvalContext* context)
    {
        ExprReal result = EvalRealTerm(context);

        while (true)
        {
            DiscardWhiteSpace(context);

            switch (*context->s)
            {
            case '+':
                context->s++;
                result += EvalRealTerm(context);
                break;
            case '-':
                context->s++;
                result -= EvalRealTerm(context);
                break;
            default:
                return result;
            }
        }
    }

    ExprReal EvalRealTerm(EvalContext* context)
    {
        ExprReal result = EvalRealFactor(context);

        while (true)
        {
            DiscardWhiteSpace(context);

            switch (*context->s)
            {
            case '*':
            case 'x':
                context->s++;
                result *= EvalRealFactor(context);
                break;
            case '/':
                context->s++;
                result /= EvalRealFactor(context);
                break;
            case '%':
                {
                    context->s++;
                    ExprReal mod = EvalRealFactor(context);
                    result = result - floor(result / mod) * mod;
                }
                break;
            default:
                return result;
            }
        }
    }

    ExprReal EvalRealFactor(EvalContext* context)
    {
        ExprReal result = EvalSignedRealNumber(context);

        DiscardWhiteSpace(context);

        if (*context->s == '^')
        {
            context->s++;
            return pow(result, EvalRealFactor(context));    // right-associative
        }

        return result;
    }


    ExprReal EvalSignedRealNumber(EvalContext* context)
    {
        DiscardWhiteSpace(context);

        switch (*context->s)
        {
        case '-':
            context->s++;
            return -EvalSignedRealNumber(context);
        case '+':
            context->s++;
            return EvalSignedRealNumber(context);
        }

        return EvalRealNumber(context);
    }

    ExprReal EvalRealNumber(EvalContext* context)
    {
        DiscardWhiteSpace(context);

        if (isdigit(*context->s) || *context->s == '.')
            return EvalRealPositiveConstant(context);

        if (*context->s == '(')
            return EvalRealParentheses(context);

        if (*context->s == '[')
            return EvalRealSquareBrackets(context);

        if (isalpha(*context->s))
        {
            const char* s0 = context->s;
            const char* s1 = s0;

            while (IsIdentifier(*s1))
                s1++;

            context->s = s1;

            if (EvalToken(s0, s1, "pi"))       return kPi;
            if (EvalToken(s0, s1, "e"))        return exp(1.0);

            if (EvalToken(s0, s1, "sqrt"))     return sqrt(EvalRealParentheses(context));
            if (EvalToken(s0, s1, "exp"))      return exp (EvalRealParentheses(context));
            if (EvalToken(s0, s1, "log"))      return log (EvalRealParentheses(context));
            if (EvalToken(s0, s1, "erf"))      return erf (EvalRealParentheses(context));

            if (EvalToken(s0, s1, "abs"))      return fabs(EvalRealParentheses(context));
            if (EvalToken(s0, s1, "floor"))    return floor(EvalRealParentheses(context));
            if (EvalToken(s0, s1, "ceil"))     return ceil (EvalRealParentheses(context));
            if (EvalToken(s0, s1, "round"))    return round(EvalRealParentheses(context));

            if (EvalToken(s0, s1, "sin"))      return sin (EvalRealParentheses(context));
            if (EvalToken(s0, s1, "cos"))      return cos (EvalRealParentheses(context));
            if (EvalToken(s0, s1, "tan"))      return tan (EvalRealParentheses(context));

            if (EvalToken(s0, s1, "asin"))     return asin(EvalRealParentheses(context));
            if (EvalToken(s0, s1, "acos"))     return acos(EvalRealParentheses(context));
            if (EvalToken(s0, s1, "atan"))     return atan(EvalRealParentheses(context));

            if (EvalToken(s0, s1, "sind"))     return sin (RadiansFromDegrees(EvalRealParentheses(context)));
            if (EvalToken(s0, s1, "cosd"))     return cos (RadiansFromDegrees(EvalRealParentheses(context)));
            if (EvalToken(s0, s1, "tand"))     return tan (RadiansFromDegrees(EvalRealParentheses(context)));

            if (EvalToken(s0, s1, "dasin"))    return DegreesFromRadians(asin(EvalRealParentheses(context)));
            if (EvalToken(s0, s1, "dacos"))    return DegreesFromRadians(acos(EvalRealParentheses(context)));
            if (EvalToken(s0, s1, "datan"))    return DegreesFromRadians(atan(EvalRealParentheses(context)));

            if (EvalToken(s0, s1, "sqr"))
            {
                ExprReal x = EvalRealParentheses(context);
                return x * x;
            }

            if (EvalToken(s0, s1, "pow"))
            {
                ExprReal x, y;
                EvalRealParentheses2(context, x, y);
                return pow(x, y);
            }

            if (EvalToken(s0, s1, "atan2"))
            {
                ExprReal x, y;
                EvalRealParentheses2(context, x, y);
                return atan2(x, y);
            }

            if (EvalToken(s0, s1, "datan2"))
            {
                ExprReal x, y;
                EvalRealParentheses2(context, x, y);
                return DegreesFromRadians(atan2(x, y));
            }

            context->s = s0;    // roll back
            context->Error("Unknown function", s1 - s0);
        }
        else
            context->Error("Expecting a numeric expression");

        return 0.0;
    }

    ExprReal EvalRealPositiveConstant(EvalContext* context)
    {
        ExprReal result;
        char* endS;

        if (context->s[0] == '0' && context->s[1] == 'x') // have to handle hex numbers differently.
        {
            unsigned long resultx = strtoul(context->s, &endS, 0);
            result = resultx;
        }
        else
            result = strtod(context->s, &endS);

        context->s = endS;

        return result;
    }
}
