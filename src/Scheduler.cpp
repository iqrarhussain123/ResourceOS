/*
 * Scheduler.cpp
 * Implementation of the core resource allocation logic.
 *
 * Key idea:
 *   - Jobs enter the system via addJob().
 *   - Dependencies are set via addDependency().
 *   - When all dependencies of a job are done, it becomes "ready".
 *   - Ready jobs go into the MinHeap (priority queue).
 *   - runNext() picks the highest-priority ready job,
 *     allocates virtual resources, marks it done, then
 *     checks if any dependent jobs are now ready.
 */

#include "Scheduler.h"
#include <iostream>
#include <cstring>
using namespace std;

// -------------------------------------------------------
// Constructor: start with all resources available
// -------------------------------------------------------
Scheduler::Scheduler()
{
    availableCPU     = TOTAL_CPU;
    availableRAM     = TOTAL_RAM;
    availableGPU     = TOTAL_GPU;
    completedCount   = 0;
    inQueueCount     = 0;
    lastRunJobId[0]  = '\0';   // empty = no job has run yet
}

// -------------------------------------------------------
// Private helper: is a job currently in the ready queue?
// -------------------------------------------------------
bool Scheduler::isInQueue(const char* jobId) const
{
    for (int i = 0; i < inQueueCount; i++)
    {
        if (strcmp(inQueueJobs[i], jobId) == 0)
            return true;
    }
    return false;
}

// -------------------------------------------------------
// Private helper: mark a job as being in the ready queue
// -------------------------------------------------------
void Scheduler::markInQueue(const char* jobId)
{
    if (inQueueCount < MAX_NODES)
    {
        strcpy(inQueueJobs[inQueueCount], jobId);
        inQueueCount++;
    }
}

// -------------------------------------------------------
// Private helper: remove a job from the inQueue tracking
// (called when the job is extracted and starts running)
// -------------------------------------------------------
void Scheduler::unmarkFromQueue(const char* jobId)
{
    for (int i = 0; i < inQueueCount; i++)
    {
        if (strcmp(inQueueJobs[i], jobId) == 0)
        {
            // Shift remaining entries left to fill the gap
            for (int j = i; j < inQueueCount - 1; j++)
                strcpy(inQueueJobs[j], inQueueJobs[j + 1]);
            inQueueCount--;
            return;
        }
    }
}

// -------------------------------------------------------
// Private helper: check if a jobId is in completedJobs[]
// -------------------------------------------------------
bool Scheduler::isCompleted(const char* jobId) const
{
    for (int i = 0; i < completedCount; i++)
    {
        if (strcmp(completedJobs[i], jobId) == 0)
            return true;
    }
    return false;
}

// -------------------------------------------------------
// Private helper: add jobId to completedJobs[]
// -------------------------------------------------------
void Scheduler::markCompleted(const char* jobId)
{
    if (completedCount < MAX_NODES)
    {
        strcpy(completedJobs[completedCount], jobId);
        completedCount++;
    }
}

// -------------------------------------------------------
// Private helper: are ALL dependencies of jobId done?
//
// In our graph, edge A --> B means "A must run before B"
// (B depends on A).
//
// So to check if jobId's dependencies are met, we look
// at every node in the graph. If node X has jobId as a
// neighbour (X --> jobId), then X must be completed first.
// -------------------------------------------------------
bool Scheduler::dependenciesMet(const char* jobId) const
{
    // Go through every node in the graph
    for (int i = 0; i < jobGraph.getNodeCount(); i++)
    {
        const GraphNode* node = jobGraph.getNode(i);
        if (node == nullptr) continue;

        // Check if this node has jobId as one of its neighbours
        // (meaning this node must run BEFORE jobId)
        for (int j = 0; j < node->neighbourCount; j++)
        {
            if (strcmp(node->neighbours[j], jobId) == 0)
            {
                // node->jobId must be completed before jobId can run
                if (!isCompleted(node->jobId))
                    return false;  // dependency not yet satisfied
            }
        }
    }
    return true;  // all dependencies are met
}

