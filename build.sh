#!/bin/bash
# ============================================================
#  build.sh  --  one-line build script for ResourceOS
#  Usage:  bash build.sh
# ============================================================

cd "$(dirname "$0")"

g++ -g -Wall -std=c++17 -o ResourceOS \
    src/main.cpp \
    src/Stack.cpp \
    src/DoublyLinkedList.cpp \
    src/Graph.cpp \
    src/MinHeap.cpp \
    src/BST.cpp \
    src/TopologicalSort.cpp \
    src/Scheduler.cpp \
    src/FileHandler.cpp \
    src/GUI.cpp \
    -lsfml-graphics -lsfml-window -lsfml-system

if [ $? -eq 0 ]; then
    echo ""
    echo "  Build OK -> run with:  ./ResourceOS"
    echo ""
fi
