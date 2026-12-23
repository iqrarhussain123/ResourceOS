/*
 * MinHeap.cpp
 * Implementation of the MinHeap (Priority Queue).
 */

#include "MinHeap.h"
#include <cstring>

// ----- Constructor -----
MinHeap::MinHeap()
{
    heapSize = 0;
}

// ----- swap (private helper) -----
void MinHeap::swap(int i, int j)
{
    HeapItem temp = data[i];
    data[i]       = data[j];
    data[j]       = temp;
}

// ----- heapifyUp (private) -----
// After inserting at the end, bubble the new item UP
// until it's in the right place (parent <= child).
void MinHeap::heapifyUp(int index)
{
    // Keep going while we have a parent and our priority is LESS than parent's
    while (index > 0)
    {
        int parent = (index - 1) / 2;

        if (data[index].priority < data[parent].priority)
        {
            swap(index, parent); // move up
            index = parent;      // continue checking from parent's position
        }
        else
        {
            break; // heap property satisfied, stop
        }
    }
}

// ----- heapifyDown (private) -----
// After removing the root (minimum), put the last element at root,
// then push it DOWN until it's in the right place.
void MinHeap::heapifyDown(int index)
{
    while (true)
    {
        int left     = 2 * index + 1;
        int right    = 2 * index + 2;
        int smallest = index; // assume current is the smallest

        // Is the left child smaller?
        if (left < heapSize && data[left].priority < data[smallest].priority)
            smallest = left;

        // Is the right child smaller?
        if (right < heapSize && data[right].priority < data[smallest].priority)
            smallest = right;

        if (smallest != index)
        {
            swap(index, smallest); // move current item down
            index = smallest;      // continue from the new position
        }
        else
        {
            break; // heap property satisfied
        }
    }
}

// ----- insert -----
void MinHeap::insert(const HeapItem& item)
{
    if (isFull())
    {
        cout << "[MinHeap] Heap is full! Cannot insert." << endl;
        return;
    }

    // Step 1: Put the new item at the END of the array
    data[heapSize] = item;
    heapSize++;

    // Step 2: Bubble it UP to fix the heap property
    heapifyUp(heapSize - 1);
}

// ----- extractMin -----
// Remove and return the item with the lowest priority number
HeapItem MinHeap::extractMin()
{
    HeapItem empty;
    strcpy(empty.jobId, "");
    empty.priority = -1;

    if (isEmpty())
    {
        cout << "[MinHeap] Heap is empty! Cannot extract." << endl;
        return empty;
    }

    // Step 1: Save the root (minimum item)
    HeapItem minItem = data[0];

    // Step 2: Move the LAST item to the root
    data[0] = data[heapSize - 1];
    heapSize--;

    // Step 3: Push the new root DOWN to fix the heap property
    if (heapSize > 0)
        heapifyDown(0);

    return minItem;
}

// ----- peekMin -----
HeapItem MinHeap::peekMin() const
{
    HeapItem empty;
    strcpy(empty.jobId, "");
    empty.priority = -1;

    if (isEmpty())
    {
        cout << "[MinHeap] Heap is empty!" << endl;
        return empty;
    }

    return data[0];
}

// ----- isEmpty -----
bool MinHeap::isEmpty() const
{
    return heapSize == 0;
}

// ----- isFull -----
bool MinHeap::isFull() const
{
    return heapSize == HEAP_MAX;
}

// ----- size -----
int MinHeap::size() const
{
    return heapSize;
}

// ----- print -----
void MinHeap::print() const
{
    if (isEmpty())
    {
        cout << "[MinHeap] (empty)" << endl;
        return;
    }

    cout << "=== Ready Queue (Min-Heap) ===" << endl;
    cout << "Items: " << heapSize << endl;
    for (int i = 0; i < heapSize; i++)
    {
        cout << "  [" << i << "] " << data[i].jobId
             << " | " << data[i].jobName
             << " | Priority: " << data[i].priority
             << " | CPU: " << data[i].cpuNeeded
             << " | RAM: " << data[i].ramNeeded << "GB" << endl;
    }
    cout << "==============================" << endl;
}

// ----- getItem -----
const HeapItem& MinHeap::getItem(int i) const
{
    // Caller is responsible for bounds checking (0 <= i < size())
    return data[i];
}
