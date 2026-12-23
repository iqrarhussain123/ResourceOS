/*
 * TopologicalSort.cpp
 * DFS-based topological sort implementation.
 */

#include "TopologicalSort.h"
#include <cstring>

// ----- Constructor -----
TopologicalSort::TopologicalSort()
{
    sortedCount = 0;
}

// ----- dfsVisit (private) -----
// Visit node at nodeIdx, recursively visit all its neighbours,
// then push this node onto tempStack (like a DFS-based toposort).
void TopologicalSort::dfsVisit(const Graph& graph, int nodeIdx,
                                bool* visited, bool* inStack,
                                char tempStack[][ID_LEN], int& tempTop,
                                bool& cycleFound)
{
    if (cycleFound) return; // stop early if cycle already detected

    visited[nodeIdx] = true;
    inStack[nodeIdx] = true; // mark as currently in the DFS call stack

    const GraphNode* node = graph.getNode(nodeIdx);
    if (node == nullptr || !node->isActive) return;

    // Visit each neighbour (job that depends on this one)
    for (int i = 0; i < node->neighbourCount; i++)
    {
        const char* neighbourId = node->neighbours[i];

        // Find the index of the neighbour in the graph
        // We need to scan through graph nodes manually (no helper exposed)
        int neighbourIdx = -1;
        for (int k = 0; k < MAX_NODES; k++)
        {
            const GraphNode* n = graph.getNode(k);
            if (n != nullptr && n->isActive && strcmp(n->jobId, neighbourId) == 0)
            {
                neighbourIdx = k;
                break;
            }
        }

        if (neighbourIdx == -1) continue; // neighbour not found (shouldn't happen)

        if (inStack[neighbourIdx])
        {
            // This neighbour is still on the DFS stack -> CYCLE DETECTED
            cycleFound = true;
            return;
        }

        if (!visited[neighbourIdx])
        {
            dfsVisit(graph, neighbourIdx, visited, inStack, tempStack, tempTop, cycleFound);
            if (cycleFound) return;
        }
    }

    inStack[nodeIdx] = false; // done with this node, remove from DFS stack

    // Push this node's ID onto our temp stack
    tempTop++;
    strcpy(tempStack[tempTop], node->jobId);
}

// ----- sort -----
bool TopologicalSort::sort(const Graph& graph)
{
    sortedCount = 0;

    bool visited[MAX_NODES];
    bool inStack[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++)
    {
        visited[i] = false;
        inStack[i] = false;
    }

    // Temp stack to hold nodes after DFS completes
    char tempStack[MAX_NODES][ID_LEN];
    int  tempTop   = -1;
    bool cycleFound = false;

    // Run DFS from every unvisited active node
    for (int i = 0; i < MAX_NODES; i++)
    {
        const GraphNode* node = graph.getNode(i);
        if (node == nullptr || !node->isActive) continue;

        if (!visited[i])
        {
            dfsVisit(graph, i, visited, inStack, tempStack, tempTop, cycleFound);
            if (cycleFound)
            {
                cout << "[TopologicalSort] CYCLE DETECTED! Cannot sort." << endl;
                cout << "  One or more jobs have circular dependencies." << endl;
                cout << "  Remove the circular dependency and try again." << endl;
                return false;
            }
        }
    }

    // Pop the temp stack into our sortedOrder array
    // The top of the stack = job with no dependencies = runs FIRST
    sortedCount = 0;
    while (tempTop >= 0)
    {
        strcpy(sortedOrder[sortedCount], tempStack[tempTop]);
        sortedCount++;
        tempTop--;
    }

    return true; // success
}

// ----- printOrder -----
void TopologicalSort::printOrder() const
{
    if (sortedCount == 0)
    {
        cout << "[TopologicalSort] No sorted order available." << endl;
        return;
    }

    cout << "=== Topological Execution Order ===" << endl;
    for (int i = 0; i < sortedCount; i++)
    {
        cout << "  Step " << (i + 1) << ": " << sortedOrder[i] << endl;
    }
    cout << "====================================" << endl;
}

// ----- getOrder -----
int TopologicalSort::getOrder(char output[][ID_LEN], int maxItems) const
{
    int count = (sortedCount < maxItems) ? sortedCount : maxItems;
    for (int i = 0; i < count; i++)
        strcpy(output[i], sortedOrder[i]);
    return count;
}

// ----- getCount -----
int TopologicalSort::getCount() const
{
    return sortedCount;
}
