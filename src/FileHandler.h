/*
 * FileHandler.h
 * Saves and loads jobs from a plain text file (data/jobs.txt).
 *
 * File format (one job per line, fields separated by '|'):
 *   jobId|jobName|priority|cpuNeeded|ramNeeded|gpuNeeded
 *
 * Example line:
 *   J001|RenderFrame|2|30|4|2
 *
 * This keeps things simple -- no binary format, no JSON,
 * just text that you can open in any text editor.
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "Scheduler.h"
#include <fstream>
#include <cstring>
#include <cstdlib>   // atoi
using namespace std;

#define JOBS_FILE "data/jobs.txt"

class FileHandler
{
public:
    // Save all jobs currently in the scheduler to jobs.txt
    // Returns true on success
    static bool saveJobs(const Graph& graph);

    // Load jobs from jobs.txt into the scheduler
    // Returns the number of jobs loaded
    static int loadJobs(Scheduler& scheduler);
};

#endif
