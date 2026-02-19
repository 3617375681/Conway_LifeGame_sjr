// GridView.cpp
// 文件说明：Grid 视图实现。
// 负责：世界坐标与屏幕坐标转换、单元格与网格绘制、鼠标交互（点击/拖动/选择）、
//       以及预览(pattern preview) 的显示与放置逻辑。
#include "GridView.h"
#include <algorithm>
#include <cmath>

// 构造：初始化视图参数与默认样式，准备顶点数组缓存
GridView::GridView(std::shared_ptr<CellWorld> world, const sf::Vector2f& pos, const sf::Vector2f& size)
    : world(world), position(pos), size(size), cellSize(10.0f), zoomLevel(1.0f),
    offset(0.0f, 0.0f), isSelecting(false), isDragging(false), useTexture(false),
    needsUpdateCells(true), lastKnownGeneration(-1), previewActive(false),
    rainbowMode(false), alivePalette() {

    gridLines.setPrimitiveType(sf::Lines);
    cells.setPrimitiveType(sf::Quads);

    deadCellColor = sf::Color(20, 20, 20);
    aliveCellColor = sf::Color(0, 255, 0);
    gridLineColor = sf::Color(50, 50, 50);
    selectionColor = sf::Color(255, 255, 0, 100);

    selectionRect.setFillColor(sf::Color::Transparent);
    selectionRect.setOutlineColor(selectionColor);
    selectionRect.setOutlineThickness(1.0f);

    lastMousePos = sf::Vector2f(-1.0f, -1.0f);

    if (world) lastKnownGeneration = world->getGeneration();

    updateGridLines();
    updateCells();
}

// 设置新的 world 指针，并触发重建缓存
void GridView::setWorld(std::shared_ptr<CellWorld> w) {
    world = w;
    lastKnownGeneration = world ? world->getGeneration() : -1;
    needsUpdateCells = true;
    updateCells();
}

// 设置视图左上角位置（像素坐标），影响网格线与单元格绘制位置
void GridView::setPosition(const sf::Vector2f& pos) {
    position = pos;
    updateGridLines();
    updateCells();
}

// 设置视图像素尺寸（宽高），会更新可见范围
void GridView::setSize(const sf::Vector2f& s) {
    size = s;
    updateGridLines();
    updateCells();
}

// 设置单元格像素大小并约束到合理区间，影响缩放级别
void GridView::setCellSize(float s) {
    cellSize = std::max(2.0f, std::min(s, 50.0f));
    updateGridLines();
    updateCells();
}

// 设置活细胞调色板（用于彩虹模式）
void GridView::setAlivePalette(const std::vector<sf::Color>& palette) {
    alivePalette = palette;
    needsUpdateCells = true;
}

// 启用或禁用彩虹上色模式
void GridView::setRainbowMode(bool enabled) {
    rainbowMode = enabled;
    needsUpdateCells = true;
}

// 设置网格与单元格颜色（调用后关闭彩虹模式）
void GridView::setColors(const sf::Color& deadColor, const sf::Color& aliveColor, const sf::Color& gridColor) {
    deadCellColor = deadColor;
    aliveCellColor = aliveColor;
    gridLineColor = gridColor;
    // 一般调用 setColors 表示使用单色活细胞
    rainbowMode = false;
    needsUpdateCells = true;
    updateGridLines();
}

// 缩放：以鼠标屏幕位置为锚点调整 cellSize，同时更新 offset 以保持视点稳定
void GridView::zoom(float factor, const sf::Vector2f& mousePos) {
    float oldCellSize = cellSize;
    cellSize *= factor;
    cellSize = std::max(2.0f, std::min(cellSize, 50.0f));
    // 根据旧/新 cellSize 调整 offset，使鼠标位置前后对应的世界位置尽量不变
    offset.x += (mousePos.x - position.x) * (1.0f / oldCellSize - 1.0f / cellSize);
    offset.y += (mousePos.y - position.y) * (1.0f / oldCellSize - 1.0f / cellSize);
    zoomLevel = cellSize / 10.0f;
    updateGridLines();
    updateCells();
}

