/*
 * Stack.cpp
 * Implementation of the Stack class.
 */

#include "Stack.h"
#include <cstring> // for strcpy, strcmp

// ----- Constructor -----
Stack::Stack()
{
    topIndex = -1; // -1 means the stack is empty
}

// ----- Push -----
// Add a job ID to the top of the stack
void Stack::push(const char* jobId)
{
    if (isFull())
    {
        cout << "[Stack] Stack is full! Cannot push." << endl;
        return;
    }

    topIndex++;                            // move top up by 1
    strcpy(data[topIndex].jobId, jobId);   // copy the job ID in
}

// ----- Pop -----
// Remove and return the top item
StackItem Stack::pop()
{
    StackItem empty;
    strcpy(empty.jobId, "");

    if (isEmpty())
    {
        cout << "[Stack] Stack is empty! Cannot pop." << endl;
        return empty;
    }

    StackItem top = data[topIndex]; // save the top
    topIndex--;                     // move top down by 1
    return top;
}

// ----- Peek -----
// Return the top item without removing it
StackItem Stack::peek() const
{
    StackItem empty;
    strcpy(empty.jobId, "");

    if (isEmpty())
    {
        cout << "[Stack] Stack is empty! Cannot peek." << endl;
        return empty;
    }

    return data[topIndex];
}

// ----- isEmpty -----
bool Stack::isEmpty() const
{
    return topIndex == -1;
}

// ----- isFull -----
bool Stack::isFull() const
{
    return topIndex == STACK_MAX - 1;
}

// ----- size -----
int Stack::size() const
{
    return topIndex + 1;
}

// ----- print -----
// Print all items from top to bottom
void Stack::print() const
{
    if (isEmpty())
    {
        cout << "[Stack] (empty)" << endl;
        return;
    }

    cout << "[Stack] Top --> Bottom:" << endl;
    for (int i = topIndex; i >= 0; i--)
    {
        cout << "  [" << i << "] JobID = " << data[i].jobId << endl;
    }
}
