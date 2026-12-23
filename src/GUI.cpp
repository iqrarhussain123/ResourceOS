/*
 * GUI.cpp
 * ResourceOS -- SFML Live Dashboard
 *
 * What this file does:
 *   Draws a real-time dashboard window that lets the user see and
 *   interact with the Scheduler without typing in the text menu.
 *
 * Right panel has 4 tabs you can click:
 *   LOG  -- completed job history   (DoublyLinkedList)
 *   HEAP -- ready queue as a tree   (MinHeap drawn as binary tree)
 *   BST  -- job lookup tree diagram (BST node circles + edges)
 *   JOBS -- all queued jobs sorted by priority
 *
 * Dark mode / Light mode toggle button in the footer.
 *
 * Rules:
 *   - Zero STL  : no vector, list, map, etc.
 *   - Zero "AI" : that word may not appear anywhere
 *   - SFML 2.6  : use sf:: classes, NOT SFML 3.x API
 *   - Beginner-friendly: heavy comments, plain variable names
 */

#include "GUI.h"

#include <cstring>   // strlen, snprintf, strcpy, strncpy
#include <cmath>     // sinf, fabsf for pulse animation
#include <cstdio>    // printf

// ============================================================
//  Layout constants  (all pixels, window is 1280 x 750)
// ============================================================
static const unsigned int WIN_W     = 1280;
static const unsigned int WIN_H     = 750;
static const unsigned int TITLE_H   = 44;    // header band
static const float        HW_TOP    = 48.f;  // hardware cards y-start
static const float        HW_H      = 90.f;  // hardware cards height
static const float        PIPE_TOP  = 142.f; // pipeline strip y-start
static const float        PIPE_H    = 32.f;  // pipeline strip height
static const float        WORK_TOP  = 178.f; // main panels y-start
static const float        WORK_H    = 456.f; // main panels height
static const float        FOOT_TOP  = 638.f; // footer y-start
static const float        LEFT_W    = 540.f; // left panel width (ready queue)
static const float        SEP_W     = 6.f;   // gap between left and right
static const float        RIGHT_X   = LEFT_W + SEP_W; // right panel x-start
static const float        RIGHT_W   = WIN_W - RIGHT_X; // right panel width