// 平移视图：像素增量转换为 world 偏移（与拖拽方向直观对应）
void GridView::pan(const sf::Vector2f& delta) { 
    offset.x -= delta.x / cellSize;
    offset.y -= delta.y / cellSize;
    updateGridLines();
    updateCells();
}

// 重置视图到默认缩放与偏移
void GridView::resetView() {
    cellSize = 10.0f;
    zoomLevel = 1.0f;
    offset = sf::Vector2f(0.0f, 0.0f);
    updateGridLines();
    updateCells();
}

// 世界坐标（列col, 行row） -> 屏幕像素位置（返回单元格左上角）
sf::Vector2f GridView::worldToScreen(int col, int row) const {
    float screenX = position.x + (col - offset.x) * cellSize;
    float screenY = position.y + (row - offset.y) * cellSize;
    return sf::Vector2f(screenX, screenY);
}

// 屏幕像素 -> 世界坐标（返回 pair<col, row>）
// 返回值顺序与 Grid/CellWorld 使用习惯一致：first = 列，second = 行
std::pair<int, int> GridView::screenToWorld(float x, float y) const {
    int worldCol = static_cast<int>((x - position.x) / cellSize + offset.x);
    int worldRow = static_cast<int>((y - position.y) / cellSize + offset.y);
    return std::make_pair(worldCol, worldRow);
}

// 开始框选：记录起始单元并初始化选区矩形（基于单元格边界）
void GridView::startSelection(const sf::Vector2f& screenPos) {
    if (!world) return;
    auto worldPos = screenToWorld(screenPos.x, screenPos.y);
    // selectionStart 保存为 (col,row) 的浮点表示
    selectionStart = sf::Vector2f(static_cast<float>(worldPos.first),
        static_cast<float>(worldPos.second));
    selectionEnd = selectionStart;
    isSelecting = true;
    sf::Vector2f startScreen = worldToScreen(worldPos.first, worldPos.second);
    selectionRect.setPosition(startScreen);
    selectionRect.setSize(sf::Vector2f(0, 0));
}

// 更新选区：根据当前鼠标位置计算选区矩形（包含完整单元格）
void GridView::updateSelection(const sf::Vector2f& screenPos) {
    if (!isSelecting || !world) return;
    auto worldPos = screenToWorld(screenPos.x, screenPos.y);
    selectionEnd = sf::Vector2f(static_cast<float>(worldPos.first),
        static_cast<float>(worldPos.second));
    int startCol = static_cast<int>(std::min(selectionStart.x, selectionEnd.x));
    int startRow = static_cast<int>(std::min(selectionStart.y, selectionEnd.y));
    int endCol = static_cast<int>(std::max(selectionStart.x, selectionEnd.x));
    int endRow = static_cast<int>(std::max(selectionStart.y, selectionEnd.y));
    sf::Vector2f startScreen = worldToScreen(startCol, startRow);
    sf::Vector2f endScreen = worldToScreen(endCol + 1, endRow + 1);
    selectionRect.setPosition(startScreen);
    selectionRect.setSize(endScreen - startScreen);
}

// 结束选区（保留选区数据，主要用于外部读取）
void GridView::endSelection() {
    isSelecting = false;
}

// 获取选区的起止列/行（返回顺序：startCol, startRow, endCol, endRow）
void GridView::getSelectedRegion(int& startCol, int& startRow, int& endCol, int& endRow) const {
    startCol = static_cast<int>(std::min(selectionStart.x, selectionEnd.x));
    startRow = static_cast<int>(std::min(selectionStart.y, selectionEnd.y));
    endCol = static_cast<int>(std::max(selectionStart.x, selectionEnd.x));
    endRow = static_cast<int>(std::max(selectionStart.y, selectionEnd.y));
}

// 清除选区视觉效果
void GridView::clearSelection() {
    isSelecting = false;
    selectionRect.setSize(sf::Vector2f(0, 0));
}

