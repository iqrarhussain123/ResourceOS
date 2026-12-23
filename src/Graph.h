/*
 * Graph.h
 * A Directed Acyclic Graph (DAG) for job dependencies.
 *
 * Example: Job B depends on Job A.
 *   Edge: A --> B  means "A must finish before B can start"
 *
 * We use an adjacency list: each node has a list of neighbours.
 * Since we can't use std::vector, we use fixed-size arrays.
 *
 * Max jobs: 50
 * Max edges per job: 50
 */

#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
using namespace std;

#define MAX_NODES    50   // max number of jobs
#define MAX_EDGES    50   // max dependencies per job
#define ID_LEN       32
#define NAME_LEN     64

// One node = one job in the graph
struct GraphNode
{
    char   jobId[ID_LEN];        // unique ID like "J001"
    char   jobName[NAME_LEN];    // display name
    int    priority;             // 1 = highest, 10 = lowest
    int    cpuNeeded;            // CPU units required (out of 100)
    int    ramNeeded;            // RAM in GB required
    int    gpuNeeded;            // GPU memory in GB (0 if not needed)
    bool   isActive;             // is this slot occupied?

    // Adjacency list: which jobs depend on this job?
    // (i.e., directed edges going OUT from this node)
    char   neighbours[MAX_EDGES][ID_LEN];
    int    neighbourCount;
};

class Graph
{
private:
    GraphNode nodes[MAX_NODES]; // our array of nodes
    int       nodeCount;        // how many nodes are in use

    // Helper: find the array index of a job by its ID
    int findIndex(const char* jobId) const;

    // Helper used by cycle detection (DFS)
    bool dfsHasCycle(int idx, bool* visited, bool* inStack) const;

public:
    // Constructor
    Graph();

    // Add a new job node to the graph
    // Returns false if ID already exists or graph is full
    bool addNode(const char* jobId, const char* jobName,
                 int priority, int cpuNeeded, int ramNeeded, int gpuNeeded);

    // Add a directed edge: fromId --> toId
    // Means "toId depends on fromId" (fromId must run first)
    // Returns false if either node is not found, or edge already exists
    bool addEdge(const char* fromId, const char* toId);

    // Remove a node and all its edges
    bool removeNode(const char* jobId);

    // Get the node at a given index (for iterating)
    GraphNode* getNode(int index);
    const GraphNode* getNode(int index) const;

    // Get a node by job ID
    GraphNode* getNodeById(const char* jobId);

    // Total number of nodes (including inactive)
    int getNodeCount() const;

    // Number of currently active (non-removed) nodes
    int getActiveNodeCount() const;

    // Does a node with this ID exist?
    bool nodeExists(const char* jobId) const;

    // Check if adding edge fromId --> toId would create a cycle
    // We do this BEFORE adding the edge
    bool wouldCreateCycle(const char* fromId, const char* toId) const;

    // Check if the WHOLE graph has a cycle (used for validation)
    bool hasCycle() const;

    // Print the graph (for debugging / viva demo)
    void print() const;
};

#endif
