vectorcore: main.cpp index.hpp
	$(CXX) -std=c++20 -pthread -O3 -Wall -Wextra main.cpp -o vectorcore
.PHONY: test benchmark
test: vectorcore
	./vectorcore test
benchmark: vectorcore
	./vectorcore
