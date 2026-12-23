#pragma once

// ============================================================
//  GUI.h  --  Interactive SFML Dashboard for ResourceOS
//
//  Panels (top to bottom):
//    1. Header       : title, job counts, NOW RUNNING status
//    2. Hardware     : CPU / RAM / GPU bars with live numbers
//    3. Pipeline     : shows active data structure stage
//    4. Split Workspace
//         Left  : Min-Heap ready queue (prioritised job list)
//         Right : 4 tabs:
//                   Tab 0 -- Execution Log  (DoublyLinkedList)
//                   Tab 1 -- Heap Tree      (MinHeap as binary tree)
//                   Tab 2 -- BST Tree       (BST node diagram)
//                   Tab 3 -- Jobs           (all queued jobs by priority)
//    5. Footer       : legend, keyboard shortcuts, theme toggle
//
//  Zero STL  : no vector / list / queue / map  -- fixed arrays only
//  SFML 2.6  : sf::RenderWindow, sf::Font, sf::Text, sf::RectangleShape
// ============================================================

#include <SFML/Graphics.hpp>
#include "Scheduler.h"

#define GUI_LOG_MAX   20
#define GUI_JOB_MAX   20
#define GUI_BTN_COUNT 6    // Run Next | Undo | Load Demo | Toggle Panel | Theme | Close

// Tab indices -- used in rightTab
#define TAB_LOG   0
#define TAB_HEAP  1
#define TAB_BST   2
#define TAB_JOBS  3
#define TAB_COUNT 4

// Interactive button hitbox and hover state
struct GUIButton
{
    float     x, y, w, h;
    char      label[48];
    bool      hovered;
    bool      primary;
    sf::Color accent;
};

class GUI
{
public:
    GUI();
    ~GUI();

    bool isOpen();

    // Poll events, dispatch actions to Scheduler
    void handleEvents(Scheduler& scheduler);

    // Draw the full dashboard from current Scheduler state
    void render(const Scheduler& scheduler);

private:
    sf::RenderWindow window;

    // Three fonts: regular UI, bold UI, monospace (for IDs/numbers)
    sf::Font uiFont;
    sf::Font uiBoldFont;
    sf::Font monoFont;
    bool     hasUiFont;
    bool     hasUiBoldFont;
    bool     hasMonoFont;

    // Interactive buttons and tabs
    GUIButton buttons[GUI_BTN_COUNT];
    int       rightTab;   // which right-panel tab is active (0-3)

    // Tab hitboxes (set in constructor, used in handleEvents)
    float tabX[TAB_COUNT];
    float tabY;
    float tabW[TAB_COUNT];
    float tabH;

    // Smooth animation: resource bars lerp toward target values
    sf::Clock frameClock;
    sf::Clock pulseClock;
    bool      pulseActive;
    int       pulseCPU;
    int       pulseRAM;
    int       pulseGPU;
    float     animCPU;
    float     animRAM;
    float     animGPU;

    // Toast notification (temporary feedback banner)
    char      toastMsg[128];
    sf::Color toastColor;
    sf::Clock toastClock;
    bool      toastActive;

    // Dark / light mode flag
    bool darkMode;

    // Scroll offsets for right-panel tree tabs (pixels scrolled down)
    float bstScrollY;
    float heapScrollY;

    // Debounce clock: prevents a single click from firing 3-4 times.
    // Windows can send multiple MouseButtonPressed events per physical click
    // at high frame rates, and KeyPressed auto-repeat causes the same issue.
    // Any action (Run Next, Undo, Load Demo) is ignored if fired within
    // 300 ms of the previous one.
    sf::Clock lastActionClock;

    // ---- Colour palette (set in applyTheme, used everywhere) ----
    sf::Color COL_BG;
    sf::Color COL_PANEL;
    sf::Color COL_PANEL2;
    sf::Color COL_BORDER;
    sf::Color COL_TEXT;
    sf::Color COL_DIM;
    sf::Color COL_GREEN;
    sf::Color COL_YELLOW;
    sf::Color COL_RED;
    sf::Color COL_BLUE;
    sf::Color COL_PURPLE;
    sf::Color COL_GOLD;
    sf::Color COL_BTN_IDLE;
    sf::Color COL_BTN_HOV;
    sf::Color COL_BTN_PRI;
    sf::Color COL_RUNNING;

    // ---- Setup helpers ----
    void applyTheme();         // load colour palette from darkMode flag
    void initButtons();        // set button positions, labels, colours
    void updateHover(float mx, float my);

    // ---- Scheduler action helpers ----
    void triggerRunNext(Scheduler& scheduler);
    void triggerUndo(Scheduler& scheduler);
    void triggerLoadDemo(Scheduler& scheduler);
    void showToast(const char* msg, sf::Color col);

    // ---- Drawing primitives ----
    void drawRoundedRect(float x, float y, float w, float h, float r,
                         sf::Color fill, sf::Color outline, float thickness = 1.0f);

    void drawText(const char* str, float x, float y, unsigned int size,
                  sf::Color color, bool mono = false, bool bold = false);

    float measureTextWidth(const char* str, unsigned int size,
                           bool mono = false, bool bold = false);

    void drawPill(float x, float y, const char* text,
                  sf::Color bgCol, sf::Color fgCol, bool mono = true);

    // Draw a single tree node circle with a label inside
    void drawTreeNode(float cx, float cy, float r,
                      const char* label, sf::Color fill, sf::Color textCol);

    // Draw a line between two circle centres
    void drawTreeEdge(float x1, float y1, float x2, float y2, sf::Color col);

    // ---- Dashboard sections ----
    void drawHeader(const Scheduler& scheduler);
    void drawHardwareCards(const Scheduler& scheduler);
    void drawPipelineStrip(const Scheduler& scheduler);
    void drawReadyQueuePanel(const Scheduler& scheduler);
    void drawRightPanel(const Scheduler& scheduler);

    // Right-panel tab content
    void drawExecutionLogContent(const Scheduler& scheduler, float x, float y, float w, float h);
    void drawHeapTreeContent    (const Scheduler& scheduler, float x, float y, float w, float h);
    void drawBSTTreeContent     (const Scheduler& scheduler, float x, float y, float w, float h);
    void drawJobsListContent    (const Scheduler& scheduler, float x, float y, float w, float h);

    // Recursive BST tree helper: draws subtree rooted at node
    // depth / maxDepth used to compute x/y positions
    void drawBSTSubtree(BSTNode* node,
                        float cx, float cy,   // centre of this node
                        float spread,         // horizontal spread for children
                        float levelH,         // vertical gap between levels
                        int   depth,
                        float panelX, float panelY, float panelW, float panelH);

    void drawFooter(const Scheduler& scheduler);
    void drawToast();
};