// ============================================================
//  Constructor -- create the window, load fonts, init state
// ============================================================
GUI::GUI()
{
    // Create the SFML window
    window.create(
        sf::VideoMode(WIN_W, WIN_H),
        "ResourceOS  --  DSA Scheduler",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    // ---- Load fonts (check file exists first so SFML never prints errors) ----
    hasUiFont     = false;
    hasUiBoldFont = false;
    hasMonoFont   = false;

    auto tryFont = [](sf::Font& f, const char* path) -> bool {
        FILE* fp = fopen(path, "rb");
        if (!fp) return false;
        fclose(fp);
        return f.loadFromFile(path);
    };

    // Regular UI font
    if (!hasUiFont && tryFont(uiFont, "fonts/Roboto-Regular.ttf"))          hasUiFont = true;
    if (!hasUiFont && tryFont(uiFont, "fonts/DejaVuSans.ttf"))              hasUiFont = true;
    if (!hasUiFont && tryFont(uiFont, "C:/Windows/Fonts/segoeui.ttf"))      hasUiFont = true;
    if (!hasUiFont && tryFont(uiFont, "C:/Windows/Fonts/arial.ttf"))        hasUiFont = true;

    // Bold UI font
    if (!hasUiBoldFont && tryFont(uiBoldFont, "fonts/Roboto-Bold.ttf"))     hasUiBoldFont = true;
    if (!hasUiBoldFont && tryFont(uiBoldFont, "fonts/DejaVuSans-Bold.ttf")) hasUiBoldFont = true;
    if (!hasUiBoldFont && tryFont(uiBoldFont, "C:/Windows/Fonts/segoeuib.ttf")) hasUiBoldFont = true;
    if (!hasUiBoldFont && tryFont(uiBoldFont, "C:/Windows/Fonts/arialbd.ttf"))  hasUiBoldFont = true;

    // Monospace font (for IDs, numbers, code-like labels)
    if (!hasMonoFont && tryFont(monoFont, "fonts/DejaVuSansMono.ttf"))      hasMonoFont = true;
    if (!hasMonoFont && tryFont(monoFont, "fonts/RobotoMono-Regular.ttf"))  hasMonoFont = true;
    if (!hasMonoFont && tryFont(monoFont, "C:/Windows/Fonts/consola.ttf"))  hasMonoFont = true;
    if (!hasMonoFont && tryFont(monoFont, "C:/Windows/Fonts/cour.ttf"))     hasMonoFont = true;

    // ---- Initial state ----
    rightTab    = TAB_LOG;
    darkMode    = true;      // start in dark mode

    pulseActive = false;
    pulseCPU    = 0;
    pulseRAM    = 0;
    pulseGPU    = 0;
    animCPU     = 0.f;
    animRAM     = 0.f;
    animGPU     = 0.f;

    toastActive = false;
    toastMsg[0] = '\0';

    // Scroll offsets for tree panels (pixels scrolled down)
    bstScrollY  = 0.f;
    heapScrollY = 0.f;
    // lastActionClock starts automatically; first action fires immediately.
    // Restart it here so the viva demo can click freely from the start.
    lastActionClock.restart();

    // Load the colour palette from darkMode flag
    applyTheme();

    // Position all buttons
    initButtons();

    // Compute tab hitboxes (4 tabs across the right panel top)
    // Each tab is RIGHT_W/4 wide, 26px tall, sitting just below the right panel border
    float tw = RIGHT_W / (float)TAB_COUNT;
    tabY = WORK_TOP + 2.f;
    tabH = 26.f;
    for (int i = 0; i < TAB_COUNT; i++)
    {
        tabX[i] = RIGHT_X + i * tw;
        tabW[i] = tw;
    }

    frameClock.restart();
    pulseClock.restart();
}

GUI::~GUI() {}

bool GUI::isOpen()
{
    return window.isOpen();
}

// ============================================================
//  applyTheme  -- set all colour fields from darkMode flag
// ============================================================
void GUI::applyTheme()
{
    if (darkMode)
    {
        COL_BG       = sf::Color(13,  17,  23);    // very dark navy
        COL_PANEL    = sf::Color(22,  27,  34);    // dark panel
        COL_PANEL2   = sf::Color(30,  36,  44);    // slightly lighter panel
        COL_BORDER   = sf::Color(48,  54,  61);    // subtle border
        COL_TEXT     = sf::Color(230, 237, 243);   // near-white text
        COL_DIM      = sf::Color(130, 140, 150);   // secondary text
        COL_GREEN    = sf::Color(63,  185, 80);
        COL_YELLOW   = sf::Color(210, 153, 34);
        COL_RED      = sf::Color(205, 65,  65);
        COL_BLUE     = sf::Color(88,  166, 255);
        COL_PURPLE   = sf::Color(188, 140, 255);
        COL_GOLD     = sf::Color(255, 200, 80);
        COL_BTN_IDLE = sf::Color(33,  38,  47);
        COL_BTN_HOV  = sf::Color(50,  60,  72);
        COL_BTN_PRI  = sf::Color(31,  111, 235);
        COL_RUNNING  = sf::Color(63,  185, 80);
    }
    else
    {
        // Light mode -- clean white/grey palette
        COL_BG       = sf::Color(245, 247, 250);
        COL_PANEL    = sf::Color(255, 255, 255);
        COL_PANEL2   = sf::Color(236, 240, 245);
        COL_BORDER   = sf::Color(200, 208, 218);
        COL_TEXT     = sf::Color(20,  28,  40);
        COL_DIM      = sf::Color(100, 112, 128);
        COL_GREEN    = sf::Color(26,  147, 60);
        COL_YELLOW   = sf::Color(160, 110, 10);
        COL_RED      = sf::Color(185, 40,  40);
        COL_BLUE     = sf::Color(24,  112, 220);
        COL_PURPLE   = sf::Color(120, 60,  210);
        COL_GOLD     = sf::Color(180, 130, 10);
        COL_BTN_IDLE = sf::Color(220, 226, 234);
        COL_BTN_HOV  = sf::Color(195, 206, 220);
        COL_BTN_PRI  = sf::Color(24,  112, 220);
        COL_RUNNING  = sf::Color(26,  147, 60);
    }
}

// ============================================================
//  initButtons  -- position and label all 6 footer buttons
// ============================================================
void GUI::initButtons()
{
    // Buttons sit at the bottom of the footer, spread across the width
    // Order: Run Next | Undo | Load Demo | Panel | Theme | Close
    float btnY = FOOT_TOP + 54.f;
    float btnH = 30.f;
    float gap  = 8.f;

    // Approximate widths for each button
    float widths[GUI_BTN_COUNT] = { 110.f, 80.f, 110.f, 100.f, 90.f, 80.f };

    // Calculate total width and start x so buttons are centred
    float total = 0.f;
    for (int i = 0; i < GUI_BTN_COUNT; i++) total += widths[i] + gap;
    total -= gap;
    float bx = (WIN_W - total) / 2.f;

    const char* labels[GUI_BTN_COUNT] = {
        "Run Next",
        "Undo",
        "Load Demo",
        "Toggle",
        "Theme",
        "Close"
    };

    for (int i = 0; i < GUI_BTN_COUNT; i++)
    {
        buttons[i].x       = bx;
        buttons[i].y       = btnY;
        buttons[i].w       = widths[i];
        buttons[i].h       = btnH;
        buttons[i].hovered = false;
        buttons[i].primary = (i == 0); // "Run Next" is the primary action
        strncpy(buttons[i].label, labels[i], 47);
        bx += widths[i] + gap;
    }
    // Run Next gets the blue primary colour
    buttons[0].accent = COL_BTN_PRI;
}

// ============================================================
//  handleEvents -- process mouse and keyboard each frame
// ============================================================
void GUI::handleEvents(Scheduler& scheduler)
{
    sf::Event ev;
    while (window.pollEvent(ev))
    {
        if (ev.type == sf::Event::Closed)
        {
            window.close();
            return;
        }

        // ---- Mouse move: update hover state ----
        // mapPixelToCoords corrects for Windows DPI scaling (125%, 150% etc.)
        // so the logical click position matches what is drawn on screen.
        if (ev.type == sf::Event::MouseMoved)
        {
            sf::Vector2f mf = window.mapPixelToCoords(
                sf::Vector2i(ev.mouseMove.x, ev.mouseMove.y));
            updateHover(mf.x, mf.y);
        }

        // ---- Mouse wheel: scroll tree panels ----
        if (ev.type == sf::Event::MouseWheelScrolled)
        {
            // Check which panel the mouse is in
            sf::Vector2f mf = window.mapPixelToCoords(
                sf::Vector2i(ev.mouseWheelScroll.x, ev.mouseWheelScroll.y));
            float mx = mf.x;

            // Right panel x-range = RIGHT_X .. WIN_W
            if (mx >= RIGHT_X)
            {
                // delta > 0 = scroll up (decrease offset), < 0 = scroll down
                float delta = ev.mouseWheelScroll.delta * 30.f;

                if (rightTab == TAB_BST)
                {
                    bstScrollY -= delta;
                    if (bstScrollY < 0.f) bstScrollY = 0.f;
                }
                else if (rightTab == TAB_HEAP)
                {
                    heapScrollY -= delta;
                    if (heapScrollY < 0.f) heapScrollY = 0.f;
                }
            }
        }

        // ---- Mouse click ----
        if (ev.type == sf::Event::MouseButtonPressed &&
            ev.mouseButton.button == sf::Mouse::Left)
        {
            // Use mapPixelToCoords to fix DPI-scaled click positions
            sf::Vector2f mf = window.mapPixelToCoords(
                sf::Vector2i(ev.mouseButton.x, ev.mouseButton.y));
            float mx = mf.x;
            float my = mf.y;

            // Check tab strip clicks
            if (my >= tabY && my <= tabY + tabH)
            {
                for (int i = 0; i < TAB_COUNT; i++)
                {
                    if (mx >= tabX[i] && mx <= tabX[i] + tabW[i])
                    {
                        rightTab = i;
                        break;
                    }
                }
            }

            // Check button clicks
            // Debounce: skip if last action was < 300 ms ago.
            // This stops Windows from firing the same click 3-4 times.
            bool actionReady = (lastActionClock.getElapsedTime().asMilliseconds() >= 300);

            for (int i = 0; i < GUI_BTN_COUNT; i++)
            {
                GUIButton& b = buttons[i];
                if (mx >= b.x && mx <= b.x + b.w &&
                    my >= b.y && my <= b.y + b.h)
                {
                    if (i == 0 && actionReady) { lastActionClock.restart(); triggerRunNext(scheduler); }
                    if (i == 1 && actionReady) { lastActionClock.restart(); triggerUndo(scheduler); }
                    if (i == 2 && actionReady) { lastActionClock.restart(); triggerLoadDemo(scheduler); }
                    if (i == 3) rightTab = (rightTab + 1) % TAB_COUNT;
                    if (i == 4)
                    {
                        // Toggle dark/light mode and rebuild colours + buttons
                        darkMode = !darkMode;
                        applyTheme();
                        initButtons();
                    }
                    if (i == 5) window.close();
                    break;
                }
            }
        }

        // ---- Keyboard shortcuts ----
        // Debounce prevents key-repeat from firing the action multiple times
        // when a key is held down (Windows sends repeated KeyPressed events).
        if (ev.type == sf::Event::KeyPressed)
        {
            bool kbReady = (lastActionClock.getElapsedTime().asMilliseconds() >= 300);
            if (ev.key.code == sf::Keyboard::Escape) window.close();
            if (ev.key.code == sf::Keyboard::R && kbReady) { lastActionClock.restart(); triggerRunNext(scheduler); }
            if (ev.key.code == sf::Keyboard::U && kbReady) { lastActionClock.restart(); triggerUndo(scheduler); }
            if (ev.key.code == sf::Keyboard::D && kbReady) { lastActionClock.restart(); triggerLoadDemo(scheduler); }
            if (ev.key.code == sf::Keyboard::T)
            {
                rightTab = (rightTab + 1) % TAB_COUNT;
            }
            if (ev.key.code == sf::Keyboard::M)
            {
                darkMode = !darkMode;
                applyTheme();
                initButtons();
            }
        }
    }
}

// ============================================================
//  updateHover -- mark which button the mouse is over
// ============================================================
void GUI::updateHover(float mx, float my)
{
    for (int i = 0; i < GUI_BTN_COUNT; i++)
    {
        GUIButton& b = buttons[i];
        b.hovered = (mx >= b.x && mx <= b.x + b.w &&
                     my >= b.y && my <= b.y + b.h);
    }
}

// ============================================================
//  triggerRunNext -- run the top ready job
// ============================================================
void GUI::triggerRunNext(Scheduler& scheduler)
{
    int cpuBefore = scheduler.getFreeCPU();
    int ramBefore = scheduler.getFreeRAM();
    int gpuBefore = scheduler.getFreeGPU();

    bool ran = scheduler.runNext();

    if (ran)
    {
        // Record how much resource was consumed (for the pulse effect)
        pulseCPU = cpuBefore - scheduler.getFreeCPU();
        pulseRAM = ramBefore - scheduler.getFreeRAM();
        pulseGPU = gpuBefore - scheduler.getFreeGPU();

        pulseActive = true;
        pulseClock.restart();

        showToast("Job executed successfully", COL_GREEN);
    }
    else
    {
        showToast("No ready jobs  --  check dependencies or resources", COL_YELLOW);
    }
}

// ============================================================
//  triggerUndo -- roll back the last job
// ============================================================
void GUI::triggerUndo(Scheduler& scheduler)
{
    // undoLastJob now returns bool: true = something was undone, false = stack empty
    bool undone = scheduler.undoLastJob();
    if (undone)
        showToast("Last job undone", COL_PURPLE);
    else
        showToast("Nothing to undo", COL_YELLOW);
}

// ============================================================
//  triggerLoadDemo -- add the five demo jobs + four dependencies
// ============================================================
void GUI::triggerLoadDemo(Scheduler& scheduler)
{
    // If J001 already exists the demo was loaded before -- show a warning and stop
    bool added = scheduler.addJob("J001", "Compile Source Code",   1, 20, 2, 0);
    if (!added)
    {
        showToast("Demo already loaded", COL_YELLOW);
        return;
    }

    // Five realistic computing tasks
    scheduler.addJob("J002", "Run Unit Tests",        2, 10, 2, 0);
    scheduler.addJob("J003", "Build Neural Network",  1, 50, 8, 4);
    scheduler.addJob("J004", "Render Video Frame",    3, 40, 4, 2);
    scheduler.addJob("J005", "Upload Results",        4,  5, 1, 0);

    // Dependencies: J001 -> J002 -> J005, J003 -> J004 -> J005
    scheduler.addDependency("J001", "J002");
    scheduler.addDependency("J002", "J005");
    scheduler.addDependency("J003", "J004");
    scheduler.addDependency("J004", "J005");

    showToast("Demo loaded -- 5 jobs added", COL_BLUE);
}

// ============================================================
//  showToast -- display a timed feedback banner
// ============================================================
void GUI::showToast(const char* msg, sf::Color col)
{
    strncpy(toastMsg, msg, 127);
    toastMsg[127] = '\0';
    toastColor  = col;
    toastActive = true;
    toastClock.restart();
}

// ============================================================
//  render -- called every frame, draws the whole dashboard
// ============================================================
void GUI::render(const Scheduler& scheduler)
{
    // dt: seconds since the last frame (used for smooth animation)
    float dt = frameClock.restart().asSeconds();

    // Target resource percentages (0.0 to 1.0)
    float targetCPU = 1.f - (float)scheduler.getFreeCPU() / 100.f;
    float targetRAM = 1.f - (float)scheduler.getFreeRAM() / 16.f;
    float targetGPU = 1.f - (float)scheduler.getFreeGPU() / 8.f;

    // Lerp the animated values toward the target
    float speed = 3.f;
    animCPU += (targetCPU - animCPU) * speed * dt;
    animRAM += (targetRAM - animRAM) * speed * dt;
    animGPU += (targetGPU - animGPU) * speed * dt;

    // ----------------------------------------------------------------
    // Dynamic scaling: map our fixed 1280x750 logical layout onto the
    // actual window size.  This fixes the GUI being cut off when Windows
    // DPI scaling is above 100%.  All drawing uses logical coordinates;
    // SFML stretches them to fit whatever the OS gave us.
    // mapPixelToCoords() in handleEvents() automatically undoes this
    // transform, so mouse clicks land on the right element.
    // ----------------------------------------------------------------
    sf::View scaledView(sf::FloatRect(0.f, 0.f,
                                      (float)WIN_W, (float)WIN_H));
    scaledView.setViewport(sf::FloatRect(0.f, 0.f, 1.f, 1.f));
    window.setView(scaledView);

    // Clear the window with the background colour
    window.clear(COL_BG);

    // Draw each section top-to-bottom
    drawHeader(scheduler);
    drawHardwareCards(scheduler);
    drawPipelineStrip(scheduler);
    drawReadyQueuePanel(scheduler);
    drawRightPanel(scheduler);
    drawFooter(scheduler);
    drawToast();

    window.display();
}

// ============================================================
//  drawRoundedRect -- filled + outlined rectangle
//  (SFML 2.6 has no built-in rounded rect, so we fake it with
//   a plain rect + corner circles when radius > 0)
// ============================================================
void GUI::drawRoundedRect(float x, float y, float w, float h, float /*r*/,
                           sf::Color fill, sf::Color outline, float thick)
{
    sf::RectangleShape rect(sf::Vector2f(w, h));
    rect.setPosition(x, y);
    rect.setFillColor(fill);
    rect.setOutlineColor(outline);
    rect.setOutlineThickness(thick);
    window.draw(rect);
}

// ============================================================
//  drawText -- draw a string at (x, y) using the right font
// ============================================================
void GUI::drawText(const char* str, float x, float y, unsigned int size,
                   sf::Color color, bool mono, bool bold)
{
    // Pick which font to use
    sf::Font* font = nullptr;
    if (mono  && hasMonoFont)   font = &monoFont;
    if (bold  && hasUiBoldFont) font = &uiBoldFont;
    if (!font && hasUiFont)     font = &uiFont;
    if (!font)                  return; // no font available at all

    sf::Text text;
    text.setFont(*font);
    text.setString(str);
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setPosition(x, y);
    window.draw(text);
}

// ============================================================
//  measureTextWidth -- return pixel width of a string
// ============================================================
float GUI::measureTextWidth(const char* str, unsigned int size,
                             bool mono, bool bold)
{
    sf::Font* font = nullptr;
    if (mono  && hasMonoFont)   font = &monoFont;
    if (bold  && hasUiBoldFont) font = &uiBoldFont;
    if (!font && hasUiFont)     font = &uiFont;
    if (!font)                  return 0.f;

    sf::Text text;
    text.setFont(*font);
    text.setString(str);
    text.setCharacterSize(size);
    return text.getLocalBounds().width;
}

// ============================================================
//  drawPill -- small coloured badge (label inside a small box)
// ============================================================
void GUI::drawPill(float x, float y, const char* text,
                   sf::Color bgCol, sf::Color fgCol, bool mono)
{
    float tw  = measureTextWidth(text, 12, mono) + 10.f;
    float th  = 18.f;
    drawRoundedRect(x, y, tw, th, 4.f, bgCol, bgCol);
    drawText(text, x + 5.f, y + 2.f, 12, fgCol, mono);
}

// ============================================================
//  drawTreeNode -- circle with a label inside
// ============================================================
void GUI::drawTreeNode(float cx, float cy, float r,
                        const char* label, sf::Color fill, sf::Color textCol)
{
    // Draw filled circle using many tiny rectangles is expensive;
    // instead draw a small rectangle approximating a circle
    // We use sf::CircleShape which IS in SFML 2.6
    sf::CircleShape circle(r);
    circle.setOrigin(r, r);
    circle.setPosition(cx, cy);
    circle.setFillColor(fill);
    circle.setOutlineColor(COL_BORDER);
    circle.setOutlineThickness(1.5f);
    window.draw(circle);

    // Centre the text in the circle
    float tw = measureTextWidth(label, 11, true);
    drawText(label, cx - tw / 2.f, cy - 8.f, 11, textCol, true);
}

// ============================================================
//  drawTreeEdge -- line from (x1,y1) to (x2,y2)
//  SFML 2.6 has no line primitive; we use a thin rectangle
// ============================================================
void GUI::drawTreeEdge(float x1, float y1, float x2, float y2, sf::Color col)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.f) return;

    float angle = atan2f(dy, dx) * 180.f / 3.14159265f;

    sf::RectangleShape line(sf::Vector2f(len, 1.5f));
    line.setPosition(x1, y1);
    line.setRotation(angle);
    line.setFillColor(col);
    window.draw(line);
}

