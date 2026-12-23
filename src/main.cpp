/*
 * main.cpp
 * ResourceOS -- Intelligent Computing Resource Allocation System
 *
 * This is the entry point. It runs a simple text menu so the user
 * can:
 *   1. Add jobs
 *   2. Add dependencies between jobs
 *   3. Run the next job (from the ready queue)
 *   4. View all jobs
 *   5. View the ready queue
 *   6. View the execution log
 *   7. View topological order
 *   8. View resource levels
 *   9. Undo last added job
 *  10. BST lookup by job ID
 *  11. Save jobs to file
 *  12. Load jobs from file
 *   0. Exit
 *
 * Data Structures used:
 *   - Graph (DAG)          : job dependency tracking
 *   - MinHeap              : ready queue (priority scheduling)
 *   - BST                  : fast job lookup by ID
 *   - DoublyLinkedList     : execution history log
 *   - Stack                : undo / rollback
 *   - TopologicalSort      : DFS-based execution order
 */

#include <iostream>
#include <cstring>
#include <cstdio>    // scanf, printf
using namespace std;

#include "Scheduler.h"
#include "FileHandler.h"
#include "BST.h"
#include "GUI.h"

// -------------------------------------------------------
// Helper: clear the input buffer after scanf
// -------------------------------------------------------
void clearInputBuffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// -------------------------------------------------------
// Helper: read a string safely (no cin, no getline issues)
// -------------------------------------------------------
void readString(char* buffer, int maxLen, const char* prompt)
{
    cout << prompt;
    fgets(buffer, maxLen, stdin);

    // Remove trailing newline
    int len = strlen(buffer);
    if (len > 0 && buffer[len-1] == '\n')
        buffer[len-1] = '\0';
}

// -------------------------------------------------------
// Helper: read an integer safely
// -------------------------------------------------------
int readInt(const char* prompt, int minVal, int maxVal)
{
    int value;
    while (true)
    {
        cout << prompt;
        if (scanf("%d", &value) == 1)
        {
            clearInputBuffer();
            if (value >= minVal && value <= maxVal)
                return value;
            cout << "  Please enter a number between "
                 << minVal << " and " << maxVal << ".\n";
        }
        else
        {
            clearInputBuffer();
            cout << "  Invalid input. Enter a number.\n";
        }
    }
}

// -------------------------------------------------------
// addJobMenu: collect job info and add to scheduler
// -------------------------------------------------------
void addJobMenu(Scheduler& scheduler)
{
    cout << "\n=== Add New Job ===\n";

    char jobId[32];
    char jobName[64];

    readString(jobId,   sizeof(jobId),   "  Job ID   (e.g. J001): ");
    readString(jobName, sizeof(jobName), "  Job Name (e.g. Render Video): ");

    cout << "\n  Priority: lower number = runs first (1 = highest, 10 = lowest)\n";
    int priority  = readInt("  Priority  [1-10]: ", 1, 10);

    cout << "\n  Resources (system has: CPU=100 units, RAM=16GB, GPU=8GB)\n";
    int cpuNeeded = readInt("  CPU needed [0-100]: ", 0, 100);
    int ramNeeded = readInt("  RAM needed (GB) [0-16]: ", 0, 16);
    int gpuNeeded = readInt("  GPU needed (GB) [0-8]: ",  0, 8);

    scheduler.addJob(jobId, jobName, priority, cpuNeeded, ramNeeded, gpuNeeded);
}

// -------------------------------------------------------
// addDependencyMenu: set A must run before B
// -------------------------------------------------------
void addDependencyMenu(Scheduler& scheduler)
{
    cout << "\n=== Add Dependency ===\n";
    cout << "  (Job A must FINISH before Job B can START)\n";

    char jobA[32];
    char jobB[32];

    readString(jobA, sizeof(jobA), "  Job A ID (runs first): ");
    readString(jobB, sizeof(jobB), "  Job B ID (runs after): ");

    scheduler.addDependency(jobA, jobB);
}

// -------------------------------------------------------
// bstLookupMenu: search for a job by ID using BST
// -------------------------------------------------------
void bstLookupMenu(BST& bst)
{
    cout << "\n=== BST Job Lookup ===\n";
    char jobId[32];
    readString(jobId, sizeof(jobId), "  Enter Job ID to search: ");

    BSTNode* result = bst.search(jobId);
    if (result == nullptr)
    {
        cout << "  Job '" << jobId << "' not found in BST.\n";
    }
    else
    {
        cout << "\n  Found:\n";
        cout << "    ID       : " << result->jobId   << "\n";
        cout << "    Name     : " << result->jobName << "\n";
        cout << "    Priority : " << result->priority   << "\n";
        cout << "    CPU      : " << result->cpuNeeded  << " units\n";
        cout << "    RAM      : " << result->ramNeeded  << " GB\n";
        cout << "    GPU      : " << result->gpuNeeded  << " GB\n";
    }
}

// -------------------------------------------------------
// printMenu: display main menu options
// -------------------------------------------------------
void printMenu()
{
    cout << "\n+--------------------------------------+\n";
    cout << "|       ResourceOS -- Main Menu        |\n";
    cout << "+--------------------------------------+\n";
    cout << "|  1. Add Job                          |\n";
    cout << "|  2. Add Dependency (A before B)      |\n";
    cout << "|  3. Run Next Job                     |\n";
    cout << "|  4. View All Jobs                    |\n";
    cout << "|  5. View Ready Queue                 |\n";
    cout << "|  6. View Execution Log               |\n";
    cout << "|  7. View Topological Order           |\n";
    cout << "|  8. View Resource Levels             |\n";
    cout << "|  9. Undo Last Job                    |\n";
    cout << "| 10. BST Job Lookup                   |\n";
    cout << "| 11. Save Jobs to File                |\n";
    cout << "| 12. Load Jobs from File              |\n";
    cout << "| 13. Open GUI Visualiser (SFML)       |\n";
    cout << "|  0. Exit                             |\n";
    cout << "+--------------------------------------+\n";
    cout << "  Choice: ";
}

