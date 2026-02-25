CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

OBJS = main.o lexer.o parser.o interpreter.o backend.o

reversible : $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

clean:
	rm -f $(OBJS) reversible