// ============================================================
//  drawHeader -- title bar with job counts and NOW RUNNING tag
// ============================================================
void GUI::drawHeader(const Scheduler& scheduler)
{
    // Dark band across the top
    drawRoundedRect(0, 0, WIN_W, TITLE_H, 0, COL_PANEL, COL_BORDER, 1.f);

    // App name
    drawText("ResourceOS", 16.f, 10.f, 20, COL_BLUE, false, true);
    drawText("Scheduler", 128.f, 10.f, 20, COL_TEXT, false, false);

    // Job counts
    char buf[64];
    snprintf(buf, sizeof(buf), "Total: %d", scheduler.getTotalJobs());
    drawText(buf, 300.f, 13.f, 14, COL_DIM);

    snprintf(buf, sizeof(buf), "Queued: %d", scheduler.getReadyQueueSize());
    drawText(buf, 400.f, 13.f, 14, COL_DIM);

    // NOW RUNNING / SYSTEM IDLE indicator on the right
    const char* lastId = scheduler.getRunningJobId();
    bool running = (lastId && lastId[0] != '\0');

    if (running)
    {
        drawText("LAST RUN:", WIN_W - 280.f, 8.f,  12, COL_DIM);
        drawText(lastId,      WIN_W - 280.f, 22.f, 14, COL_RUNNING, true, false);
    }
    else
    {
        // Green dot + SYSTEM IDLE
        sf::CircleShape dot(5.f);
        dot.setPosition(WIN_W - 180.f, 17.f);
        dot.setFillColor(COL_GREEN);
        window.draw(dot);
        drawText("SYSTEM IDLE", WIN_W - 165.f, 13.f, 14, COL_GREEN);
    }

    // Thin separator line at the bottom of the header
    sf::RectangleShape sep(sf::Vector2f((float)WIN_W, 1.f));
    sep.setPosition(0, TITLE_H - 1.f);
    sep.setFillColor(COL_BORDER);
    window.draw(sep);
}

