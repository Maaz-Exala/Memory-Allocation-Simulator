#include "MemorySimulator.h"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <string>

namespace {

constexpr int width = 1000;
constexpr int height = 700;
constexpr int rowHeight = 27;
constexpr int visibleRows = 5;

constexpr Rectangle memoryCard{32, 102, 936, 198};
constexpr Rectangle memoryBar{52, 152, 896, 54};
constexpr Rectangle controls{32, 316, 936, 78};
constexpr Rectangle blockCard{32, 410, 568, 230};
constexpr Rectangle queueCard{616, 410, 352, 230};
constexpr Rectangle blockRows{52, 481, 528, rowHeight * visibleRows};
constexpr Rectangle queueRows{636, 481, 312, rowHeight * visibleRows};
constexpr Rectangle sizeField{52, 346, 110, 34};
constexpr Rectangle allocateButton{176, 346, 118, 34};
constexpr Rectangle freeButton{807, 346, 141, 34};
constexpr Rectangle resetButton{850, 36, 118, 36};

constexpr Color background{13, 20, 31, 255};
constexpr Color surface{23, 34, 49, 255};
constexpr Color border{53, 71, 92, 255};
constexpr Color text{238, 245, 252, 255};
constexpr Color muted{171, 190, 211, 255};
constexpr Color teal{91, 223, 198, 255};
constexpr Color amber{255, 193, 113, 255};
constexpr Color freeColor{53, 72, 94, 255};
constexpr Color selectedColor{38, 69, 81, 255};
constexpr std::array<Color, 5> programColors{{
    {91, 223, 198, 255}, {129, 172, 249, 255}, {193, 161, 247, 255},
    {118, 207, 252, 255}, {146, 218, 148, 255}
}};

Font regularFont;
Font boldFont;

std::string programName(ProgramId id) {
    return "P" + std::to_string(id);
}

Color blockColor(ProgramId id) {
    return id == 0 ? freeColor : programColors[(id - 1) % programColors.size()];
}

void label(const std::string& value, float x, float y, float size, Color color = text,
           bool bold = false) {
    DrawTextEx(bold ? boldFont : regularFont, value.c_str(), {x, y}, size, 0.5f, color);
}

void card(Rectangle area) {
    DrawRectangleRounded(area, 0.11f, 8, surface);
    DrawRectangleRoundedLinesEx(area, 0.11f, 8, 1, border);
}

void button(Rectangle area, const char* value, Color fill, Color ink, bool enabled = true) {
    if (enabled && CheckCollisionPointRec(GetMousePosition(), area)) {
        fill = ColorBrightness(fill, 0.18f);
    }
    DrawRectangleRounded(area, 0.28f, 8, fill);
    const float labelWidth = MeasureTextEx(boldFont, value, 17, 0.5f).x;
    label(value, area.x + (area.width - labelWidth) / 2, area.y + 7, 17, ink, true);
}

Rectangle segment(const MemoryBlock& block) {
    const float unit = memoryBar.width / MemorySimulator::capacity;
    return {memoryBar.x + block.start * unit, memoryBar.y, block.size * unit, memoryBar.height};
}

class SimulatorWindow {
public:
    void update();
    void draw() const;

private:
    MemorySimulator simulator;
    std::string sizeInput;
    std::string status = "Enter a size from 1 to 100 to allocate memory.";
    ProgramId selected = 0;
    bool editingSize = true;
    int blockOffset = 0;
    int queueOffset = 0;
    int blockCount = 0;
    int queueCount = 0;

    void allocate();
    void releaseSelected();
    void selectBlock(Vector2 mouse);
    void drawMemory() const;
    void drawBlocks() const;
    void drawQueue() const;
};

void SimulatorWindow::allocate() {
    int size = 0;
    const char* end = sizeInput.data() + sizeInput.size();
    const auto parsed = std::from_chars(sizeInput.data(), end, size);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        size = 0;
    }
    const bool hadWaiting = simulator.waiting() != nullptr;
    const AllocationResult result = simulator.request(size);
    if (result.programId == 0) {
        status = "Enter a whole number from 1 to 100.";
        editingSize = true;
        return;
    }

    const std::string name = programName(result.programId);
    if (result.allocated) {
        status = name + " allocated " + std::to_string(size) + " units using First Fit.";
    } else if (hadWaiting) {
        status = name + " joined the queue behind earlier requests.";
    } else if (simulator.stats().freeUnits >= size) {
        status = name + " is waiting. External fragmentation split the available space.";
    } else {
        status = name + " is waiting for more free memory.";
    }
    sizeInput.clear();
    editingSize = true;
}

void SimulatorWindow::releaseSelected() {
    const int admitted = simulator.release(selected);
    if (admitted < 0) {
        return;
    }
    status = programName(selected) + " freed.";
    if (admitted > 0) {
        status += " Allocated " + std::to_string(admitted);
        status += admitted == 1 ? " waiting request." : " waiting requests.";
    }
    selected = 0;
}

