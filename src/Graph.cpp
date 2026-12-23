/*
 * Graph.cpp
 * Implementation of the Graph (DAG) class.
 */

#include "Graph.h"
#include <cstring>

// ----- Constructor -----
Graph::Graph()
{
    nodeCount = 0;

    // Mark all slots as inactive
    for (int i = 0; i < MAX_NODES; i++)
    {
        nodes[i].isActive      = false;
        nodes[i].neighbourCount = 0;
    }
}

// ----- findIndex (private helper) -----
// Returns the array index of a job, or -1 if not found
int Graph::findIndex(const char* jobId) const
{
    for (int i = 0; i < MAX_NODES; i++)
    {
        if (nodes[i].isActive && strcmp(nodes[i].jobId, jobId) == 0)
            return i;
    }
    return -1; // not found
}

// ----- addNode -----
bool Graph::addNode(const char* jobId, const char* jobName,
                    int priority, int cpuNeeded, int ramNeeded, int gpuNeeded)
{
    // Check if ID already exists
    if (findIndex(jobId) != -1)
    {
        cout << "[Graph] Job ID " << jobId << " already exists!" << endl;
        return false;
    }

    if (nodeCount >= MAX_NODES)
    {
        cout << "[Graph] Graph is full! Cannot add more jobs." << endl;
        return false;
    }

    // Find the first empty slot
    for (int i = 0; i < MAX_NODES; i++)
    {
        if (!nodes[i].isActive)
        {
            // Fill in this slot
            strcpy(nodes[i].jobId,   jobId);
            strcpy(nodes[i].jobName, jobName);
            nodes[i].priority       = priority;
            nodes[i].cpuNeeded      = cpuNeeded;
            nodes[i].ramNeeded      = ramNeeded;
            nodes[i].gpuNeeded      = gpuNeeded;
            nodes[i].isActive       = true;
            nodes[i].neighbourCount = 0;
            nodeCount++;
            return true;
        }
    }

    return false;
}

// ----- addEdge -----
// fromId --> toId means: fromId must complete before toId
bool Graph::addEdge(const char* fromId, const char* toId)
{
    int fromIdx = findIndex(fromId);
    int toIdx   = findIndex(toId);

    if (fromIdx == -1 || toIdx == -1)
    {
        cout << "[Graph] Cannot add edge: one or both job IDs not found." << endl;
        return false;
    }

    // Check if the edge already exists
    for (int i = 0; i < nodes[fromIdx].neighbourCount; i++)
    {
        if (strcmp(nodes[fromIdx].neighbours[i], toId) == 0)
        {
            cout << "[Graph] Edge " << fromId << " --> " << toId << " already exists." << endl;
            return false;
        }
    }

    // Check capacity
    if (nodes[fromIdx].neighbourCount >= MAX_EDGES)
    {
        cout << "[Graph] Too many edges from " << fromId << endl;
        return false;
    }

    // Add the edge
    strcpy(nodes[fromIdx].neighbours[nodes[fromIdx].neighbourCount], toId);
    nodes[fromIdx].neighbourCount++;
    return true;
}

// ----- removeNode -----
bool Graph::removeNode(const char* jobId)
{
    int idx = findIndex(jobId);
    if (idx == -1)
    {
        cout << "[Graph] Job " << jobId << " not found." << endl;
        return false;
    }

    // Mark this slot as empty
    nodes[idx].isActive       = false;
    nodes[idx].neighbourCount = 0;
    nodeCount--;

    // Also remove any edges from OTHER nodes pointing to this one
    for (int i = 0; i < MAX_NODES; i++)
    {
        if (!nodes[i].isActive) continue;

        // Look for jobId in neighbours of node i
        for (int j = 0; j < nodes[i].neighbourCount; j++)
        {
            if (strcmp(nodes[i].neighbours[j], jobId) == 0)
            {
                // Remove this edge by shifting the rest left
                for (int k = j; k < nodes[i].neighbourCount - 1; k++)
                {
                    strcpy(nodes[i].neighbours[k], nodes[i].neighbours[k + 1]);
                }
                nodes[i].neighbourCount--;
                break;
            }
        }
    }

    return true;
}

// ----- getNode (by index) -----
GraphNode* Graph::getNode(int index)
{
    if (index < 0 || index >= MAX_NODES) return nullptr;
    return &nodes[index];
}

const GraphNode* Graph::getNode(int index) const
{
    if (index < 0 || index >= MAX_NODES) return nullptr;
    return &nodes[index];
}

