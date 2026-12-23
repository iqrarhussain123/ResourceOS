/*
 * Stack.h
 * A simple stack using a fixed-size array.
 * Used for: undo/rollback of job additions.
 *
 * Push = add to top
 * Pop  = remove from top
 * Peek = look at top without removing
 */

#ifndef STACK_H
#define STACK_H

#include <iostream>
using namespace std;

// Maximum number of items in the stack
#define STACK_MAX 100

// What we store in the undo stack: a job ID (string)
// We store job IDs as fixed-length char arrays (no std::string)
#define ID_LEN 32

struct StackItem
{
    char jobId[ID_LEN]; // the job ID we can undo
};

class Stack
{
private:
    StackItem data[STACK_MAX]; // array holds our items
    int topIndex;              // index of the top item (-1 means empty)

public:
    // Constructor: set top to -1 (empty)
    Stack();

    // Add an item to the top
    void push(const char* jobId);

    // Remove and return the top item
    StackItem pop();

    // Look at the top item without removing it
    StackItem peek() const;

    // Is the stack empty?
    bool isEmpty() const;

    // Is the stack full?
    bool isFull() const;

    // How many items are in the stack?
    int size() const;

    // Print all items (for debugging)
    void print() const;
};

#endif