void SimulatorWindow::selectBlock(Vector2 mouse) {
    int index = 0;
    for (const MemoryBlock* block = simulator.blocks(); block; block = block->next, ++index) {
        const int row = index - blockOffset;
        const Rectangle rowArea{blockRows.x, blockRows.y + row * rowHeight,
                                 blockRows.width, rowHeight};
        if (CheckCollisionPointRec(mouse, segment(*block)) ||
            (row >= 0 && row < visibleRows && CheckCollisionPointRec(mouse, rowArea))) {
            selected = block->programId;
            return;
        }
    }
}

void SimulatorWindow::update() {
    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        editingSize = CheckCollisionPointRec(mouse, sizeField);
        if (CheckCollisionPointRec(mouse, allocateButton)) {
            allocate();
        } else if (CheckCollisionPointRec(mouse, freeButton)) {
            releaseSelected();
        } else if (CheckCollisionPointRec(mouse, resetButton)) {
            simulator.reset();
            selected = 0;
            blockOffset = queueOffset = 0;
            sizeInput.clear();
            status = "Reset to one free block of 100 units.";
            editingSize = true;
        } else {
            selectBlock(mouse);
        }
    }

    if (editingSize) {
        for (int key = GetCharPressed(); key != 0; key = GetCharPressed()) {
            const bool digit = key >= '0' && key <= '9';
            const bool minus = key == '-' && sizeInput.empty();
            if ((digit || minus) && sizeInput.size() < 6) {
                sizeInput += static_cast<char>(key);
            }
        }
        // Read queued key presses so even a quick tap is handled.
        for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed()) {
            if (key == KEY_BACKSPACE && !sizeInput.empty()) {
                sizeInput.pop_back();
            } else if (key == KEY_ENTER || key == KEY_KP_ENTER) {
                allocate();
                break;
            }
        }
    }

    blockCount = 0;
    for (const MemoryBlock* block = simulator.blocks(); block; block = block->next) {
        ++blockCount;
    }
    queueCount = 0;
    for (const MemoryRequest* request = simulator.waiting(); request; request = request->next) {
        ++queueCount;
    }

    const int wheel = static_cast<int>(GetMouseWheelMove());
    if (CheckCollisionPointRec(mouse, blockCard)) {
        blockOffset -= wheel;
    }
    if (CheckCollisionPointRec(mouse, queueCard)) {
        queueOffset -= wheel;
    }
    blockOffset = std::clamp(blockOffset, 0, std::max(0, blockCount - visibleRows));
    queueOffset = std::clamp(queueOffset, 0, std::max(0, queueCount - visibleRows));
}

void SimulatorWindow::drawMemory() const {
    card(memoryCard);
    label("Memory map", 52, 115, 23, text, true);
    DrawRectangle(758, 123, 12, 12, teal);
    label("Allocated", 778, 119, 16, muted);
    DrawRectangle(875, 123, 12, 12, freeColor);
    label("Free", 895, 119, 16, muted);

    for (const MemoryBlock* block = simulator.blocks(); block; block = block->next) {
        Rectangle area = segment(*block);
        area.width -= 2;
        DrawRectangleRec(area, blockColor(block->programId));
        if (selected != 0 && block->programId == selected) {
            DrawRectangleLinesEx(area, 3, text);
        }
        const std::string name = block->programId == 0 ? "Free" : programName(block->programId);
        const std::string details = name + "  /  " + std::to_string(block->size);
        const float detailsWidth = MeasureTextEx(boldFont, details.c_str(), 17, 0.5f).x;
        if (detailsWidth + 10 <= area.width) {
            label(details, area.x + (area.width - detailsWidth) / 2, area.y + 17,
                  17, block->programId == 0 ? text : background, true);
        }
    }

    for (int address = 0; address <= MemorySimulator::capacity; address += 10) {
        const float x = memoryBar.x + (memoryBar.width - 2) * address / MemorySimulator::capacity;
        DrawLineEx({x, 211}, {x, 217}, 1, border);
        label(std::to_string(address), x - (address == MemorySimulator::capacity ? 23 : 0),
              219, 14, muted);
    }

    const MemoryStats stats = simulator.stats();
    DrawLine(52, 245, 948, 245, border);
    label("Used", 52, 256, 16, muted);
    label(std::to_string(MemorySimulator::capacity - stats.freeUnits) + " / 100", 112, 251, 23, teal, true);
    label("Total free", 340, 256, 16, muted);
    label(std::to_string(stats.freeUnits) + " units", 431, 251, 23, text, true);
    label("Largest free block", 638, 256, 16, muted);
    label(std::to_string(stats.largestFreeBlock) + " units", 787, 251, 23, text, true);
}

