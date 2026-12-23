/*
 * FileHandler.cpp
 * Save and load jobs from data/jobs.txt.
 *
 * We use plain C-style file I/O (fopen / fgets) to stay
 * consistent with the no-STL rule.
 *
 * Save format (one job per line):
 *   jobId|jobName|priority|cpuNeeded|ramNeeded|gpuNeeded
 */

#include "FileHandler.h"
#include <cstdio>    // fopen, fclose, fprintf, fgets
#include <cstring>   // strtok, strcpy
#include <cstdlib>   // atoi
#include <iostream>
using namespace std;

// -------------------------------------------------------
// saveJobs: write all graph nodes to jobs.txt
// -------------------------------------------------------
bool FileHandler::saveJobs(const Graph& graph)
{
    // Open file for writing (overwrites existing content)
    FILE* file = fopen(JOBS_FILE, "w");
    if (file == nullptr)
    {
        cout << "[FileHandler] ERROR: Could not open " << JOBS_FILE << " for writing.\n";
        return false;
    }

    int count = graph.getNodeCount();

    for (int i = 0; i < count; i++)
    {
        const GraphNode* node = graph.getNode(i);
        if (node == nullptr) continue;
        if (!node->isActive) continue;  // skip deleted nodes

        // Write: jobId|jobName|priority|cpu|ram|gpu
        fprintf(file, "%s|%s|%d|%d|%d|%d\n",
                node->jobId,
                node->jobName,
                node->priority,
                node->cpuNeeded,
                node->ramNeeded,
                node->gpuNeeded);
    }

    fclose(file);
    cout << "[FileHandler] Saved " << count << " jobs to " << JOBS_FILE << "\n";
    return true;
}

// -------------------------------------------------------
// loadJobs: read jobs.txt and add them to the scheduler
// -------------------------------------------------------
int FileHandler::loadJobs(Scheduler& scheduler)
{
    // Open file for reading
    FILE* file = fopen(JOBS_FILE, "r");
    if (file == nullptr)
    {
        cout << "[FileHandler] No save file found (" << JOBS_FILE << "). Starting fresh.\n";
        return 0;
    }

    int loadedCount = 0;

    // Buffer to hold one line at a time
    // Max line = 32 + 64 + 10 + 10 + 10 + 10 + 6 separators + newline ~ 150 chars
    char line[256];

    while (fgets(line, sizeof(line), file) != nullptr)
    {
        // Remove trailing newline character if present
        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';

        // Skip empty lines
        if (strlen(line) == 0) continue;

        // Parse the line by splitting on '|'
        // strtok modifies the string in place
        char jobId[32]    = "";
        char jobName[64]  = "";
        int  priority     = 1;
        int  cpuNeeded    = 0;
        int  ramNeeded    = 0;
        int  gpuNeeded    = 0;

        char* token = strtok(line, "|");
        if (token) strcpy(jobId, token);

        token = strtok(nullptr, "|");
        if (token) strcpy(jobName, token);

        token = strtok(nullptr, "|");
        if (token) priority = atoi(token);

        token = strtok(nullptr, "|");
        if (token) cpuNeeded = atoi(token);

        token = strtok(nullptr, "|");
        if (token) ramNeeded = atoi(token);

        token = strtok(nullptr, "|");
        if (token) gpuNeeded = atoi(token);

        // Add to scheduler (this also adds to BST and ready queue)
        if (strlen(jobId) > 0 && strlen(jobName) > 0)
        {
            if (scheduler.addJob(jobId, jobName, priority,
                                 cpuNeeded, ramNeeded, gpuNeeded))
            {
                loadedCount++;
            }
        }
    }

    fclose(file);
    cout << "[FileHandler] Loaded " << loadedCount << " jobs from " << JOBS_FILE << "\n";
    return loadedCount;
}
