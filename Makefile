CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
SRC      = code/main.cpp code/parser.cpp code/string_utils.cpp code/realize_json.cpp
TARGET   = fortran2json

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) examples/test.f90 > examples/test.json
	./$(TARGET) examples/another.f90 > examples/another.json
	./$(TARGET) examples/test_io.f90 > examples/test_io.json
	./$(TARGET) examples/test_math.f90 > examples/test_math.json
	./$(TARGET) examples/test_struct.f90 > examples/test_struct.json

clean:
	rm -f $(TARGET) examples/*.json

.PHONY: all run clean