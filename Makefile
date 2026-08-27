CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2

NAME := Falconx-engine

SRCS := main.cpp \
        order_book.cpp \
        matching_engine.cpp \
        trading_system.cpp \
		account.cpp

OBJS := $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re