// ============================================================
//  drawHardwareCards -- three resource bar cards
// ============================================================
void GUI::drawHardwareCards(const Scheduler& scheduler)
{
    int freeCPU = scheduler.getFreeCPU();
    int freeRAM = scheduler.getFreeRAM();
    int freeGPU = scheduler.getFreeGPU();

    // Calculate used percentages
    float usedCPU = animCPU;
    float usedRAM = animRAM;
    float usedGPU = animGPU;

    // Pulse effect: add a subtle brightness wave after a job runs
    float pulse = 0.f;
    if (pulseActive)
    {
        float elapsed = pulseClock.getElapsedTime().asSeconds();
        if (elapsed < 2.0f)
        {
            // Sine wave that fades over 2 seconds
            pulse = sinf(elapsed * 6.28f * 2.f) * (1.f - elapsed / 2.f) * 0.15f;
        }
        else
        {
            pulseActive = false;
        }
    }

    // Helper lambda is not allowed (no C++11 required), so use a local struct trick:
    // We'll just repeat the draw code three times with different data.

    // --- Card layout ---
    float cardW = (WIN_W - 32.f) / 3.f;
    float cardH = HW_H - 8.f;
    float cardY = HW_TOP + 4.f;

    struct CardData { const char* name; const char* unit; float used; int freeVal; int total; sf::Color col; };
    CardData cards[3] = {
        { "CPU",  "units",  usedCPU, freeCPU, 100, COL_BLUE   },
        { "RAM",  "GB",     usedRAM, freeRAM,  16, COL_PURPLE  },
        { "GPU",  "GB",     usedGPU, freeGPU,   8, COL_GREEN   }
    };

    for (int i = 0; i < 3; i++)
    {
        float cx = 8.f + i * (cardW + 8.f);

        // Card background
        drawRoundedRect(cx, cardY, cardW, cardH, 6.f, COL_PANEL, COL_BORDER, 1.f);

        // Label and free/total text
        char info[48];
        snprintf(info, sizeof(info), "%d / %d %s free", cards[i].freeVal, cards[i].total, cards[i].unit);
        drawText(cards[i].name, cx + 12.f, cardY + 8.f,  14, COL_TEXT, false, true);
        drawText(info,          cx + 12.f, cardY + 26.f, 11, COL_DIM);

        // Usage bar background (grey track)
        float barX = cx + 12.f;
        float barY = cardY + 48.f;
        float barW = cardW - 24.f;
        float barH = 10.f;
        drawRoundedRect(barX, barY, barW, barH, 4.f, COL_PANEL2, COL_BORDER, 1.f);

        // Usage bar fill -- colour changes as usage rises
        float fillW = barW * (cards[i].used + pulse);
        if (fillW < 0.f) fillW = 0.f;
        if (fillW > barW) fillW = barW;

        sf::Color barCol = cards[i].col;
        if (cards[i].used > 0.75f) barCol = COL_RED;
        else if (cards[i].used > 0.50f) barCol = COL_YELLOW;

        if (fillW > 1.f)
            drawRoundedRect(barX, barY, fillW, barH, 4.f, barCol, barCol);

        // Percentage text on the right
        char pct[8];
        snprintf(pct, sizeof(pct), "%d%%", (int)(cards[i].used * 100.f));
        drawText(pct, cx + cardW - 36.f, cardY + 46.f, 11, COL_DIM);
    }
}