// -------------------------------------------------------
// Private helper: after a job completes, check dependents
//
// After completedJobId finishes, some jobs that depended
// on it might now be fully ready. We check each job that
// completedJobId was a dependency for (i.e., completedJobId
// --> dependentJob edges in the graph).
// -------------------------------------------------------
void Scheduler::unlockDependents(const char* completedJobId)
{
    // Find the node for completedJobId
    GraphNode* node = jobGraph.getNodeById(completedJobId);
    if (node == nullptr) return;

    // node->neighbours are jobs that depend on completedJobId
    for (int i = 0; i < node->neighbourCount; i++)
    {
        const char* dependentId = node->neighbours[i];

        // Skip if already completed or already sitting in ready queue
        if (isCompleted(dependentId)) continue;
        if (isInQueue(dependentId))   continue;  // already queued, don't add again

        // Check if this dependent job is now fully ready
        if (dependenciesMet(dependentId))
        {
            // Get the job info and add it to the ready queue
            GraphNode* depNode = jobGraph.getNodeById(dependentId);
            if (depNode == nullptr) continue;

            HeapItem item;
            strcpy(item.jobId,    depNode->jobId);
            strcpy(item.jobName,  depNode->jobName);
            item.priority   = depNode->priority;
            item.cpuNeeded  = depNode->cpuNeeded;
            item.ramNeeded  = depNode->ramNeeded;
            item.gpuNeeded  = depNode->gpuNeeded;

            if (!readyQueue.isFull())
            {
                readyQueue.insert(item);
                markInQueue(depNode->jobId);
                cout << "  [Scheduler] Job '" << depNode->jobName
                     << "' is now READY (all dependencies met).\n";
            }
        }
    }
}

// -------------------------------------------------------
// addJob: add a new job to the system
// -------------------------------------------------------
bool Scheduler::addJob(const char* jobId, const char* jobName,
                       int priority, int cpuNeeded,
                       int ramNeeded, int gpuNeeded)
{
    // Check resource limits (jobs shouldn't ask for more than total)
    if (cpuNeeded > TOTAL_CPU || ramNeeded > TOTAL_RAM || gpuNeeded > TOTAL_GPU)
    {
        cout << "[Scheduler] ERROR: Job '" << jobName
             << "' requests more resources than the system has.\n";
        return false;
    }

    // Add to the dependency graph
    if (!jobGraph.addNode(jobId, jobName, priority,
                          cpuNeeded, ramNeeded, gpuNeeded))
    {
        cout << "[Scheduler] ERROR: Could not add job '" << jobName
             << "' (ID already exists or graph is full).\n";
        return false;
    }

    // Add to BST for fast lookup
    jobLookup.insert(jobId, jobName, priority,
                     cpuNeeded, ramNeeded, gpuNeeded);

    // Push job ID to undo stack so we can remove the last added job
    if (!undoStack.isFull())
        undoStack.push(jobId);

    // If this job has NO dependencies (no other node points to it),
    // it is immediately ready -- add it to the ready queue.
    // Guard: only insert if not already queued (prevents duplicates).
    if (dependenciesMet(jobId) && !isInQueue(jobId))
    {
        HeapItem item;
        strcpy(item.jobId,   jobId);
        strcpy(item.jobName, jobName);
        item.priority  = priority;
        item.cpuNeeded = cpuNeeded;
        item.ramNeeded = ramNeeded;
        item.gpuNeeded = gpuNeeded;

        if (!readyQueue.isFull())
        {
            readyQueue.insert(item);
            markInQueue(jobId);
        }
    }

    cout << "[Scheduler] Job added: " << jobName
         << " (ID: " << jobId << ", Priority: " << priority
         << ", CPU: " << cpuNeeded << ", RAM: " << ramNeeded
         << "GB, GPU: " << gpuNeeded << "GB)\n";

    return true;
}

// -------------------------------------------------------
// addDependency: jobA must finish before jobB
// -------------------------------------------------------
bool Scheduler::addDependency(const char* jobA, const char* jobB)
{
    // Check neither job is already completed
    if (isCompleted(jobA) || isCompleted(jobB))
    {
        cout << "[Scheduler] Cannot add dependency: one of the jobs is already completed.\n";
        return false;
    }

    // addEdge(from, to) means from --> to (to depends on from)
    if (!jobGraph.addEdge(jobA, jobB))
    {
        cout << "[Scheduler] ERROR: Cannot add dependency "
             << jobA << " --> " << jobB
             << " (would create a cycle / deadlock, or job not found).\n";
        return false;
    }

    cout << "[Scheduler] Dependency added: '" << jobA
         << "' must finish before '" << jobB << "'.\n";

    // jobB might no longer be ready if it was already in the queue
    // (This is a simplified approach -- in a real system we'd rebuild the queue)

    return true;
}

