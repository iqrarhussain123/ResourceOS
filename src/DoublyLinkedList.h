/*
 * DoublyLinkedList.h
 * A doubly linked list to store the execution log.
 * Each node has a pointer to the NEXT node AND the PREVIOUS node.
 *
 * Used for: keeping a history of which jobs ran, in order.
 * You can traverse forward (oldest first) or backward (newest first).
 */

#ifndef DOUBLYLINKEDLIST_H
#define DOUBLYLINKEDLIST_H

#include <iostream>
using namespace std;

#define ID_LEN 32
#define NAME_LEN 64

// One entry in the execution log
struct LogEntry
{
    char jobId[ID_LEN];     // e.g. "J001"
    char jobName[NAME_LEN]; // e.g. "Video Render"
    char status[ID_LEN];    // "COMPLETED", "FAILED", etc.
    int  cpuUsed;           // how much CPU this job used
    int  ramUsed;           // how much RAM this job used
};

// One node in the doubly linked list
struct DLLNode
{
    LogEntry entry;    // the actual data
    DLLNode* next;     // pointer to the next node
    DLLNode* prev;     // pointer to the previous node
};

class DoublyLinkedList
{
private:
    DLLNode* head;  // pointer to the first node
    DLLNode* tail;  // pointer to the last node
    int count;      // how many nodes are in the list

public:
    // Constructor
    DoublyLinkedList();

    // Destructor: free all memory
    ~DoublyLinkedList();

    // Add a new log entry at the BACK (most recent goes at back)
    void insertBack(const LogEntry& entry);

    // Add a new log entry at the FRONT
    void insertFront(const LogEntry& entry);

    // Remove the FRONT node (oldest log entry)
    void deleteFront();

    // Remove the BACK node (newest log entry)
    void deleteBack();

    // Find a node by job ID and remove it
    bool deleteByJobId(const char* jobId);

    // Print all entries from head to tail (oldest to newest)
    void printForward() const;

    // Print all entries from tail to head (newest to oldest)
    void printBackward() const;

    // How many entries are in the list?
    int getCount() const;

    // Is the list empty?
    bool isEmpty() const;

    // Get the head node (for iterating manually)
    DLLNode* getHead() const;

    // Get the tail node (for iterating manually)
    DLLNode* getTail() const;
};

#endif