// ============================================================
//  drawPipelineStrip -- shows the DSA stages as labelled boxes
// ============================================================
void GUI::drawPipelineStrip(const Scheduler& scheduler)
{
    // The five stages in our system
    const char* stages[5] = { "Graph (DAG)", "Topo Sort", "Min-Heap", "Scheduler", "Exec Log (DLL)" };

    // Decide which stage is active based on queue size and log
    int active = 0;
    if (scheduler.getReadyQueueSize() > 0)       active = 2; // heap has items
    if (scheduler.getRunningJobId()[0] != '\0')   active = 3; // just ran
    const DoublyLinkedList& log = scheduler.getExecutionLog();
    if (!log.isEmpty())                           active = 4; // log has entries

    float stageW = (WIN_W - 16.f) / 5.f;
    float sy = PIPE_TOP;
    float sh = PIPE_H;

    for (int i = 0; i < 5; i++)
    {
        float sx = 8.f + i * stageW;
        bool  on = (i == active);

        sf::Color bg = on ? COL_BLUE : COL_PANEL;
        sf::Color fg = on ? sf::Color::White : COL_DIM;

        drawRoundedRect(sx, sy, stageW - 4.f, sh, 4.f, bg, COL_BORDER, 1.f);
        float tw = measureTextWidth(stages[i], 11);
        drawText(stages[i], sx + (stageW - 4.f - tw) / 2.f, sy + 9.f, 11, fg);

        // Arrow between stages
        if (i < 4)
        {
            float ax = sx + stageW - 2.f;
            float ay = sy + sh / 2.f;
            drawText(">", ax, ay - 8.f, 12, COL_DIM);
        }
    }
}

// ============================================================
//  drawReadyQueuePanel -- left panel: MinHeap contents
// ============================================================
void GUI::drawReadyQueuePanel(const Scheduler& scheduler)
{
    float px = 8.f;
    float py = WORK_TOP;
    float pw = LEFT_W - 8.f;
    float ph = WORK_H;

    // Panel background
    drawRoundedRect(px, py, pw, ph, 6.f, COL_PANEL, COL_BORDER, 1.f);

    // Panel title
    drawText("Ready Queue", px + 12.f, py + 10.f, 14, COL_TEXT, false, true);
    drawText("MinHeap -- lowest priority number runs first",
             px + 12.f, py + 28.f, 11, COL_DIM);

    // Column headers
    float hy = py + 50.f;
    drawText("RANK", px + 12.f,  hy, 11, COL_DIM, true);
    drawText("ID",   px + 65.f,  hy, 11, COL_DIM, true);
    drawText("JOB NAME",  px + 110.f, hy, 11, COL_DIM, true);
    drawText("PRI", px + 320.f, hy, 11, COL_DIM, true);
    drawText("CPU", px + 360.f, hy, 11, COL_DIM, true);
    drawText("RAM", px + 400.f, hy, 11, COL_DIM, true);
    drawText("GPU", px + 440.f, hy, 11, COL_DIM, true);

    // Thin line under headers
    sf::RectangleShape hline(sf::Vector2f(pw - 24.f, 1.f));
    hline.setPosition(px + 12.f, hy + 16.f);
    hline.setFillColor(COL_BORDER);
    window.draw(hline);

    // Rows from the MinHeap
    const MinHeap& heap = scheduler.getReadyQueue();
    int count = heap.size();

    if (count == 0)
    {
        drawText("Queue is empty.  Add jobs or load the demo.",
                 px + 12.f, py + 90.f, 12, COL_DIM);
        return;
    }

    float rowY = hy + 24.f;
    float rowH = 30.f;
    int   show = count < 12 ? count : 12; // show at most 12 rows

    for (int i = 0; i < show; i++)
    {
        const HeapItem& item = heap.getItem(i);

        // Highlight the top (NEXT UP) job
        if (i == 0)
        {
            drawRoundedRect(px + 8.f, rowY - 2.f, pw - 16.f, rowH,
                            4.f, COL_PANEL2, COL_BORDER, 1.f);
        }

        char rankBuf[8], priBuf[8], cpuBuf[8], ramBuf[8], gpuBuf[8];
        snprintf(rankBuf, sizeof(rankBuf), "#%d", i + 1);
        snprintf(priBuf,  sizeof(priBuf),  "%d", item.priority);
        snprintf(cpuBuf,  sizeof(cpuBuf),  "%d", item.cpuNeeded);
        snprintf(ramBuf,  sizeof(ramBuf),  "%d", item.ramNeeded);
        snprintf(gpuBuf,  sizeof(gpuBuf),  "%d", item.gpuNeeded);

        sf::Color rowFg = (i == 0) ? COL_GOLD : COL_TEXT;

        drawText(rankBuf,       px + 12.f,  rowY + 6.f, 12, COL_DIM,  true);
        drawText(item.jobId,    px + 65.f,  rowY + 6.f, 12, rowFg,    true);
        drawText(item.jobName,  px + 110.f, rowY + 6.f, 12, COL_TEXT, false);
        drawText(priBuf,        px + 320.f, rowY + 6.f, 12, COL_PURPLE, true);
        drawText(cpuBuf,        px + 360.f, rowY + 6.f, 12, COL_BLUE,   true);
        drawText(ramBuf,        px + 400.f, rowY + 6.f, 12, COL_GREEN,  true);
        drawText(gpuBuf,        px + 440.f, rowY + 6.f, 12, COL_YELLOW, true);

        // "NEXT UP" badge on the first row
        if (i == 0)
        {
            drawPill(px + 476.f, rowY + 4.f, "NEXT UP", COL_GOLD,
                     sf::Color(20, 20, 20), false);
        }

        rowY += rowH;
    }

    if (count > 12)
    {
        char more[32];
        snprintf(more, sizeof(more), "+ %d more jobs not shown", count - 12);
        drawText(more, px + 12.f, rowY + 4.f, 11, COL_DIM);
    }
}

