/*
 * MinHeap.h
 * A Min-Heap used as a Priority Queue.
 *
 * The job with the LOWEST priority number comes out FIRST.
 * (Priority 1 = most urgent; Priority 10 = least urgent)
 *
 * How a heap works:
 *   - It's a complete binary tree stored in an array.
 *   - Parent of node at index i  = (i - 1) / 2
 *   - Left child of node at i   = 2*i + 1
 *   - Right child of node at i  = 2*i + 2
 *   - In a MIN-heap: parent is always SMALLER than its children.
 */

#ifndef MINHEAP_H
#define MINHEAP_H

#include <iostream>
using namespace std;

#define HEAP_MAX 50
#define ID_LEN   32
#define NAME_LEN 64

// What we store in the heap: a job waiting to be scheduled
struct HeapItem
{
    char jobId[ID_LEN];
    char jobName[NAME_LEN];
    int  priority;    // lower number = higher priority
    int  cpuNeeded;
    int  ramNeeded;
    int  gpuNeeded;
};

class MinHeap
{
private:
    HeapItem data[HEAP_MAX]; // the array storing heap items
    int      heapSize;       // how many items are in the heap

    // Move a node UP the heap until the heap property is satisfied
    void heapifyUp(int index);

    // Move a node DOWN the heap until the heap property is satisfied
    void heapifyDown(int index);

    // Swap two items in the array
    void swap(int i, int j);

public:
    // Constructor
    MinHeap();

    // Add a new job to the heap
    void insert(const HeapItem& item);

    // Remove and return the job with the LOWEST priority number
    HeapItem extractMin();

    // Look at the top (minimum) item without removing it
    HeapItem peekMin() const;

    // Is the heap empty?
    bool isEmpty() const;

    // Is the heap full?
    bool isFull() const;

    // How many items?
    int size() const;

    // Print all items (for debugging)
    void print() const;

    // Read-only access to item at index i (0 = top/min)
    // Caller must check i < size() before calling
    const HeapItem& getItem(int i) const;
};

#endif
