CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2

NAME := Falconx-engine
SERVER := engine-server
TESTS := engine-tests journal-tests server-tests
GRPC_LIBS = $$(pkg-config --cflags --libs grpc++ protobuf)

LIB_SRCS := order_book.cpp \
            matching_engine.cpp \
            trading_system.cpp \
            account.cpp \
            journal.cpp
SRCS := main.cpp $(LIB_SRCS)
OBJS := $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

-include $(OBJS:.o=.d)

generated/engine.pb.cc: ../proto/engine.proto
	mkdir -p generated
	protoc -I../proto --cpp_out=generated --grpc_out=generated \
		--plugin=protoc-gen-grpc=$$(which grpc_cpp_plugin) engine.proto

$(SERVER): server.cpp engine_server.cpp generated/engine.pb.cc $(LIB_SRCS) $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) -Igenerated server.cpp engine_server.cpp generated/*.cc $(LIB_SRCS) \
		$(GRPC_LIBS) -o $@

server-tests: tests/server_test.cpp tests/check.hpp engine_server.cpp generated/engine.pb.cc $(LIB_SRCS) $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all -Igenerated \
		$< engine_server.cpp generated/*.cc $(LIB_SRCS) $(GRPC_LIBS) -o $@

%-tests: tests/%_test.cpp tests/check.hpp $(LIB_SRCS) $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all \
		$< $(LIB_SRCS) -o $@

test: $(TESTS)
	./engine-tests
	./journal-tests
	./server-tests

clean:
	rm -f $(OBJS) $(OBJS:.o=.d)

fclean: clean
	rm -f $(NAME) $(SERVER) $(TESTS)
	rm -rf generated

re: fclean all

.PHONY: all test clean fclean re