// ============================================================
//  drawRightPanel -- tab strip + tab content
// ============================================================
void GUI::drawRightPanel(const Scheduler& scheduler)
{
    float px = RIGHT_X;
    float py = WORK_TOP;
    float pw = RIGHT_W - 8.f;
    float ph = WORK_H;

    // Panel background
    drawRoundedRect(px, py, pw, ph, 6.f, COL_PANEL, COL_BORDER, 1.f);

    // ---- Tab strip ----
    const char* tabLabels[TAB_COUNT] = { "Log", "Heap", "BST", "Jobs" };
    float tw = pw / (float)TAB_COUNT;

    for (int i = 0; i < TAB_COUNT; i++)
    {
        float tx = px + i * tw;
        float ty = py + 2.f;

        bool active = (i == rightTab);
        sf::Color bg = active ? COL_BLUE : COL_PANEL2;
        sf::Color fg = active ? sf::Color::White : COL_DIM;

        drawRoundedRect(tx + 2.f, ty, tw - 4.f, 26.f, 4.f, bg, COL_BORDER, 1.f);

        float lw = measureTextWidth(tabLabels[i], 12, false, active);
        drawText(tabLabels[i],
                 tx + (tw - lw) / 2.f, ty + 6.f,
                 12, fg, false, active);

        // Update the tab hitbox arrays to match current panel position
        tabX[i] = tx;
        tabW[i] = tw;
        tabY = ty;
        tabH = 26.f;
    }

    // ---- Content area (below tab strip) ----
    float cy = py + 32.f;
    float ch = ph - 32.f;

    if (rightTab == TAB_LOG)
        drawExecutionLogContent(scheduler, px + 4.f, cy, pw - 8.f, ch);
    else if (rightTab == TAB_HEAP)
        drawHeapTreeContent(scheduler, px + 4.f, cy, pw - 8.f, ch);
    else if (rightTab == TAB_BST)
        drawBSTTreeContent(scheduler, px + 4.f, cy, pw - 8.f, ch);
    else if (rightTab == TAB_JOBS)
        drawJobsListContent(scheduler, px + 4.f, cy, pw - 8.f, ch);
}

// ============================================================
//  drawExecutionLogContent -- DLL history
// ============================================================
void GUI::drawExecutionLogContent(const Scheduler& scheduler,
                                   float x, float y, float w, float h)
{
    drawText("Execution History", x + 8.f, y + 6.f, 13, COL_TEXT, false, true);
    drawText("DoublyLinkedList -- newest entry at the top",
             x + 8.f, y + 22.f, 11, COL_DIM);

    const DoublyLinkedList& log = scheduler.getExecutionLog();

    if (log.isEmpty())
    {
        drawText("No jobs have been executed yet.", x + 8.f, y + 50.f, 12, COL_DIM);
        return;
    }

    // Column headers
    float hy = y + 44.f;
    drawText("ID",     x + 8.f,   hy, 11, COL_DIM, true);
    drawText("NAME",   x + 60.f,  hy, 11, COL_DIM, true);
    drawText("STATUS", x + 220.f, hy, 11, COL_DIM, true);
    drawText("CPU",    x + 300.f, hy, 11, COL_DIM, true);
    drawText("RAM",    x + 340.f, hy, 11, COL_DIM, true);

    sf::RectangleShape hline(sf::Vector2f(w - 16.f, 1.f));
    hline.setPosition(x + 8.f, hy + 16.f);
    hline.setFillColor(COL_BORDER);
    window.draw(hline);

    // Walk the DLL from head (newest to oldest visually)
    float rowY = hy + 24.f;
    DLLNode* node = log.getHead();
    int rows = 0;

    while (node && rowY < y + h - 20.f && rows < 12)
    {
        const LogEntry& e = node->entry;

        // Colour the status text
        sf::Color statusCol = COL_DIM;
        if (strcmp(e.status, "DONE") == 0)      statusCol = COL_GREEN;
        else if (strcmp(e.status, "FAILED") == 0) statusCol = COL_RED;

        char cpuBuf[8], ramBuf[8];
        snprintf(cpuBuf, sizeof(cpuBuf), "%d", e.cpuUsed);
        snprintf(ramBuf, sizeof(ramBuf), "%d", e.ramUsed);

        drawText(e.jobId,    x + 8.f,   rowY, 12, COL_BLUE,  true);
        drawText(e.jobName,  x + 60.f,  rowY, 12, COL_TEXT,  false);
        drawText(e.status,   x + 220.f, rowY, 12, statusCol, true);
        drawText(cpuBuf,     x + 300.f, rowY, 12, COL_DIM,   true);
        drawText(ramBuf,     x + 340.f, rowY, 12, COL_DIM,   true);

        rowY += 26.f;
        node = node->next;
        rows++;
    }
}

// ============================================================
//  drawHeapTreeContent -- MinHeap drawn as a binary tree
//
//  A MinHeap is stored in an array.  For any element at index i:
//    Left child  = 2*i + 1
//    Right child = 2*i + 2
//    Parent      = (i-1) / 2
//
//  We draw the array positions as circles connected by lines.
//  Level 0 (root) = 1 node
//  Level 1        = 2 nodes
//  Level 2        = 4 nodes  ...etc.
// ============================================================
void GUI::drawHeapTreeContent(const Scheduler& scheduler,
                               float x, float y, float w, float h)
{
    drawText("Min-Heap Tree", x + 8.f, y + 6.f, 13, COL_TEXT, false, true);
    drawText("Parent is always LOWER priority number than its children",
             x + 8.f, y + 22.f, 11, COL_DIM);

    const MinHeap& heap = scheduler.getReadyQueue();
    int n = heap.size();

    if (n == 0)
    {
        drawText("Heap is empty. Add jobs to see the tree.",
                 x + 8.f, y + 60.f, 12, COL_DIM);
        return;
    }

    // We will draw at most 15 nodes (4 levels) to keep it readable
    int maxShow = n < 15 ? n : 15;

    // Tree drawing area starts below the subtitle.
    // heapScrollY lets the user scroll down when the tree is taller than the panel.
    float treeTop  = y + 44.f - heapScrollY;
    float treeH    = h - 50.f;

    // Level heights: evenly divide treeH by number of levels
    // Level count for maxShow nodes:
    int levelCount = 0;
    int tmp = maxShow;
    int levelSize = 1;
    while (tmp > 0) { levelCount++; tmp -= levelSize; levelSize *= 2; }

    float levelH = treeH / (float)(levelCount + 1);
    float nodeR  = 20.f; // radius of each circle

    // Store node positions (cx, cy) so we can draw edges parent->child
    // Max nodes is 15, so a fixed array of 16 is fine
    float nodeCX[16] = {};
    float nodeCY[16] = {};

    // Draw nodes level by level
    int idx       = 0;
    float rowY    = treeTop + levelH * 0.5f;
    int   rowSize = 1;

    while (idx < maxShow)
    {
        // How many nodes are on this level?
        int onThisRow = rowSize;
        if (idx + onThisRow > maxShow) onThisRow = maxShow - idx;

        // Space them evenly across the width
        float slotW = w / (float)(rowSize + 1);

        for (int j = 0; j < onThisRow; j++)
        {
            int nodeIdx = idx + j;

            // Position the node
            // Which slot does this node occupy on this level?
            // It is the (j + (rowSize - onThisRow) + 1)-th slot from the left
            // but for a full heap just use j's position relative to rowSize
            float cx = x + slotW * (j + 1);
            float cy = rowY;

            nodeCX[nodeIdx] = cx;
            nodeCY[nodeIdx] = cy;

            // Draw edge to parent first (so the circle draws over it)
            if (nodeIdx > 0)
            {
                int parentIdx = (nodeIdx - 1) / 2;
                drawTreeEdge(nodeCX[parentIdx], nodeCY[parentIdx],
                             cx, cy, COL_BORDER);
            }

            // Colour the root node differently (it is the minimum)
            sf::Color fill = (nodeIdx == 0) ? COL_BLUE : COL_PANEL2;
            sf::Color fg   = (nodeIdx == 0) ? sf::Color::White : COL_TEXT;

            // Label is the job ID (short enough to fit in a circle)
            const HeapItem& item = heap.getItem(nodeIdx);

            // Draw the circle
            drawTreeNode(cx, cy, nodeR, item.jobId, fill, fg);

            // Draw priority number below the circle
            char priBuf[8];
            snprintf(priBuf, sizeof(priBuf), "P:%d", item.priority);
            float pw2 = measureTextWidth(priBuf, 10, true);
            drawText(priBuf, cx - pw2 / 2.f, cy + nodeR + 2.f, 10, COL_DIM, true);
        }

        idx     += onThisRow;
        rowY    += levelH;
        rowSize *= 2;
    }

    // ---- Scroll indicators ----
    if (heapScrollY > 0.f)
    {
        // UP arrow: user can scroll back up
        drawText("[  scroll up  ]", x + w / 2.f - 44.f, y + 36.f, 10, COL_DIM);
    }
    // Rough estimate: levelCount levels * levelH px
    float estHeapH = (float)levelCount * levelH;
    if (heapScrollY < estHeapH)
    {
        // DOWN arrow: more content below
        drawText("[  scroll down  ]", x + w / 2.f - 50.f, y + h - 30.f, 10, COL_DIM);
    }

    if (n > 15)
    {
        char more[48];
        snprintf(more, sizeof(more), "... %d more nodes not drawn (heap has %d total)", n - 15, n);
        drawText(more, x + 8.f, y + h - 16.f, 11, COL_DIM);
    }
}

