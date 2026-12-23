/*
 * BST.cpp
 * Implementation of the Binary Search Tree.
 */

#include "BST.h"
#include <cstring>

// ----- Constructor -----
BST::BST()
{
    root = nullptr;
}

// ----- Destructor -----
BST::~BST()
{
    destroyHelper(root);
    root = nullptr;
}

// ----- destroyHelper (private, recursive) -----
void BST::destroyHelper(BSTNode* node)
{
    if (node == nullptr) return;
    destroyHelper(node->left);
    destroyHelper(node->right);
    delete node;
}

// ----- insertHelper (private, recursive) -----
BSTNode* BST::insertHelper(BSTNode* node,
                            const char* jobId, const char* jobName,
                            int priority, int cpuNeeded, int ramNeeded, int gpuNeeded)
{
    // Base case: we've found an empty spot, create the node here
    if (node == nullptr)
    {
        BSTNode* newNode = new BSTNode();
        strcpy(newNode->jobId,   jobId);
        strcpy(newNode->jobName, jobName);
        newNode->priority  = priority;
        newNode->cpuNeeded = cpuNeeded;
        newNode->ramNeeded = ramNeeded;
        newNode->gpuNeeded = gpuNeeded;
        newNode->left      = nullptr;
        newNode->right     = nullptr;
        return newNode;
    }

    // Compare IDs to decide: go left or right?
    int cmp = strcmp(jobId, node->jobId);

    if (cmp < 0)
    {
        // jobId is smaller -> go LEFT
        node->left = insertHelper(node->left, jobId, jobName,
                                  priority, cpuNeeded, ramNeeded, gpuNeeded);
    }
    else if (cmp > 0)
    {
        // jobId is larger -> go RIGHT
        node->right = insertHelper(node->right, jobId, jobName,
                                   priority, cpuNeeded, ramNeeded, gpuNeeded);
    }
    else
    {
        // Equal: ID already exists, don't insert duplicate
        cout << "[BST] Job ID " << jobId << " already exists in BST." << endl;
    }

    return node;
}

// ----- searchHelper (private, recursive) -----
BSTNode* BST::searchHelper(BSTNode* node, const char* jobId) const
{
    // Base case: not found, or found
    if (node == nullptr) return nullptr;

    int cmp = strcmp(jobId, node->jobId);

    if (cmp == 0)
        return node;         // found it!
    else if (cmp < 0)
        return searchHelper(node->left, jobId);  // go left
    else
        return searchHelper(node->right, jobId); // go right
}

// ----- findMin (private) -----
// Returns the leftmost node (smallest key) in a subtree
BSTNode* BST::findMin(BSTNode* node) const
{
    while (node->left != nullptr)
        node = node->left;
    return node;
}

// ----- removeHelper (private, recursive) -----
BSTNode* BST::removeHelper(BSTNode* node, const char* jobId)
{
    if (node == nullptr)
    {
        cout << "[BST] Job " << jobId << " not found in BST." << endl;
        return nullptr;
    }

    int cmp = strcmp(jobId, node->jobId);

    if (cmp < 0)
    {
        node->left = removeHelper(node->left, jobId);
    }
    else if (cmp > 0)
    {
        node->right = removeHelper(node->right, jobId);
    }
    else
    {
        // Found the node to delete!

        // Case 1: No children (leaf node)
        if (node->left == nullptr && node->right == nullptr)
        {
            delete node;
            return nullptr;
        }
        // Case 2: Only right child
        else if (node->left == nullptr)
        {
            BSTNode* temp = node->right;
            delete node;
            return temp;
        }
        // Case 3: Only left child
        else if (node->right == nullptr)
        {
            BSTNode* temp = node->left;
            delete node;
            return temp;
        }
        // Case 4: Two children
        // Find the in-order successor (smallest in right subtree)
        // Copy its data into this node, then delete the successor
        else
        {
            BSTNode* successor = findMin(node->right);

            // Copy successor's data into current node
            strcpy(node->jobId,   successor->jobId);
            strcpy(node->jobName, successor->jobName);
            node->priority  = successor->priority;
            node->cpuNeeded = successor->cpuNeeded;
            node->ramNeeded = successor->ramNeeded;
            node->gpuNeeded = successor->gpuNeeded;

            // Now delete the successor from the right subtree
            node->right = removeHelper(node->right, successor->jobId);
        }
    }

    return node;
}

// ===== Public methods =====

// ----- insert -----
void BST::insert(const char* jobId, const char* jobName,
                 int priority, int cpuNeeded, int ramNeeded, int gpuNeeded)
{
    root = insertHelper(root, jobId, jobName, priority, cpuNeeded, ramNeeded, gpuNeeded);
}

// ----- search -----
BSTNode* BST::search(const char* jobId) const
{
    return searchHelper(root, jobId);
}

// ----- remove -----
void BST::remove(const char* jobId)
{
    root = removeHelper(root, jobId);
}

// ----- inorderHelper (private, recursive) -----
void BST::inorderHelper(BSTNode* node) const
{
    if (node == nullptr) return;

    inorderHelper(node->left);    // visit left subtree first (smaller IDs)

    cout << "  [" << node->jobId << "] " << node->jobName
         << " | Priority: " << node->priority
         << " | CPU: " << node->cpuNeeded
         << " | RAM: " << node->ramNeeded << "GB"
         << " | GPU: " << node->gpuNeeded << "GB" << endl;

    inorderHelper(node->right);   // visit right subtree last (larger IDs)
}

// ----- printInorder -----
void BST::printInorder() const
{
    cout << "=== All Jobs (sorted by ID) ===" << endl;
    if (isEmpty())
        cout << "  (no jobs)" << endl;
    else
        inorderHelper(root);
    cout << "===============================" << endl;
}

// ----- isEmpty -----
bool BST::isEmpty() const
{
    return root == nullptr;
}
