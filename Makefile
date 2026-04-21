CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

TARGET = Falconx-engine

SRCS = main.cpp \
       order_book.cpp \
       matching_engine.cpp \
       trading_system.cpp

OBJS = $(SRCS:.cpp=.o)

HEADERS = order_book.hpp \
          matching_engine.hpp \
          trading_system.hpp \
          logger.hpp

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

main.o: main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c main.cpp

order_book.o: order_book.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c order_book.cpp

matching_engine.o: matching_engine.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c matching_engine.cpp

trading_system.o: trading_system.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c trading_system.cpp

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(TARGET)

re: fclean all