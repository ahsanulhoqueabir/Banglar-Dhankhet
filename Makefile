# Banglar Dhankhet - build file (Linux / MSYS2)
#   make        build
#   make run    build and run
#   make clean  remove the binary and screenshots

CXX      ?= g++
CXXFLAGS ?= -O2 -std=c++11 -Wall -Wextra
TARGET   := dhankhet

ifeq ($(OS),Windows_NT)
    TARGET := dhankhet.exe
    LIBS   := -lfreeglut -lglu32 -lopengl32
else
    LIBS   := -lglut -lGLU -lGL
endif

$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET) $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) dhankhet_*.bmp

.PHONY: run clean
