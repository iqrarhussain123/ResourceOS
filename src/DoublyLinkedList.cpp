/*
 * DoublyLinkedList.cpp
 * Implementation of the DoublyLinkedList class.
 */

#include "DoublyLinkedList.h"
#include <cstring>

// ----- Constructor -----
DoublyLinkedList::DoublyLinkedList()
{
    head  = nullptr;
    tail  = nullptr;
    count = 0;
}

// ----- Destructor -----
// Walk through the list and delete every node to free memory
DoublyLinkedList::~DoublyLinkedList()
{
    DLLNode* current = head;
    while (current != nullptr)
    {
        DLLNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head  = nullptr;
    tail  = nullptr;
    count = 0;
}

// ----- insertBack -----
// Add a new node at the END of the list
void DoublyLinkedList::insertBack(const LogEntry& entry)
{
    // Step 1: Create a new node
    DLLNode* newNode = new DLLNode();
    newNode->entry = entry;
    newNode->next  = nullptr;
    newNode->prev  = nullptr;

    // Step 2: If the list is empty, this node is both head and tail
    if (isEmpty())
    {
        head = newNode;
        tail = newNode;
    }
    else
    {
        // Step 3: Link the current tail to the new node
        tail->next    = newNode;  // old tail points forward to new node
        newNode->prev = tail;     // new node points backward to old tail
        tail          = newNode;  // new node is now the tail
    }

    count++;
}

// ----- insertFront -----
// Add a new node at the START of the list
void DoublyLinkedList::insertFront(const LogEntry& entry)
{
    DLLNode* newNode = new DLLNode();
    newNode->entry = entry;
    newNode->next  = nullptr;
    newNode->prev  = nullptr;

    if (isEmpty())
    {
        head = newNode;
        tail = newNode;
    }
    else
    {
        newNode->next = head;    // new node points forward to old head
        head->prev    = newNode; // old head points backward to new node
        head          = newNode; // new node is now the head
    }

    count++;
}

// ----- deleteFront -----
// Remove the first node
void DoublyLinkedList::deleteFront()
{
    if (isEmpty())
    {
        cout << "[DLL] List is empty! Nothing to delete." << endl;
        return;
    }

    DLLNode* toDelete = head;

    if (head == tail)
    {
        // Only one node
        head = nullptr;
        tail = nullptr;
    }
    else
    {
        head       = head->next; // new head is the second node
        head->prev = nullptr;    // new head has no previous
    }

    delete toDelete;
    count--;
}

// ----- deleteBack -----
// Remove the last node
void DoublyLinkedList::deleteBack()
{
    if (isEmpty())
    {
        cout << "[DLL] List is empty! Nothing to delete." << endl;
        return;
    }

    DLLNode* toDelete = tail;

    if (head == tail)
    {
        head = nullptr;
        tail = nullptr;
    }
    else
    {
        tail       = tail->prev; // new tail is second-to-last
        tail->next = nullptr;    // new tail has no next
    }

    delete toDelete;
    count--;
}

// ----- deleteByJobId -----
// Find a node with this job ID and remove it
bool DoublyLinkedList::deleteByJobId(const char* jobId)
{
    DLLNode* current = head;

    while (current != nullptr)
    {
        if (strcmp(current->entry.jobId, jobId) == 0)
        {
            // Found it! Now unlink it.

            if (current->prev != nullptr)
                current->prev->next = current->next;
            else
                head = current->next; // it was the head

            if (current->next != nullptr)
                current->next->prev = current->prev;
            else
                tail = current->prev; // it was the tail

            delete current;
            count--;
            return true;
        }
        current = current->next;
    }

    return false; // not found
}

// ----- printForward -----
// Print head --> tail
void DoublyLinkedList::printForward() const
{
    if (isEmpty())
    {
        cout << "[ExecutionLog] (empty)" << endl;
        return;
    }

    cout << "=== Execution Log (Oldest -> Newest) ===" << endl;
    DLLNode* current = head;
    int i = 1;
    while (current != nullptr)
    {
        cout << "  [" << i << "] Job: " << current->entry.jobId
             << " | " << current->entry.jobName
             << " | Status: " << current->entry.status
             << " | CPU: " << current->entry.cpuUsed
             << " | RAM: " << current->entry.ramUsed << "GB" << endl;
        current = current->next;
        i++;
    }
    cout << "========================================" << endl;
}

// ----- printBackward -----
// Print tail --> head
void DoublyLinkedList::printBackward() const
{
    if (isEmpty())
    {
        cout << "[ExecutionLog] (empty)" << endl;
        return;
    }

    cout << "=== Execution Log (Newest -> Oldest) ===" << endl;
    DLLNode* current = tail;
    int i = 1;
    while (current != nullptr)
    {
        cout << "  [" << i << "] Job: " << current->entry.jobId
             << " | " << current->entry.jobName
             << " | Status: " << current->entry.status
             << " | CPU: " << current->entry.cpuUsed
             << " | RAM: " << current->entry.ramUsed << "GB" << endl;
        current = current->prev;
        i++;
    }
    cout << "========================================" << endl;
}

// ----- getCount -----
int DoublyLinkedList::getCount() const
{
    return count;
}

// ----- isEmpty -----
bool DoublyLinkedList::isEmpty() const
{
    return count == 0;
}

// ----- getHead -----
DLLNode* DoublyLinkedList::getHead() const
{
    return head;
}

// ----- getTail -----
DLLNode* DoublyLinkedList::getTail() const
{
    return tail;
}