// ----- getNodeById -----
GraphNode* Graph::getNodeById(const char* jobId)
{
    int idx = findIndex(jobId);
    if (idx == -1) return nullptr;
    return &nodes[idx];
}

// ----- getNodeCount -----
int Graph::getNodeCount() const
{
    return nodeCount;
}

// ----- getActiveNodeCount -----
// Counts only nodes where isActive == true
int Graph::getActiveNodeCount() const
{
    int count = 0;
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i].isActive)
            count++;
    }
    return count;
}

// ----- nodeExists -----
bool Graph::nodeExists(const char* jobId) const
{
    return findIndex(jobId) != -1;
}

// ----- dfsHasCycle (private, recursive DFS) -----
// visited[i]  = true if we have already processed node i fully
// inStack[i]  = true if node i is currently in the DFS call stack
// If we reach a node that is already in the stack, we found a cycle.
bool Graph::dfsHasCycle(int idx, bool* visited, bool* inStack) const
{
    visited[idx] = true;
    inStack[idx] = true;

    // Visit all neighbours
    for (int i = 0; i < nodes[idx].neighbourCount; i++)
    {
        const char* neighbourId = nodes[idx].neighbours[i];
        int         nIdx        = findIndex(neighbourId);
        if (nIdx == -1) continue;

        if (!visited[nIdx])
        {
            if (dfsHasCycle(nIdx, visited, inStack))
                return true;
        }
        else if (inStack[nIdx])
        {
            // This neighbour is still on the stack -> cycle found!
            return true;
        }
    }

    inStack[idx] = false; // done with this node, remove from stack
    return false;
}

// ----- hasCycle -----
bool Graph::hasCycle() const
{
    bool visited[MAX_NODES];
    bool inStack[MAX_NODES];

    // Initialise all to false
    for (int i = 0; i < MAX_NODES; i++)
    {
        visited[i] = false;
        inStack[i] = false;
    }

    // Run DFS from every unvisited active node
    for (int i = 0; i < MAX_NODES; i++)
    {
        if (nodes[i].isActive && !visited[i])
        {
            if (dfsHasCycle(i, visited, inStack))
                return true;
        }
    }

    return false;
}

// ----- wouldCreateCycle -----
// Temporarily add the edge, check for cycle, then remove it
bool Graph::wouldCreateCycle(const char* fromId, const char* toId) const
{
    int fromIdx = findIndex(fromId);
    int toIdx   = findIndex(toId);

    if (fromIdx == -1 || toIdx == -1) return false;

    // We need a non-const version to temporarily add edge
    // Simple approach: just do a DFS from toId, and if we can reach fromId, it's a cycle
    // (because adding fromId --> toId would then create a loop)

    // Can we reach fromId starting from toId?
    bool visited[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++) visited[i] = false;

    // Simple BFS/DFS from toIdx: if we can reach fromIdx, adding this edge creates a cycle
    // We'll use a manual stack (array-based) for DFS
    int  dfsStack[MAX_NODES];
    int  stackTop = -1;

    dfsStack[++stackTop] = toIdx;

    while (stackTop >= 0)
    {
        int cur = dfsStack[stackTop--];
        if (visited[cur]) continue;
        visited[cur] = true;

        if (cur == fromIdx) return true; // we reached fromId from toId --> cycle!

        // Push all neighbours
        for (int i = 0; i < nodes[cur].neighbourCount; i++)
        {
            int nIdx = findIndex(nodes[cur].neighbours[i]);
            if (nIdx != -1 && !visited[nIdx])
                dfsStack[++stackTop] = nIdx;
        }
    }

    return false; // no cycle
}

// ----- print -----
void Graph::print() const
{
    cout << "=== Job Dependency Graph ===" << endl;
    cout << "Total jobs: " << nodeCount << endl;

    for (int i = 0; i < MAX_NODES; i++)
    {
        if (!nodes[i].isActive) continue;

        cout << "  [" << nodes[i].jobId << "] " << nodes[i].jobName
             << " | Priority: " << nodes[i].priority
             << " | CPU: " << nodes[i].cpuNeeded
             << " | RAM: " << nodes[i].ramNeeded << "GB"
             << " | GPU: " << nodes[i].gpuNeeded << "GB" << endl;

        if (nodes[i].neighbourCount > 0)
        {
            cout << "    Edges (must complete before): ";
            for (int j = 0; j < nodes[i].neighbourCount; j++)
            {
                cout << nodes[i].neighbours[j];
                if (j < nodes[i].neighbourCount - 1) cout << ", ";
            }
            cout << endl;
        }
    }

    cout << "============================" << endl;
}