// 处理鼠标点击：用于单元切换、右键清除、以及 Shift+右键 开始框选
// 参数 mousePos 为屏幕像素坐标
void GridView::handleMouseClick(const sf::Vector2f& mousePos, bool leftClick, bool rightClick) {
    if (!world) return;
    if (mousePos.x < position.x || mousePos.x > position.x + size.x ||
        mousePos.y < position.y || mousePos.y > position.y + size.y) {
        return;
    }
    auto worldPos = screenToWorld(mousePos.x, mousePos.y);
    int col = worldPos.first;
    int row = worldPos.second;
    int rows = world->getHeight();
    int cols = world->getWidth();
    if (row >= 0 && row < rows && col >= 0 && col < cols) {
        if (leftClick) {
            // 左键切换单元状态
            world->toggleCell(row, col);
            needsUpdateCells = true;
            lastKnownGeneration = world->getGeneration();
            lastMousePos = mousePos;
        } else if (rightClick) {
            // Shift + 右键 开始框选
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::RShift)) {
                startSelection(mousePos);
            } else {
                // 右键清除当前单元
                world->setCell(row, col, false);
                needsUpdateCells = true;
                lastKnownGeneration = world->getGeneration();
                lastMousePos = mousePos;
            }
        }
    }
}

// Bresenham 直线绘制辅助：在世界坐标系上按行/列设置状态
// 参数顺序示例：bresenhamLineSetState(world, r0, c0, r1, c1, state)
static void bresenhamLineSetState(std::shared_ptr<CellWorld> world, int r0, int c0, int r1, int c1, bool state) {
    int cols = world->getWidth();
    int rows = world->getHeight();
    int dx = std::abs(c1 - c0), sx = c0 < c1 ? 1 : -1;
    int dy = -std::abs(r1 - r0), sy = r0 < r1 ? 1 : -1;
    int err = dx + dy, e2;
    while (true) {
        if (r0 >= 0 && r0 < rows && c0 >= 0 && c0 < cols) {
            world->setCell(r0, c0, state);
        }
        if (r0 == r1 && c0 == c1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; c0 += sx; }
        if (e2 <= dx) { err += dx; r0 += sy; }
    }
}

// 处理鼠标拖动：支持画笔（左键）与擦除（右键），以及 Shift + 右键 的选区更新
void GridView::handleMouseDrag(const sf::Vector2f& mousePos, bool leftPressed, bool rightPressed) {
    if (mousePos.x < position.x || mousePos.x > position.x + size.x ||
        mousePos.y < position.y || mousePos.y > position.y + size.y) {
        return;
    }
    // 右键且处于框选 -> 更新选区
    if (rightPressed && isSelecting) {
        updateSelection(mousePos);
    }
    else if (leftPressed) {
        auto curWorld = screenToWorld(mousePos.x, mousePos.y);
        int cx = curWorld.first; // 列
        int cy = curWorld.second; // 行
        if (lastMousePos.x >= 0.0f && lastMousePos.y >= 0.0f) {
            auto prevWorld = screenToWorld(lastMousePos.x, lastMousePos.y);
            int px = prevWorld.first;
            int py = prevWorld.second;
            // 使用 Bresenham 连线保证拖动时连续无断点（参数为 r0,c0,r1,c1）
            bresenhamLineSetState(world, py, px, cy, cx, true);
        } else {
            if (cy >= 0 && cy < world->getHeight() && cx >= 0 && cx < world->getWidth()) {
                world->setCell(cy, cx, true);
            }
        }
        lastMousePos = mousePos;
        needsUpdateCells = true;
        lastKnownGeneration = world->getGeneration();
    }
    // 右键擦除逻辑
    else if (rightPressed) {
        auto curWorld = screenToWorld(mousePos.x, mousePos.y);
        int cx = curWorld.first;
        int cy = curWorld.second;
        if (lastMousePos.x >= 0.0f && lastMousePos.y >= 0.0f) {
            auto prevWorld = screenToWorld(lastMousePos.x, lastMousePos.y);
            int px = prevWorld.first;
            int py = prevWorld.second;
            bresenhamLineSetState(world, py, px, cy, cx, false);
        } else {
            if (cy >= 0 && cy < world->getHeight() && cx >= 0 && cx < world->getWidth()) {
                world->setCell(cy, cx, false);
            }
        }
        lastMousePos = mousePos;
        needsUpdateCells = true;
        lastKnownGeneration = world->getGeneration();
    }
    else {
        lastMousePos = sf::Vector2f(-1.0f, -1.0f);
    }
}

