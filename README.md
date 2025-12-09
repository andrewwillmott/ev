ev
==

Simple command-line expression parser.

To build:

    make

Or, add `Expr.cpp`, `Expr.hpp`, `EV.cpp` to your favourite IDE.

To run:

    ev [options] <expression>
      Evaluates the given expression.

    Options:
        -i     Show result as a 32-bit integer
        -u     Show result as an unsigned 32-bit integer
        -x     Show result as hex
        -p <n> Set output precision

    Examples:
        ev "1 + 2 + 3 * 4 / sin(5.678)"  # quotes to avoid shell interpretation of * ()
        ev -x 3735928559
        ev -p 3 1/3

    Operators:
        + - * / % ^

    Constants:
        pi
        e

    Functions:
        sqrt(x)
        sqr(x)
        exp(x)
        pow(y, x)
        log(x)
        erf(x)

        abs(x)
        floor(x)
        ceil(x)
        round(x)

        sin(radians)
        cos(radians)
        tan(radians)

        asin(x)
        acos(x)
        atan(x)
        atan2(y, x)

        sind(degrees)
        cosd(degrees)
        tand(degrees)

        dasin(x)
        dacos(x)
        datan(x)
        datan2(y, x)