// ============================================================
//  drawBSTSubtree -- recursive helper for BST tree drawing
//
//  cx, cy   : centre of the current node's circle
//  spread   : horizontal distance to the child's centre
//  levelH   : vertical distance between levels
//  panelX/Y/W/H : clipping bounds (we skip drawing if out of bounds)
// ============================================================
void GUI::drawBSTSubtree(BSTNode* node,
                          float cx, float cy,
                          float spread, float levelH,
                          int depth,
                          float panelX, float panelY, float panelW, float panelH)
{
    if (!node) return;
    if (depth > 5) return;      // stop at depth 5 to avoid clutter
    if (cy > panelY + panelH)   return; // below the panel
    // Horizontal clip: don't draw nodes that fall outside the panel left/right
    if (cx < panelX + 20.f || cx > panelX + panelW - 20.f) return;

    float nodeR = 20.f;

    // Draw left child edge + subtree
    if (node->left)
    {
        float childX = cx - spread;
        float childY = cy + levelH;
        drawTreeEdge(cx, cy, childX, childY, COL_BORDER);
        drawBSTSubtree(node->left, childX, childY,
                       spread * 0.5f, levelH, depth + 1,
                       panelX, panelY, panelW, panelH);
    }

    // Draw right child edge + subtree
    if (node->right)
    {
        float childX = cx + spread;
        float childY = cy + levelH;
        drawTreeEdge(cx, cy, childX, childY, COL_BORDER);
        drawBSTSubtree(node->right, childX, childY,
                       spread * 0.5f, levelH, depth + 1,
                       panelX, panelY, panelW, panelH);
    }

    // Draw the current node circle (drawn after edges so it sits on top)
    sf::Color fill = (depth == 0) ? COL_PURPLE : COL_PANEL2;
    sf::Color fg   = (depth == 0) ? sf::Color::White : COL_TEXT;
    drawTreeNode(cx, cy, nodeR, node->jobId, fill, fg);

    // Draw priority below the circle
    char priBuf[8];
    snprintf(priBuf, sizeof(priBuf), "P:%d", node->priority);
    float tw = measureTextWidth(priBuf, 10, true);
    drawText(priBuf, cx - tw / 2.f, cy + nodeR + 2.f, 10, COL_DIM, true);
}

// ============================================================
//  drawBSTTreeContent -- show the BST as a node diagram
// ============================================================
void GUI::drawBSTTreeContent(const Scheduler& scheduler,
                              float x, float y, float w, float h)
{
    drawText("BST Job Lookup", x + 8.f, y + 6.f, 13, COL_TEXT, false, true);
    drawText("Nodes ordered by Job ID (left < root < right)",
             x + 8.f, y + 22.f, 11, COL_DIM);

    BST& bst = const_cast<Scheduler&>(scheduler).getBST();
    BSTNode* root = bst.getRoot();

    if (!root)
    {
        drawText("BST is empty. Add jobs to see the tree.",
                 x + 8.f, y + 60.f, 12, COL_DIM);
        return;
    }

    // Start root at the top-centre of the content area.
    // bstScrollY lets the user scroll down when the tree is taller than the panel.
    float treeTop = y + 48.f - bstScrollY;
    float rootCX  = x + w / 2.f;
    float rootCY  = treeTop + 24.f;
    float spread  = w * 0.20f;   // initial horizontal spread (reduced to prevent overflow)
    float levelH  = 70.f;        // vertical gap between levels

    drawBSTSubtree(root, rootCX, rootCY, spread, levelH, 0, x, y, w, h);

    // ---- Scroll indicators ----
    // Show a down-arrow hint when the tree is scrollable
    if (bstScrollY > 0.f)
    {
        // UP arrow: user can scroll back up
        drawText("[  scroll up  ]", x + w / 2.f - 44.f, y + 36.f, 10, COL_DIM);
    }
    // Rough estimate: 6 levels * 70px = 420px tree height
    float estTreeH = 6.f * levelH;
    if (bstScrollY < estTreeH)
    {
        // DOWN arrow: more content below
        drawText("[  scroll down  ]", x + w / 2.f - 50.f, y + h - 30.f, 10, COL_DIM);
    }

    // Caption at the very bottom
    drawText("Purple = root   |   Left subtree ID < root ID   |   Right subtree ID > root ID",
             x + 8.f, y + h - 16.f, 10, COL_DIM);
}