// -------------------------------------------------------
// loadSampleJobs: pre-load a demo scenario
// This makes it easy to demonstrate all features quickly
// during a viva or demo.
// -------------------------------------------------------
void loadSampleJobs(Scheduler& scheduler)
{
    cout << "\n[Demo] Loading sample jobs...\n";

    // Job ID, Job Name, Priority, CPU, RAM, GPU
    scheduler.addJob("J001", "Compile Source Code",    1, 20, 2, 0);
    scheduler.addJob("J002", "Run Unit Tests",         2, 10, 2, 0);
    scheduler.addJob("J003", "Build Neural Network",   1, 50, 8, 4);
    scheduler.addJob("J004", "Render Video Frame",     3, 40, 4, 2);
    scheduler.addJob("J005", "Upload Results",         4,  5, 1, 0);

    // J002 depends on J001 (compile before testing)
    scheduler.addDependency("J001", "J002");

    // J004 depends on J003 (build NN before rendering)
    scheduler.addDependency("J003", "J004");

    // J005 depends on both J002 and J004
    scheduler.addDependency("J002", "J005");
    scheduler.addDependency("J004", "J005");

    cout << "[Demo] Sample jobs loaded. J001 and J003 are ready to run.\n";
}

// -------------------------------------------------------
// main: program entry point
// -------------------------------------------------------
int main()
{
    cout << "\n";
    cout << "+----------------------------------------------+\n";
    cout << "|   ResourceOS                                 |\n";
    cout << "|   Computing Resource Allocation System       |\n";
    cout << "|   Data Structures -- CS-216 Project          |\n";
    cout << "+----------------------------------------------+\n";
    cout << "\n";

    // Create the central scheduler (owns all data structures)
    Scheduler scheduler;

    // Ask: load sample data or start fresh?
    cout << "  Options:\n";
    cout << "    1. Load sample demo jobs (recommended for first run)\n";
    cout << "    2. Start empty\n";
    cout << "    3. Load from saved file (data/jobs.txt)\n";
    cout << "  Choice [1-3]: ";

    int startChoice;
    if (scanf("%d", &startChoice) != 1) startChoice = 1;
    clearInputBuffer();

    if (startChoice == 1)
    {
        loadSampleJobs(scheduler);
    }
    else if (startChoice == 3)
    {
        int loaded = FileHandler::loadJobs(scheduler);
        cout << "Loaded " << loaded << " jobs.\n";
    }
    // else startChoice == 2: start empty

    // --- Main menu loop ---
    int choice = -1;

    while (choice != 0)
    {
        printMenu();

        if (scanf("%d", &choice) != 1)
        {
            clearInputBuffer();
            choice = -1;
            continue;
        }
        clearInputBuffer();

        switch (choice)
        {
            case 1:
                addJobMenu(scheduler);
                break;

            case 2:
                addDependencyMenu(scheduler);
                break;

            case 3:
                cout << "\n[Scheduler] Running next job...\n";
                scheduler.runNext();
                break;

            case 4:
                scheduler.printAllJobs();
                break;

            case 5:
                scheduler.printReadyQueue();
                break;

            case 6:
                scheduler.printExecutionLog();
                break;

            case 7:
                scheduler.printTopologicalOrder();
                break;

            case 8:
                scheduler.printResources();
                break;

            case 9:
                scheduler.undoLastJob();
                break;

            case 10:
            {
                // BST lookup -- searches Scheduler's internal BST
                // (the same BST that gets populated each time addJob runs).
                // This demonstrates O(log n) alphabetical lookup by Job ID.
                bstLookupMenu(scheduler.getBST());
                break;
            }

            case 11:
            {
                cout << "\n[Save] Saving jobs to data/jobs.txt...\n";
                // FileHandler::saveJobs reads from the Graph.
                // Scheduler now exposes getGraph() so we can pass it here.
                bool ok = FileHandler::saveJobs(scheduler.getGraph());
                if (ok)
                    cout << "  Jobs saved to data/jobs.txt\n";
                else
                    cout << "  Save failed. Check data/ folder exists.\n";
                break;
            }

            case 12:
            {
                cout << "\n[Load] Loading jobs from file...\n";
                int loaded = FileHandler::loadJobs(scheduler);
                cout << "  Loaded " << loaded << " jobs.\n";
                break;
            }

            case 13:
            {
                // ------------------------------------------------
                // Open the SFML GUI window.
                // The GUI reads live data from Scheduler every frame
                // (resource bars, ready queue, execution log).
                // Close with Escape or the window X button.
                // ------------------------------------------------
                cout << "\n[GUI] Opening SFML visualiser window...\n";
                cout << "      (Close the window to return to this menu)\n";

                GUI gui;    // creates the SFML window

                // Main render loop -- runs until window is closed
                while (gui.isOpen())
                {
                    gui.handleEvents(scheduler); // process mouse/keyboard/actions
                    gui.render(scheduler);       // draw everything
                }

                cout << "[GUI] Window closed. Back to text menu.\n";
                break;
            }

            case 0:
                cout << "\nExiting ResourceOS. Goodbye!\n";
                break;

            default:
                cout << "  Invalid choice. Try again.\n";
                break;
        }
    }

    return 0;
}