// -------------------------------------------------------
// undoLastJob: remove the most recently added job that
//              has NOT yet been executed (run).
//
// Jobs that have already been run are skipped -- we cannot
// undo a job that already consumed resources and was logged.
// -------------------------------------------------------
bool Scheduler::undoLastJob()
{
    // Pop entries off the undo stack until we find one that
    // is still pending (not yet completed / run).
    // This handles the case where the user clicks Undo after
    // running some jobs -- those run jobs are skipped.
    char targetId[ID_LEN];
    targetId[0] = '\0';

    while (!undoStack.isEmpty())
    {
        StackItem item = undoStack.pop();

        // If this job has already been run, skip it and keep popping
        if (isCompleted(item.jobId))
        {
            cout << "[Scheduler] Skipping completed job '"
                 << item.jobId << "' (already ran).\n";
            continue;
        }

        // Found an un-run job -- this is the one we undo
        strncpy(targetId, item.jobId, ID_LEN - 1);
        targetId[ID_LEN - 1] = '\0';
        break;
    }

    if (targetId[0] == '\0')
    {
        cout << "[Scheduler] Nothing left to undo (all stacked jobs have already run).\n";
        return false;
    }

    cout << "[Scheduler] Undoing job: " << targetId << "\n";

    // 1. Remove from graph and BST
    jobGraph.removeNode(targetId);
    jobLookup.remove(targetId);

    // 2. Remove from the inQueueJobs tracking array so the queue panel
    //    no longer shows this job
    unmarkFromQueue(targetId);

    // 3. Rebuild the MinHeap: drain every item, then re-insert only
    //    those whose job still exists in the graph.
    //    Fixed local buffer -- no STL.
    HeapItem saved[HEAP_MAX];
    int      savedCount = 0;

    while (!readyQueue.isEmpty())
    {
        HeapItem it = readyQueue.extractMin();

        // Keep item only if its job is still in the graph
        if (jobGraph.nodeExists(it.jobId))
        {
            saved[savedCount] = it;
            savedCount++;
        }
    }

    // Re-insert surviving items into the now-empty heap
    for (int k = 0; k < savedCount; k++)
        readyQueue.insert(saved[k]);

    cout << "[Scheduler] Job '" << targetId << "' removed. "
         << "Queue now has " << readyQueue.size() << " job(s).\n";
    return true;
}

// -------------------------------------------------------
// runNext: execute the highest-priority ready job
// -------------------------------------------------------
bool Scheduler::runNext()
{
    if (readyQueue.isEmpty())
    {
        cout << "[Scheduler] No jobs in the ready queue.\n";
        return false;
    }

    // Keep trying until we find a job that:
    //   1. Still exists in the graph (wasn't undone)
    //   2. Has enough resources available
    while (!readyQueue.isEmpty())
    {
        HeapItem nextJob = readyQueue.extractMin();

        // --- Check 1: Does this job still exist? (not undone) ---
        if (!jobGraph.nodeExists(nextJob.jobId))
        {
            // Job was removed by undo; unmark it and skip silently
            unmarkFromQueue(nextJob.jobId);
            continue;
        }

        // --- Check 2: Enough resources available? ---
        if (nextJob.cpuNeeded > availableCPU ||
            nextJob.ramNeeded > availableRAM ||
            nextJob.gpuNeeded > availableGPU)
        {
            cout << "[Scheduler] Not enough resources for '"
                 << nextJob.jobName << "'. "
                 << "Need CPU:" << nextJob.cpuNeeded
                 << " RAM:" << nextJob.ramNeeded
                 << " GPU:" << nextJob.gpuNeeded
                 << " | Available CPU:" << availableCPU
                 << " RAM:" << availableRAM
                 << " GPU:" << availableGPU << "\n";

            // Put it back (re-insert) and stop for now
            // (In a real OS, we'd wait; here we just report the stall)
            readyQueue.insert(nextJob);
            return false;
        }

        // Job is being executed -- remove it from the inQueue tracking
        unmarkFromQueue(nextJob.jobId);

        // --- Allocate resources ---
        availableCPU -= nextJob.cpuNeeded;
        availableRAM -= nextJob.ramNeeded;
        availableGPU -= nextJob.gpuNeeded;

        cout << "\n========================================\n";
        cout << "  RUNNING: " << nextJob.jobName << " (ID: " << nextJob.jobId << ")\n";
        cout << "  Priority: " << nextJob.priority << "\n";
        cout << "  Resources allocated:\n";
        cout << "    CPU:  " << nextJob.cpuNeeded << " units\n";
        cout << "    RAM:  " << nextJob.ramNeeded << " GB\n";
        cout << "    GPU:  " << nextJob.gpuNeeded << " GB VRAM\n";
        cout << "  Resources remaining:\n";
        cout << "    CPU:  " << availableCPU << "/" << TOTAL_CPU << "\n";
        cout << "    RAM:  " << availableRAM << "/" << TOTAL_RAM << " GB\n";
        cout << "    GPU:  " << availableGPU << "/" << TOTAL_GPU << " GB\n";
        cout << "========================================\n\n";

        // --- Log this execution ---
        LogEntry logEntry;
        strcpy(logEntry.jobId,    nextJob.jobId);
        strcpy(logEntry.jobName,  nextJob.jobName);
        strcpy(logEntry.status,   "COMPLETED");
        logEntry.cpuUsed = nextJob.cpuNeeded;
        logEntry.ramUsed = nextJob.ramNeeded;

        executionLog.insertBack(logEntry);

        // --- Remember the last-run job (for GUI status bar) ---
        strncpy(lastRunJobId, nextJob.jobId, ID_LEN - 1);
        lastRunJobId[ID_LEN - 1] = '\0';

        // --- Mark job as completed ---
        markCompleted(nextJob.jobId);

        // --- Free resources (job is done) ---
        availableCPU += nextJob.cpuNeeded;
        availableRAM += nextJob.ramNeeded;
        availableGPU += nextJob.gpuNeeded;

        cout << "  [Scheduler] Job '" << nextJob.jobName << "' COMPLETED. Resources freed.\n";

        // --- Unlock any jobs that were waiting on this one ---
        unlockDependents(nextJob.jobId);

        return true;  // one job executed successfully
    }

    cout << "[Scheduler] No runnable jobs found (all jobs may be waiting on resources or dependencies).\n";
    return false;
}

