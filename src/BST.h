/*
 * BST.h
 * Binary Search Tree for fast job lookup by ID.
 *
 * We order jobs alphabetically by their job ID (string comparison).
 * This gives us O(log n) search instead of O(n) linear scan.
 *
 * BST property:
 *   - Left child  < Parent  (alphabetically smaller ID)
 *   - Right child > Parent  (alphabetically larger ID)
 */

#ifndef BST_H
#define BST_H

#include <iostream>
using namespace std;

#define ID_LEN   32
#define NAME_LEN 64

// What each BST node stores
struct BSTNode
{
    char jobId[ID_LEN];
    char jobName[NAME_LEN];
    int  priority;
    int  cpuNeeded;
    int  ramNeeded;
    int  gpuNeeded;

    BSTNode* left;   // pointer to left child
    BSTNode* right;  // pointer to right child
};

class BST
{
private:
    BSTNode* root; // the root of the tree

    // --- Private helper functions (recursive) ---

    // Insert a new node recursively
    BSTNode* insertHelper(BSTNode* node,
                          const char* jobId, const char* jobName,
                          int priority, int cpuNeeded, int ramNeeded, int gpuNeeded);

    // Search for a node by jobId
    BSTNode* searchHelper(BSTNode* node, const char* jobId) const;

    // Remove a node by jobId
    BSTNode* removeHelper(BSTNode* node, const char* jobId);

    // Find the leftmost (smallest) node in a subtree (for delete)
    BSTNode* findMin(BSTNode* node) const;

    // Print in-order (sorted by ID)
    void inorderHelper(BSTNode* node) const;

    // Delete all nodes (used in destructor)
    void destroyHelper(BSTNode* node);

public:
    // Constructor
    BST();

    // Destructor: free all memory
    ~BST();

    // Insert a new job
    void insert(const char* jobId, const char* jobName,
                int priority, int cpuNeeded, int ramNeeded, int gpuNeeded);

    // Find a job by ID. Returns pointer to the node, or nullptr if not found.
    BSTNode* search(const char* jobId) const;

    // Remove a job by ID
    void remove(const char* jobId);

    // Print all jobs sorted by ID (in-order traversal)
    void printInorder() const;

    // Is the tree empty?
    bool isEmpty() const;

    // Get the root node so the GUI can walk the tree and draw it.
    // This does NOT change the BST -- it only returns a read pointer.
    BSTNode* getRoot() const { return root; }
};

#endif
