/*
 * TopologicalSort.h
 * Topological Sort using DFS + a Stack.
 *
 * Purpose: Given the job dependency graph, find the ORDER
 * in which jobs must be executed so that every job runs
 * AFTER all its dependencies have completed.
 *
 * Example:
 *   A --> B --> D
 *         \--> C
 *   Valid topological order: A, B, C, D  (or A, B, D, C)
 *
 * Algorithm (DFS-based):
 *   1. For each unvisited node, run DFS.
 *   2. After visiting all of a node's children, PUSH the node
 *      onto a stack.
 *   3. After DFS completes, POP the stack to get the order.
 *      (Last pushed = no dependencies = should run first)
 *
 * If the graph has a cycle, topological sort is impossible.
 * We detect this and report it.
 */

#ifndef TOPOLOGICALSORT_H
#define TOPOLOGICALSORT_H

#include "Graph.h"
#include <iostream>
using namespace std;

#define MAX_SORTED 50
#define ID_LEN     32

class TopologicalSort
{
private:
    // The sorted result: array of job IDs in execution order
    char sortedOrder[MAX_SORTED][ID_LEN];
    int  sortedCount;

    // DFS helper: visits a node and all its children
    void dfsVisit(const Graph& graph, int nodeIdx,
                  bool* visited, bool* inStack,
                  char tempStack[][ID_LEN], int& tempTop,
                  bool& cycleFound);

public:
    TopologicalSort();

    // Run the sort on a given graph.
    // Returns true if successful, false if cycle detected.
    bool sort(const Graph& graph);

    // Print the sorted order
    void printOrder() const;

    // Get the sorted order as an array (for use by Scheduler)
    // Returns the number of items written into 'output'
    int getOrder(char output[][ID_LEN], int maxItems) const;

    // How many jobs are in the sorted result?
    int getCount() const;
};

#endif
