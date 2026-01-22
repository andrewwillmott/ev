ifeq ($(origin CXX), default) # gmake defaults this to g++ instead of c++
	CXX = c++
endif
CXXFLAGS ?= --std=c++11 -Wall
OPTS ?= -O2

EXPR_INCLUDES=Expr.hpp Makefile
EXPR_SOURCES=Expr.cpp

ev: $(EXPR_INCLUDES) $(EXPR_SOURCES) EV.cpp
	$(CXX) $(CXXFLAGS) $(OPTS) -o $@ $(EXPR_SOURCES) EV.cpp

clean:
	$(RM) ev