// -------------------------------------------------------
// printResources: show current resource levels
// -------------------------------------------------------
void Scheduler::printResources() const
{
    cout << "\n--- Virtual Resource Pool ---\n";
    cout << "CPU:  " << availableCPU << " / " << TOTAL_CPU  << " units\n";
    cout << "RAM:  " << availableRAM << " / " << TOTAL_RAM  << " GB\n";
    cout << "GPU:  " << availableGPU << " / " << TOTAL_GPU  << " GB VRAM\n";
    cout << "-----------------------------\n";
}

// -------------------------------------------------------
// printAllJobs: list every job in the graph
// -------------------------------------------------------
void Scheduler::printAllJobs() const
{
    cout << "\n--- All Jobs in System ---\n";
    jobGraph.print();
}

// -------------------------------------------------------
// printReadyQueue: show jobs ready to run (by priority)
// -------------------------------------------------------
void Scheduler::printReadyQueue() const
{
    cout << "\n--- Ready Queue (by priority) ---\n";
    if (readyQueue.isEmpty())
        cout << "  (empty)\n";
    else
        readyQueue.print();
    cout << "---------------------------------\n";
}

// -------------------------------------------------------
// printExecutionLog: show completed jobs (forward order)
// -------------------------------------------------------
void Scheduler::printExecutionLog() const
{
    cout << "\n--- Execution Log ---\n";
    if (executionLog.isEmpty())
        cout << "  (no jobs executed yet)\n";
    else
        executionLog.printForward();
    cout << "---------------------\n";
}

// -------------------------------------------------------
// printTopologicalOrder: show safe execution order
// -------------------------------------------------------
void Scheduler::printTopologicalOrder() const
{
    cout << "\n--- Topological Execution Order ---\n";
    TopologicalSort ts;
    if (!ts.sort(jobGraph))
    {
        cout << "  ERROR: Cycle detected! Cannot compute order.\n";
    }
    else
    {
        ts.printOrder();
    }
    cout << "-----------------------------------\n";
}

// -------------------------------------------------------
// printUndoStack
// -------------------------------------------------------
void Scheduler::printUndoStack() const
{
    cout << "\n--- Undo Stack (most recent on top) ---\n";
    undoStack.print();
    cout << "---------------------------------------\n";
}

// -------------------------------------------------------
// Getters for Renderer / GUI
// -------------------------------------------------------

// Legacy names (used by text-menu code)
int Scheduler::getAvailableCPU() const { return availableCPU; }
int Scheduler::getAvailableRAM() const { return availableRAM; }
int Scheduler::getAvailableGPU() const { return availableGPU; }

// Free-resource getters used by GUI bars
int Scheduler::getFreeCPU() const { return availableCPU; }
int Scheduler::getFreeRAM() const { return availableRAM; }
int Scheduler::getFreeGPU() const { return availableGPU; }

// Execution log (DLL)
const DoublyLinkedList& Scheduler::getExecutionLog() const
{
    return executionLog;
}

// Keep old name working too (text menu uses getLog)
// (If getLog was declared in header, keep this; otherwise remove)

// Ready queue heap
const MinHeap& Scheduler::getReadyQueue() const
{
    return readyQueue;
}

// Dependency graph
const Graph& Scheduler::getGraph() const
{
    return jobGraph;
}

// Last-run job ID (for GUI status bar)
const char* Scheduler::getRunningJobId() const
{
    return lastRunJobId;
}

int Scheduler::getReadyQueueSize() const
{
    return readyQueue.size();
}

int Scheduler::getTotalJobs() const
{
    return jobGraph.getNodeCount();
}

// BST job lookup table (for Option 10 BST search menu)
BST& Scheduler::getBST()
{
    return jobLookup;
}
