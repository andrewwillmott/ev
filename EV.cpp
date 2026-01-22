//
// EV.cpp
//
// Command-line access to expression evaluator
//
// Andrew Willmott
//

#define _CRT_SECURE_NO_WARNINGS

#include "Expr.hpp"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace HL;

namespace
{
    char* join(const char* s1, const char* s2)
    {
        size_t ls1 = strlen(s1);
        size_t ls2 = strlen(s2);
        char* result = (char*) malloc(ls1 + ls2 + 2);
        strcpy(result, s1);
        result[ls1] = ' ';
        strcpy(result + ls1 + 1, s2);
        return result;
    }
}

int main(int argc, const char* argv[])
{
    const char* command = argv[0];
    argc--;
    argv++;

    bool showHex = false;
    bool showInt = false;
    bool showUInt = false;
    int precision = 17;

    while (argc > 0 && argv[0][0] == '-' && isalpha(argv[0][1]))
    {
        const char* option = argv[0] + 1;

        argc--;
        argv++;

        switch (option[0])
        {
        case 'x':
            showHex = true;
            break;
        case 'i':
            showInt = true;
            break;
        case 'u':
            showUInt = true;
            break;
        case 'p':
            if (argc > 0)
            {
                precision = atoi(argv[0]);
                argc--;
                argv++;
            }
            break;
        default:
            printf("unknown option: %s\n", option);
            return -1;
        }
    }

    if (argc < 1)
    {
        printf
        (
            "%s [options] <expression>\n"
            "  Evaluates the given expression.\n"
            "\n"
            "Options:\n"
            "    -i     Show result as a 32-bit integer\n"
            "    -u     Show result as an unsigned 32-bit integer\n"
            "    -x     Show result as hex\n"
            "    -p <n> Set output precision\n"
            "\n"
            "Examples:\n"
            "    ev \"1 + 2 + 3 * 4 / sin(5.678)\"  # quotes to avoid shell interpretation of * ()\n"
            "    ev -x 3735928559\n"
            "    ev -p 3 1/3\n"
            "\n"
            "Operators:\n"
            "    + - * / %% ^\n"
            "\n"
            "Constants:\n"
            "    pi\n"
            "    e\n"
            "\n"
            "Functions:\n"
            "    sqrt(x)\n"
            "    sqr(x)\n"
            "    exp(x)\n"
            "    pow(y, x)\n"
            "    log(x)\n"
            "    erf(x)\n"
            "\n"
            "    abs(x)\n"
            "    floor(x)\n"
            "    ceil(x)\n"
            "    round(x)\n"
            "\n"
            "    sin(radians)\n"
            "    cos(radians)\n"
            "    tan(radians)\n"
            "\n"
            "    asin(x)\n"
            "    acos(x)\n"
            "    atan(x)\n"
            "    atan2(y, x)\n"
            "\n"
            "    sind(degrees)\n"
            "    cosd(degrees)\n"
            "    tand(degrees)\n"
            "\n"
            "    dasin(x)\n"
            "    dacos(x)\n"
            "    datan(x)\n"
            "    datan2(y, x)\n"
            "\n",
            command
        );

        return -1;
    }

    EvalError error;
    const char* expr = argv[0];

    while (argc > 1)
    {
        expr = join(expr, argv[1]);
        argv++;
        argc--;
    }

    if (showInt)
    {
        int32_t x = EvalExpressionInt32(expr, &error);

        if (!error)
            printf("%d\n", x);
    }
    else if (showUInt)
    {
        uint32_t x = EvalExpressionUInt32(expr, &error);

        if (!error)
            printf("%u\n", x);
    }
    if (showHex)
    {
        uint32_t x = EvalExpressionUInt32(expr, &error);

        if (!error)
            printf("0x%08X\n", x);
    }
    else
    {
        double x = EvalExpressionDouble(expr, &error);

        if (!error)
            printf("%0.*g\n", precision, x);
    }

    if (error)
    {
        ReportError(error);
        return -1;
    }

    return 0;
}
