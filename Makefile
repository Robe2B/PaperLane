CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CORE = src/kit.cpp src/store.cpp src/storage.cpp
HEADERS = src/store.hpp src/console.hpp

paperlane: main.cpp src/console.cpp $(CORE) $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp src/console.cpp $(CORE) -o $@

.PHONY: run demo test clean
demo: paperlane
	./paperlane --demo

run: paperlane
	./paperlane

store_tests: tests/store_tests.cpp $(CORE) src/store.hpp
	$(CXX) $(CXXFLAGS) -UNDEBUG -Isrc tests/store_tests.cpp $(CORE) -o $@

test: paperlane store_tests
	sh tests/run.sh "$(CURDIR)"

clean:
	rm -f paperlane store_tests