// 鼠标滚轮处理：根据滚轮方向选择缩放因子
void GridView::handleMouseWheel(float delta, const sf::Vector2f& mousePos) {
    float zoomFactor = delta > 0 ? 1.1f : 0.9f;
    zoom(zoomFactor, mousePos);
}

// 每帧更新：当世界代数或视图状态变化时重建单元格缓存
void GridView::update() {
    if (!world) return;
    int currentGen = world->getGeneration();
    if (currentGen != lastKnownGeneration) {
        needsUpdateCells = true;
        lastKnownGeneration = currentGen;
    }
    if (needsUpdateCells) {
        updateCells();
        needsUpdateCells = false;
    }
}

// 更新网格线顶点：计算可见行列并生成线段顶点
void GridView::updateGridLines() {
    if (!world) return;
    gridLines.clear();
    int rows = world->getHeight();
    int cols = world->getWidth();
    int startCol = static_cast<int>(offset.x);
    int endCol = static_cast<int>(offset.x + size.x / cellSize) + 1;
    int startRow = static_cast<int>(offset.y);
    int endRow = static_cast<int>(offset.y + size.y / cellSize) + 1;
    startCol = std::max(0, startCol);
    endCol = std::min(cols, endCol);
    startRow = std::max(0, startRow);
    endRow = std::min(rows, endRow);
    // 竖线
    for (int c = startCol; c <= endCol; c++) {
        sf::Vector2f start = worldToScreen(c, startRow);
        sf::Vector2f end = worldToScreen(c, endRow);
        gridLines.append(sf::Vertex(start, gridLineColor));
        gridLines.append(sf::Vertex(end, gridLineColor));
    }
    // 横线
    for (int r = startRow; r <= endRow; r++) {
        sf::Vector2f start = worldToScreen(startCol, r);
        sf::Vector2f end = worldToScreen(endCol, r);
        gridLines.append(sf::Vertex(start, gridLineColor));
        gridLines.append(sf::Vertex(end, gridLineColor));
    }
}

// 更新单元格顶点缓存：根据当前可见区域与世界状态生成四边形顶点
void GridView::updateCells() {
    if (!world) return;
    cells.clear();
    int rows = world->getHeight();
    int cols = world->getWidth();
    int startCol = static_cast<int>(offset.x - 1);
    int endCol = static_cast<int>(offset.x + size.x / cellSize) + 2;
    int startRow = static_cast<int>(offset.y - 1);
    int endRow = static_cast<int>(offset.y + size.y / cellSize) + 2;
    startCol = std::max(0, startCol);
    endCol = std::min(cols, endCol);
    startRow = std::max(0, startRow);
    endRow = std::min(rows, endRow);
    // 注意：CellWorld 接口使用 (row, col) 顺序
    for (int c = startCol; c < endCol; c++) {
        for (int r = startRow; r < endRow; r++) {
            sf::Color color;
            if (world->getCell(r, c)) {
                if (rainbowMode && !alivePalette.empty()) {
                    // 使用 (row + col) 的模数稳定选择调色板索引
                    int idx = (r + c) % static_cast<int>(alivePalette.size());
                    if (idx < 0) idx += static_cast<int>(alivePalette.size());
                    color = alivePalette[idx];
                } else {
                    color = aliveCellColor;
                }
            } else {
                color = deadCellColor;
            }
            sf::Vector2f topLeft = worldToScreen(c, r);
            sf::Vector2f topRight = worldToScreen(c + 1, r);
            sf::Vector2f bottomRight = worldToScreen(c + 1, r + 1);
            sf::Vector2f bottomLeft = worldToScreen(c, r + 1);
            cells.append(sf::Vertex(topLeft, color));
            cells.append(sf::Vertex(topRight, color));
            cells.append(sf::Vertex(bottomRight, color));
            cells.append(sf::Vertex(bottomLeft, color));
        }
    }
}

