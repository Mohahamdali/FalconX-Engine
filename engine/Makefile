CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2

NAME := Falconx-engine
TEST := engine-tests

LIB_SRCS := order_book.cpp \
            matching_engine.cpp \
            trading_system.cpp \
            account.cpp
SRCS := main.cpp $(LIB_SRCS)
OBJS := $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

-include $(OBJS:.o=.d)

test:
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all \
		tests/engine_test.cpp $(LIB_SRCS) -o $(TEST)
	./$(TEST)

clean:
	rm -f $(OBJS) $(OBJS:.o=.d)

fclean: clean
	rm -f $(NAME) $(TEST)

re: fclean all

.PHONY: all test clean fclean re
