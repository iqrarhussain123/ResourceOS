# ============================================================
#  Makefile for ResourceOS
#  Usage:
#    make        -> compiles everything
#    make run    -> compiles then runs
#    make clean  -> deletes the binary
# ============================================================

# The output binary name
TARGET = ResourceOS

# All source files
SRCS = src/main.cpp \
       src/Stack.cpp \
       src/DoublyLinkedList.cpp \
       src/Graph.cpp \
       src/MinHeap.cpp \
       src/BST.cpp \
       src/TopologicalSort.cpp \
       src/Scheduler.cpp \
       src/FileHandler.cpp \
       src/GUI.cpp

# Compiler and flags
CXX    = g++
FLAGS  = -g -Wall -std=c++17
LIBS   = -lsfml-graphics -lsfml-window -lsfml-system

# Default target: just build
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(FLAGS) -o $(TARGET) $(SRCS) $(LIBS)
	@echo ""
	@echo "  Build OK -> ./$(TARGET)"
	@echo ""

# Build then run
run: $(TARGET)
	./$(TARGET)

# Delete the binary
clean:
	rm -f $(TARGET)
	@echo "Cleaned."
