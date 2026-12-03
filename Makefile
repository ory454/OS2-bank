CXX      = g++
CXXFLAGS = -std=c++11 -g -Wall -Werror -pedantic-errors -DNDEBUG -pthread
OBJS     = main.o Bank.o Account.o Logger.o

bank: $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o bank

main.o: main.cpp Bank.h Account.h Logger.h RWLock.h
	$(CXX) $(CXXFLAGS) -c main.cpp

Bank.o: Bank.cpp Bank.h Account.h Logger.h RWLock.h
	$(CXX) $(CXXFLAGS) -c Bank.cpp

Account.o: Account.cpp Account.h RWLock.h
	$(CXX) $(CXXFLAGS) -c Account.cpp

Logger.o: Logger.cpp Logger.h
	$(CXX) $(CXXFLAGS) -c Logger.cpp

clean:
	rm -f *.o bank

.PHONY: clean