// 绘制视图内容：背景、单元格、预览、网格线与选区
void GridView::draw(sf::RenderWindow& window) const {
    sf::RectangleShape background(size);
    background.setPosition(position);
    background.setFillColor(sf::Color(10, 10, 10));
    window.draw(background);
    window.draw(cells);
    // 绘制预览（半透明）
    if (previewActive && !previewPattern.empty() && world) {
        sf::Color previewColor = sf::Color(0, 200, 200, 140);
        int pr = static_cast<int>(previewPattern.size());
        int pc = pr > 0 ? static_cast<int>(previewPattern[0].size()) : 0;
        for (int i = 0; i < pr; ++i) {
            for (int j = 0; j < pc; ++j) {
                if (!previewPattern[i][j]) continue;
                // pattern 的 i->行，j->列；previewTopLeftWorld 存储为 (x=col,y=row)
                int row = previewTopLeftWorld.y + i;
                int col = previewTopLeftWorld.x + j;
                if (col < 0 || row < 0 || col >= world->getWidth() || row >= world->getHeight()) continue;
                sf::Vector2f tl = worldToScreen(col, row);
                sf::RectangleShape rect(sf::Vector2f(cellSize, cellSize));
                rect.setPosition(tl);
                rect.setFillColor(previewColor);
                window.draw(rect);
            }
        }
    }
    window.draw(gridLines);
    if (isSelecting || selectionRect.getSize().x > 0 || selectionRect.getSize().y > 0) {
        window.draw(selectionRect);
    }
}

// 确保指定单元格可见：如果不在视区内则调整 offset 并更新缓存
void GridView::ensureVisible(int col, int row) {
    sf::Vector2f screenPos = worldToScreen(col, row);
    if (screenPos.x < position.x) offset.x -= (position.x - screenPos.x) / cellSize;
    else if (screenPos.x > position.x + size.x) offset.x += (screenPos.x - (position.x + size.x)) / cellSize;
    if (screenPos.y < position.y) offset.y -= (position.y - screenPos.y) / cellSize;
    else if (screenPos.y > position.y + size.y) offset.y += (screenPos.y - (position.y + size.y)) / cellSize;
    updateGridLines();
    updateCells();
}

// 预览相关：设置、清除、根据屏幕坐标更新预览左上角、以及在当前位置放置到世界
void GridView::setPreviewPattern(const std::vector<std::vector<bool>>& pattern) {
    previewPattern = pattern;
    previewActive = !previewPattern.empty();
}

void GridView::clearPreview() {
    previewPattern.clear();
    previewActive = false;
}

// 由屏幕坐标更新预览世界坐标（first=col, second=row）
void GridView::setPreviewPositionFromScreen(const sf::Vector2f& screenPos) {
    if (!previewActive || !world) return;
    auto w = screenToWorld(screenPos.x, screenPos.y);
    previewTopLeftWorld.x = w.first;
    previewTopLeftWorld.y = w.second;
    lastPreviewScreenPos = screenPos;
}

// 将预览内容粘贴到世界（注意 CellWorld::pasteRegion 参数为 (row, col, region)）
void GridView::placePreviewAtCurrentPosition() {
    if (!previewActive || !world) return;
    world->pushHistory();
    // previewTopLeftWorld 存储为 (col,row)，pasteRegion 需要 (row,col)
    world->pasteRegion(previewTopLeftWorld.y, previewTopLeftWorld.x, previewPattern);
    needsUpdateCells = true;
    clearPreview();
}