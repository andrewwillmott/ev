CXXFLAGS = --std=c++11 -Wall -O2

EXPR_INCLUDES=Expr.hpp Makefile
EXPR_SOURCES=Expr.cpp

ev: $(EXPR_INCLUDES) $(EXPR_SOURCES) EV.cpp
	$(CXX) $(CXXFLAGS) -o $@ $(EXPR_SOURCES) EV.cpp

clean:
	$(RM) ev
