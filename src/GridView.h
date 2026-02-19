//GridView: 负责将 CellWorld 渲染为可交互的网格视图。
//管理视图位置、缩放、平移、选区、预览模式和渲染数据（顶点数组）。
//提供屏幕<->格子坐标转换、鼠标交互处理与截图/更新接口。
#ifndef GRIDVIEW_H
#define GRIDVIEW_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include "CellWorld.h"


class GridView {
private:
    // 关联的世界数据（共享指针以便在外部 resize/replace 时同步)
    std::shared_ptr<CellWorld> world;

    // 视图在窗口中的像素位置与大小
    sf::Vector2f position;
    sf::Vector2f size;

    // 单元格当前像素尺寸与缩放等级，offset 为视图内平移偏移（像素）
    float cellSize;
    float zoomLevel;
    sf::Vector2f offset;

    // 用于渲染网格线与单元格的顶点数组（性能优化）
    sf::VertexArray gridLines;
    sf::VertexArray cells;

    // 选区矩形与相关状态（屏幕坐标）
    sf::RectangleShape selectionRect;
    bool isSelecting;
    sf::Vector2f selectionStart;
    sf::Vector2f selectionEnd;

    // 鼠标拖拽相关（用于画笔/平移）
    bool isDragging;
    sf::Vector2f dragStart;
    sf::Vector2f lastMousePos;

    // 颜色配置
    sf::Color deadCellColor;
    sf::Color aliveCellColor;
    sf::Color gridLineColor;
    sf::Color selectionColor;

    // 单元格纹理（可选）
    sf::Texture cellTexture;
    bool useTexture;

    // 更新优化：当世界代数变化或视图参数改变时重建 cells 顶点
    bool needsUpdateCells;
    int lastKnownGeneration;

    // 预览支持：用于放置预置图案时的实时预览
    bool previewActive;
    std::vector<std::vector<bool>> previewPattern;
    sf::Vector2i previewTopLeftWorld;    // 预览在世界坐标中的左上角
    sf::Vector2f lastPreviewScreenPos;   // 最近一次屏幕位置（用于避免重复计算）

    // 彩虹模式：使用调色板按活细胞位置上色
    bool rainbowMode; 
    std::vector<sf::Color> alivePalette; 

public:
    // 构造：传入要显示的世界、视图左上角位置与像素尺寸
    GridView(std::shared_ptr<CellWorld> world, const sf::Vector2f& pos, const sf::Vector2f& size);

    // 世界对象替换与访问
    void setWorld(std::shared_ptr<CellWorld> world);
    std::shared_ptr<CellWorld> getWorld() const { return world; }

    // 视图位置与尺寸
    void setPosition(const sf::Vector2f& pos);
    sf::Vector2f getPosition() const { return position; }

    void setSize(const sf::Vector2f& size);
    sf::Vector2f getSize() const { return size; }

    // 单元格像素大小控制
    void setCellSize(float size);
    float getCellSize() const { return cellSize; }

    // 颜色与样式配置
    void setColors(const sf::Color& deadColor, const sf::Color& aliveColor,
        const sf::Color& gridColor = sf::Color(50, 50, 50));

    // 设置活细胞调色板（用于 rainbow 模式）
    void setAlivePalette(const std::vector<sf::Color>& palette);
    // 启用或禁用彩虹上色（调色板将用于活细胞）
    void setRainbowMode(bool enabled);

    // 缩放与平移
    // - zoom: 以鼠标位置为中心缩放
    // - pan: 根据像素增量平移视图
    // - resetView: 重置缩放与偏移到初始状态
    void zoom(float factor, const sf::Vector2f& mousePos);
    void pan(const sf::Vector2f& delta);
    void resetView();

    // 坐标转换：世界格子索引 <-> 屏幕像素坐标
    sf::Vector2f worldToScreen(int x, int y) const;
    std::pair<int, int> screenToWorld(float x, float y) const;

    // 选区操作（屏幕坐标）
    void startSelection(const sf::Vector2f& screenPos);
    void updateSelection(const sf::Vector2f& screenPos);
    void endSelection();
    void getSelectedRegion(int& startX, int& startY, int& endX, int& endY) const;
    void clearSelection();

    // 鼠标交互处理：点击、拖拽、滚轮缩放
    void handleMouseClick(const sf::Vector2f& mousePos, bool leftClick, bool rightClick);
    void handleMouseDrag(const sf::Vector2f& mousePos, bool leftPressed, bool rightPressed);
    void handleMouseWheel(float delta, const sf::Vector2f& mousePos);

    // 更新与渲染
    // - update: 根据世界与视图参数更新顶点数据（仅在需要时重建）
    // - draw: 将网格与单元格绘制到窗口
    void update();
    void draw(sf::RenderWindow& window) const;

    // 预览 API：用于在放置预置图案时显示/定位/确认放置
    void setPreviewPattern(const std::vector<std::vector<bool>>& pattern);
    void clearPreview();
    void setPreviewPositionFromScreen(const sf::Vector2f& screenPos);
    bool isPreviewActive() const { return previewActive; }
    void placePreviewAtCurrentPosition();

private:
    // 内部辅助：更新网格线顶点、更新单元格顶点、确保某个格子可见（调整 offset）
    void updateGridLines();
    void updateCells();
    void ensureVisible(int x, int y);
};

#endif // GRIDVIEW_H