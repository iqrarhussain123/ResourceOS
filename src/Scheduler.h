/*
 * Scheduler.h
 * The core logic of ResourceOS.
 *
 * The Scheduler owns:
 *   - The job dependency graph (Graph)
 *   - The ready queue (MinHeap) -- jobs whose dependencies are met
 *   - The BST for fast job lookup
 *   - The execution log (DoublyLinkedList)
 *   - The undo stack (Stack)
 *   - The virtual resource pool (CPU, RAM, GPU)
 *
 * Flow:
 *   1. User adds jobs with addJob().
 *   2. User adds dependencies with addDependency().
 *   3. User calls runNext() to execute the highest-priority ready job.
 *   4. Resources are allocated, job "runs", resources freed.
 *   5. Log is updated, dependents become ready.
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Graph.h"
#include "MinHeap.h"
#include "BST.h"
#include "DoublyLinkedList.h"
#include "Stack.h"
#include "TopologicalSort.h"

#include <iostream>
using namespace std;

// Virtual resource pool sizes
#define TOTAL_CPU  100  // 100 CPU units
#define TOTAL_RAM  16   // 16 GB RAM
#define TOTAL_GPU  8    // 8 GB GPU VRAM

class Scheduler
{
private:
    Graph             jobGraph;      // dependency graph
    MinHeap           readyQueue;    // jobs ready to run
    BST               jobLookup;     // fast lookup by ID
    DoublyLinkedList  executionLog;  // history of completed jobs
    Stack             undoStack;     // for undo/rollback

    // Available (remaining) resources
    int availableCPU;
    int availableRAM;
    int availableGPU;

    // Which jobs have completed (by ID)?
    // We track this to know when a job's dependencies are met.
    char completedJobs[MAX_NODES][ID_LEN];
    int  completedCount;

    // Which jobs are currently in the ready queue?
    // We track this to prevent duplicate insertions.
    char inQueueJobs[MAX_NODES][ID_LEN];
    int  inQueueCount;

    // ID of the most recently executed job (shown in GUI status bar)
    char lastRunJobId[ID_LEN];

    // Check if all dependencies of a given job are completed
    bool dependenciesMet(const char* jobId) const;

    // After a job completes, check if any of its dependents are now ready
    void unlockDependents(const char* completedJobId);

    // Helper: is a job ID in the completedJobs array?
    bool isCompleted(const char* jobId) const;

    // Helper: add a job to completedJobs array
    void markCompleted(const char* jobId);

    // Helper: is a job currently sitting in the ready queue?
    bool isInQueue(const char* jobId) const;

    // Helper: add/remove job from the inQueueJobs tracking array
    void markInQueue(const char* jobId);
    void unmarkFromQueue(const char* jobId);

public:
    // Constructor: initialise resources
    Scheduler();

    // Add a new job to the system
    // Returns false if ID already exists, resources too high, etc.
    bool addJob(const char* jobId, const char* jobName,
                int priority, int cpuNeeded, int ramNeeded, int gpuNeeded);

    // Add a dependency: jobA must finish before jobB
    // Returns false if adding this dependency would create a cycle
    bool addDependency(const char* jobA, const char* jobB);

    // Remove the most recently added job (undo)
    bool undoLastJob();

    // Run the next ready job (highest priority = lowest number)
    // Returns true if a job was run, false if queue is empty or no resources
    bool runNext();

    // Print current resource levels
    void printResources() const;

    // Print all jobs in the graph
    void printAllJobs() const;

    // Print the ready queue
    void printReadyQueue() const;

    // Print the execution log
    void printExecutionLog() const;

    // Print the topological order
    void printTopologicalOrder() const;

    // Print undo stack
    void printUndoStack() const;

    // Get free (remaining) resources -- used by GUI bars
    int getFreeCPU() const;
    int getFreeRAM() const;
    int getFreeGPU() const;

    // Aliases kept for text-menu code
    int getAvailableCPU() const;
    int getAvailableRAM() const;
    int getAvailableGPU() const;

    // Get the execution log (for GUI log panel)
    const DoublyLinkedList& getExecutionLog() const;

    // Get the ready queue heap (for GUI queue panel)
    const MinHeap& getReadyQueue() const;

    // Get the dependency graph (for GUI job count)
    const Graph& getGraph() const;

    // Get the BST job lookup table (for Option 10 BST search)
    BST& getBST();

    // ID of the job currently running (nullptr / empty string if idle)
    // We don't truly run concurrently, so this is always "" after runNext() returns.
    // Returns the last-run job ID so the GUI can show something useful.
    const char* getRunningJobId() const;

    // Get the ready queue size
    int getReadyQueueSize() const;

    // Get total job count
    int getTotalJobs() const;
};

#endif
