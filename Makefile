CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
SRC      = code/main.cpp code/parser.cpp code/string_utils.cpp code/realize_json.cpp
TARGET   = fortran2json

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) examples/test.f90 > examples/out.json
	./$(TARGET) examples/another.f90 > examples/out2.json

clean:
	rm -f $(TARGET) examples/out.json examples/out2.json

.PHONY: all run clean