// ============================================================
//  drawJobsListContent -- all queued jobs sorted by priority
// ============================================================
void GUI::drawJobsListContent(const Scheduler& scheduler,
                               float x, float y, float w, float h)
{
    drawText("All Queued Jobs", x + 8.f, y + 6.f, 13, COL_TEXT, false, true);
    drawText("Sorted by priority (lowest number = runs first)",
             x + 8.f, y + 22.f, 11, COL_DIM);

    const MinHeap& heap = scheduler.getReadyQueue();
    int n = heap.size();

    if (n == 0)
    {
        drawText("No jobs in the queue. Add jobs or load the demo.",
                 x + 8.f, y + 60.f, 12, COL_DIM);
        return;
    }

    // Column headers
    float hy = y + 44.f;
    drawText("PRI",   x + 8.f,   hy, 11, COL_DIM, true);
    drawText("ID",    x + 44.f,  hy, 11, COL_DIM, true);
    drawText("NAME",  x + 95.f,  hy, 11, COL_DIM, true);
    drawText("CPU",   x + 268.f, hy, 11, COL_DIM, true);
    drawText("RAM",   x + 308.f, hy, 11, COL_DIM, true);
    drawText("GPU",   x + 348.f, hy, 11, COL_DIM, true);

    sf::RectangleShape hline(sf::Vector2f(w - 16.f, 1.f));
    hline.setPosition(x + 8.f, hy + 16.f);
    hline.setFillColor(COL_BORDER);
    window.draw(hline);

    float rowY = hy + 26.f;
    int   show = n < 14 ? n : 14;

    // The MinHeap array is heap-ordered (not fully sorted), but
    // priority order is roughly correct at the top.
    // We display items in array order (index 0 = minimum priority = runs first).
    for (int i = 0; i < show; i++)
    {
        const HeapItem& item = heap.getItem(i);

        char priBuf[8], cpuBuf[8], ramBuf[8], gpuBuf[8];
        snprintf(priBuf, sizeof(priBuf), "P%d", item.priority);
        snprintf(cpuBuf, sizeof(cpuBuf), "%d",  item.cpuNeeded);
        snprintf(ramBuf, sizeof(ramBuf), "%d",  item.ramNeeded);
        snprintf(gpuBuf, sizeof(gpuBuf), "%d",  item.gpuNeeded);

        // Colour-code by priority level
        sf::Color priCol = COL_GREEN;
        if (item.priority == 2) priCol = COL_BLUE;
        if (item.priority == 3) priCol = COL_YELLOW;
        if (item.priority >= 4) priCol = COL_RED;

        // Highlight the top job
        if (i == 0)
        {
            drawRoundedRect(x + 4.f, rowY - 2.f, w - 8.f, 24.f,
                            3.f, COL_PANEL2, COL_BORDER, 1.f);
        }

        drawPill(x + 8.f, rowY, priBuf, priCol, sf::Color(10, 10, 10), true);

        drawText(item.jobId,   x + 44.f,  rowY + 4.f, 12, COL_BLUE,  true);
        drawText(item.jobName, x + 95.f,  rowY + 4.f, 12, COL_TEXT,  false);
        drawText(cpuBuf,       x + 268.f, rowY + 4.f, 12, COL_DIM,   true);
        drawText(ramBuf,       x + 308.f, rowY + 4.f, 12, COL_DIM,   true);
        drawText(gpuBuf,       x + 348.f, rowY + 4.f, 12, COL_DIM,   true);

        rowY += 28.f;
    }

    if (n > 14)
    {
        char more[32];
        snprintf(more, sizeof(more), "... and %d more", n - 14);
        drawText(more, x + 8.f, rowY + 4.f, 11, COL_DIM);
    }

    // Legend at the bottom
    drawText("P1=Green  P2=Blue  P3=Yellow  P4+=Red",
             x + 8.f, y + h - 16.f, 10, COL_DIM);
}

// ============================================================
//  drawFooter -- legend + buttons
// ============================================================
void GUI::drawFooter(const Scheduler& scheduler)
{
    // Footer background
    drawRoundedRect(0, FOOT_TOP, (float)WIN_W, (float)(WIN_H - (int)FOOT_TOP),
                    0, COL_PANEL, COL_BORDER, 1.f);

    // Keyboard shortcuts
    drawText("R=Run  U=Undo  D=Demo  T=Tab  M=Theme  Esc=Close",
             12.f, FOOT_TOP + 8.f, 11, COL_DIM);

    // Mode label on the right
    drawText(darkMode ? "Dark Mode" : "Light Mode",
             WIN_W - 100.f, FOOT_TOP + 8.f, 11, COL_DIM);

    // Draw all 6 buttons
    for (int i = 0; i < GUI_BTN_COUNT; i++)
    {
        GUIButton& b = buttons[i];

        sf::Color bg = b.hovered ? COL_BTN_HOV : COL_BTN_IDLE;
        if (b.primary) bg = b.hovered ? COL_BTN_HOV : COL_BTN_PRI;

        drawRoundedRect(b.x, b.y, b.w, b.h, 4.f, bg, COL_BORDER, 1.f);

        float lw = measureTextWidth(b.label, 12, false, b.primary);
        drawText(b.label,
                 b.x + (b.w - lw) / 2.f, b.y + 8.f,
                 12, b.primary ? sf::Color::White : COL_TEXT,
                 false, b.primary);
    }

    // Status line at the very bottom
    char status[80];
    snprintf(status, sizeof(status),
             "CPU %d%%  |  RAM %d%%  |  GPU %d%%  |  Jobs in queue: %d",
             (int)((1.f - (float)scheduler.getFreeCPU() / 100.f) * 100.f),
             (int)((1.f - (float)scheduler.getFreeRAM() / 16.f)  * 100.f),
             (int)((1.f - (float)scheduler.getFreeGPU() / 8.f)   * 100.f),
             scheduler.getReadyQueueSize());
    float sw = measureTextWidth(status, 11);
    drawText(status, (WIN_W - sw) / 2.f, FOOT_TOP + 100.f, 11, COL_DIM);
}

// ============================================================
//  drawToast -- temporary feedback banner centred on screen
// ============================================================
void GUI::drawToast()
{
    if (!toastActive) return;

    float elapsed  = toastClock.getElapsedTime().asSeconds();
    float duration = 2.5f;

    if (elapsed > duration)
    {
        toastActive = false;
        return;
    }

    // Calculate alpha: full for the first 2s, fades out in the last 0.5s
    float alpha = 1.f;
    if (elapsed > duration - 0.5f)
        alpha = (duration - elapsed) / 0.5f;

    sf::Uint8 a = (sf::Uint8)(alpha * 230.f);

    // Semi-transparent background banner
    float tw   = measureTextWidth(toastMsg, 15) + 40.f;
    float th   = 36.f;
    float tx   = (WIN_W - tw) / 2.f;
    float ty   = WIN_H - 100.f;

    sf::Color bg(30, 30, 40, a);
    sf::Color fg(toastColor.r, toastColor.g, toastColor.b, a);

    drawRoundedRect(tx, ty, tw, th, 6.f, bg, fg, 2.f);

    sf::Color textFg(COL_TEXT.r, COL_TEXT.g, COL_TEXT.b, a);
    drawText(toastMsg, tx + 20.f, ty + 9.f, 15, textFg);
}