void SimulatorWindow::drawBlocks() const {
    card(blockCard);
    label("Memory blocks", 52, 423, 22, text, true);
    label("Program", 77, 456, 15, muted);
    label("Address range", 267, 456, 15, muted);
    label("Size", 463, 456, 15, muted);

    int index = 0;
    for (const MemoryBlock* block = simulator.blocks(); block; block = block->next, ++index) {
        const int row = index - blockOffset;
        if (row >= visibleRows) {
            break;
        }
        if (row < 0) {
            continue;
        }
        const float y = blockRows.y + row * rowHeight;
        if (selected != 0 && selected == block->programId) {
            DrawRectangleRec({blockRows.x, y, blockRows.width, rowHeight}, selectedColor);
        }
        DrawLine(52, static_cast<int>(y), 580, static_cast<int>(y), border);
        DrawRectangleRec({58, y + 9, 10, 10}, blockColor(block->programId));
        label(block->programId == 0 ? "Free" : programName(block->programId), 77, y + 3, 16);
        label(std::to_string(block->start) + " - " + std::to_string(block->start + block->size - 1),
              267, y + 3, 16, muted);
        label(std::to_string(block->size) + " units", 463, y + 3, 16, muted);
    }
    if (blockCount > visibleRows) {
        label("Scroll for more blocks", 52, 618, 14, muted);
    }
}

void SimulatorWindow::drawQueue() const {
    card(queueCard);
    label("Waiting requests", 636, 423, 22, text, true);
    label(std::to_string(queueCount) + " waiting", 838, 428, 15, amber);
    const MemoryRequest* request = simulator.waiting();
    if (request == nullptr) {
        label("Queue is empty", 636, 481, 19, muted);
        return;
    }

    const MemoryStats stats = simulator.stats();
    const char* reason = stats.freeUnits >= request->size
        ? "Front is blocked by fragmentation"
        : "Front needs more free memory";
    label(reason, 636, 456, 15, amber);
    int index = 0;
    for (; request; request = request->next, ++index) {
        const int row = index - queueOffset;
        if (row >= visibleRows) {
            break;
        }
        if (row < 0) {
            continue;
        }
        const float y = queueRows.y + row * rowHeight;
        DrawLine(636, static_cast<int>(y), 948, static_cast<int>(y), border);
        label(index == 0 ? "Front" : "#" + std::to_string(index + 1), 636, y + 3, 16, amber);
        label(programName(request->programId), 714, y + 3, 16);
        label(std::to_string(request->size) + " units", 872, y + 3, 16, muted);
    }
    if (queueCount > visibleRows) {
        label("Scroll for more requests", 636, 618, 14, muted);
    }
}

void SimulatorWindow::draw() const {
    ClearBackground(background);
    label("Memory Allocation Simulator", 32, 22, 34, text, true);
    label("First Fit  /  100 simulated memory units", 33, 65, 18, muted);
    button(resetButton, "Reset", border, text);

    drawMemory();
    card(controls);
    label("Request size", 52, 323, 16, muted);
    DrawRectangleRec(sizeField, background);
    DrawRectangleLinesEx(sizeField, 1, editingSize ? teal : border);
    label(sizeInput.empty() ? "1-100" : sizeInput, 64, 351, 20, sizeInput.empty() ? muted : text);
    button(allocateButton, "Allocate", teal, background);
    label(selected == 0 ? "Select an allocated block to free it." : "Selected  " + programName(selected),
          565, 353, 16, selected == 0 ? muted : teal);
    button(freeButton, "Free selected", selected == 0 ? surface : border, muted, selected != 0);

    drawBlocks();
    drawQueue();
    DrawRectangle(32, 654, 936, 29, surface);
    DrawRectangle(32, 654, 3, 29, teal);
    label(status, 45, 657, 17, text);
}

Font loadFont(const char* path) {
    if (FileExists(path)) {
        Font font = LoadFontEx(path, 40, nullptr, 0);
        if (font.texture.id != 0) {
            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
            return font;
        }
    }
    return GetFontDefault();
}

} // namespace

int main() {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(width, height, "Memory Allocation Simulator");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);
    regularFont = loadFont("C:/Windows/Fonts/segoeui.ttf");
    boldFont = loadFont("C:/Windows/Fonts/segoeuib.ttf");

    SimulatorWindow window;
    while (!WindowShouldClose()) {
        window.update();
        BeginDrawing();
        window.draw();
        EndDrawing();
    }

    if (regularFont.texture.id != GetFontDefault().texture.id) {
        UnloadFont(regularFont);
    }
    if (boldFont.texture.id != GetFontDefault().texture.id) {
        UnloadFont(boldFont);
    }
    CloseWindow();
    return 0;
}
