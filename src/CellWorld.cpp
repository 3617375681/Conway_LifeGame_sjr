// CellWorld.cpp - 网格世界实现
// 文件说明：CellWorld 表示生命游戏的网格世界，包含单元状态存储、邻居统计、规则应用、文件读写、历史记录（undo）等逻辑。

#include "CellWorld.h"
#include "Gamerules.h"
#include <string>
#include <memory>
#include <cstdlib>
#include <stdexcept>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iostream>
#include <chrono>
#include <cstring>
#include <random>

// 构造函数：初始化行列、网格与规则，默认使用环绕边界
CellWorld::CellWorld(int r, int c)
    : rows(r), cols(c), boundaryType(TOROIDAL) {
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Rows and columns must be positive integers.");
    }
    grid.resize(rows, std::vector<bool>(cols, false));
    nextGrid.resize(rows, std::vector<bool>(cols, false));
    rules = std::make_shared<GameRules>(GameRules::CLASSIC);
    std::srand(static_cast<unsigned int>(std::time(0)));
}

CellWorld::~CellWorld() {}

void CellWorld::update() {
    ++generation;
}

// 计算邻居数量（考虑边界类型）
int CellWorld::getNeighborCount(int row, int col) const {
    int count = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = row + dr;
            int nc = col + dc;
            switch (boundaryType) {
                case TOROIDAL:
                    nr = (nr + rows) % rows;
                    nc = (nc + cols) % cols;
                    if (grid[nr][nc]) ++count;
                    break;
                case FIXED:
                    if (isValidCoordinate(nr, nc) && grid[nr][nc]) ++count;
                    break;
                case INFINITE:
                    if (isValidCoordinate(nr, nc) && grid[nr][nc]) ++count;
                    break;
                case REFLECTIVE:
                    if (nr < 0) nr = -nr - 1;
                    if (nr >= rows) nr = 2 * rows - nr - 1;
                    if (nc < 0) nc = -nc - 1;
                    if (nc >= cols) nc = 2 * cols - nc - 1;
                    if (grid[nr][nc]) ++count;
                    break;
            }
        }
    }
    return count;
}

// 检查坐标是否在当前世界范围内
bool CellWorld::isValidCoordinate(int row, int col) const {
    return row >= 0 && row < rows && col >= 0 && col < cols;
}

// 带边界处理的取值（根据当前边界类型调整坐标）
// 注意：INFINITE 在此处与 FIXED 行为相同（越界返回 false），真正的“无限”由扩展逻辑提供
bool CellWorld::getCellWithBoundary(int row, int col) const {
    switch (boundaryType) {
    case TOROIDAL:
        row = (row + rows) % rows;
        col = (col + cols) % cols;
        return grid[row][col];
    case FIXED:
        if (isValidCoordinate(row, col)) {
            return grid[row][col];
        }
        return false;
    case INFINITE:
        if (isValidCoordinate(row, col)) {
            return grid[row][col];
        }
        return false;
    case REFLECTIVE:
        if (row < 0) row = -row - 1;
        if (row >= rows) row = 2 * rows - row - 1;
        if (col < 0) col = -col - 1;
        if (col >= cols) col = 2 * cols - col - 1;
        return grid[row][col];
    default:
        throw std::runtime_error("Unknown boundary type.");
    }
}

// 设置单元状态（若坐标合法且状态发生变化则触发 update）
void CellWorld::setCell(int x, int y, bool state) {
    if (isValidCoordinate(x, y)) {
        if (grid[x][y] != state) {
            grid[x][y] = state;
            update();
        }
    }
}

// 获取单元状态（越界返回 false）
bool CellWorld::getCell(int x, int y) const {
    if (isValidCoordinate(x, y)) {
        return grid[x][y];
    }    
    return false;
}

// 切换单元状态
void CellWorld::toggleCell(int row, int col) {
    if(isValidCoordinate(row, col)) {
        grid[row][col] = !grid[row][col];
        update(); // 通知已修改
    }
}

// 批量设置若干单元的状态
void CellWorld::setCells(const std::vector<std::pair<int, int>>& positions, bool state) {
    bool changed = false;
    for (const auto& pos : positions) {
        if (isValidCoordinate(pos.first, pos.second)) {
            if (grid[pos.first][pos.second] != state) {
                grid[pos.first][pos.second] = state;
                changed = true;
            }
        }
    }
    if (changed) update();
}

// 清空世界并重置 generation 与历史
void CellWorld::clear() {
    for (int x=0; x<rows; ++x) {
        for (int y=0; y<cols; ++y) {
            grid[x][y] = false;
        }
    }
    generation = 0;
    history.clear();
}

// 按指定上下左右增量扩展网格；不记录历史（这是世界内自动行为）
void CellWorld::expandGrid(int addTop, int addLeft, int addBottom, int addRight) {
    if (addTop == 0 && addLeft == 0 && addBottom == 0 && addRight == 0) return;
    int newRows = rows + addTop + addBottom;
    int newCols = cols + addLeft + addRight;
    std::vector<std::vector<bool>> newGrid(newRows, std::vector<bool>(newCols, false));
    // 将旧网格复制到新网格的偏移位置
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            newGrid[r + addTop][c + addLeft] = grid[r][c];
        }
    }
    grid.swap(newGrid);
    rows = newRows;
    cols = newCols;
    // 同步 nextGrid 大小
    nextGrid.assign(rows, std::vector<bool>(cols, false));
}

// 判断当前边缘是否需要扩展（INFINITE 模式），并按 margin 扩展相应边
void CellWorld::expandForInfiniteIfNeeded(int margin) {
    if (boundaryType != INFINITE) return;
    int addTop = 0, addBottom = 0, addLeft = 0, addRight = 0;

    // 如果边缘有活细胞则扩展对应方向
    for (int c = 0; c < cols; ++c) {
        if (grid[0][c]) { addTop = std::max(addTop, margin); break; }
    }
    for (int c = 0; c < cols; ++c) {
        if (grid[rows-1][c]) { addBottom = std::max(addBottom, margin); break; }
    }
    for (int r = 0; r < rows; ++r) {
        if (grid[r][0]) { addLeft = std::max(addLeft, margin); break; }
    }
    for (int r = 0; r < rows; ++r) {
        if (grid[r][cols-1]) { addRight = std::max(addRight, margin); break; }
    }

    if (addTop || addBottom || addLeft || addRight) {
        expandGrid(addTop, addLeft, addBottom, addRight);
    }
}


// 调整网格尺寸（保持已有数据到新的左上角）
void CellWorld::resize(int newRows, int newCols) {
    std::vector<std::vector<bool>> newGrid(newRows, std::vector<bool>(newCols, false));
    int copyRows = std::min(rows, newRows);
    int copyCols = std::min(cols, newCols);
    for (int x=0; x < copyRows; ++x) {
        for (int y = 0; y < copyCols; ++y) {
            newGrid[x][y] = grid[x][y];
        }
    }
    grid = std::move(newGrid);
    nextGrid.assign(newRows, std::vector<bool>(newCols, false));
    rows = newRows;
    cols = newCols;
    update();
}

// 随机初始化网格
void CellWorld::randomize(float density ) {
    auto seed = std::chrono::system_clock::now().time_since_epoch().count();
    std::mt19937 gen(static_cast<unsigned int>(seed));
    std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            grid[x][y] = dis(gen) < density;
        }
    }
    generation = 0;
    history.clear();
    // randomize 被视为全新状态，重置 generation 和历史
}

// 获取列数
int CellWorld::getWidth() const {
    return cols;
}

// 获取行数
int CellWorld::getHeight() const {
    return rows;
}

// 计算活细胞总数
int CellWorld::getAliveCount() const {
    int count = 0;
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            if (grid[x][y]) {
                ++count;
            }
        }
    }
    return count;
}

// 计算密度（活细胞 / 总细胞）
float CellWorld::getdensity() const {
    int aliveCount = getAliveCount();
    int totalCells = rows * cols;
    if (totalCells == 0) return 0.0f;
    return static_cast<float>(aliveCount) / totalCells;
}

// 设置边界类型（字符串接口），并通知更新
void CellWorld::setBoundaryType(const std::string& type) {
    if (type == "TOROIDAL") {
        boundaryType = TOROIDAL;
    } else if (type == "FIXED") {
        boundaryType = FIXED;
    } else if (type == "INFINITE") {
        boundaryType = INFINITE;
    } else if (type == "REFLECTIVE") {
        boundaryType = REFLECTIVE;
    } else {
        throw std::invalid_argument("Invalid boundary type.");
    }
    update();
}

// 将 Pattern 插入到世界（封装）
void CellWorld::insertPattern(int startRow, int startCol, const Pattern& pattern) {
    insertPattern(startRow, startCol, pattern.shape);
}

// 将二维布尔数组模式插入到世界
void CellWorld::insertPattern(int startRow, int startCol, const std::vector<std::vector<bool>>& pattern) {
    if (pattern.empty()) return;
    int patternRows = pattern.size();
    int patternCols = pattern[0].size();

    // 如果为 INFINITE，先判断是否需要扩展以容纳插入
    if (boundaryType == INFINITE) {
        int addTop = 0, addLeft = 0, addBottom = 0, addRight = 0;
        if (startRow < 0) addTop = -startRow;
        if (startCol < 0) addLeft = -startCol;
        if (startRow + patternRows > rows) addBottom = (startRow + patternRows) - rows;
        if (startCol + patternCols > cols) addRight = (startCol + patternCols) - cols;

        if (addTop || addLeft || addBottom || addRight) {
            expandGrid(addTop, addLeft, addBottom, addRight);
            // 插入坐标随扩展向下/向右平移
            startRow += addTop;
            startCol += addLeft;
        }
    }

    bool changed = false;
    for (int r = 0; r < patternRows; ++r) {
        for (int c = 0; c < patternCols; ++c) {
            int worldRow = startRow + r;
            int worldCol = startCol + c;
            if (isValidCoordinate(worldRow, worldCol)) {
                if (grid[worldRow][worldCol] != pattern[r][c]) {
                    grid[worldRow][worldCol] = pattern[r][c];
                    changed = true;
                }
            }
        }
    }
    if (changed) update();
}

// 插入滑翔机（使用内置模式）
void CellWorld::insertGlider(int startRow, int startCol) {
    static const std::vector<std::vector<bool>> gliderPattern = {
        { false, true, false },
        { false, false, true },
        { true, true, true }
    };
    insertPattern(startRow, startCol, gliderPattern);
}

// 插入闪烁器（水平）
void CellWorld::insertBlinker(int startRow, int startCol){
    static const std::vector<std::vector<bool>> blinkerPattern = {
        { true, true, true }
    };
    insertPattern(startRow, startCol, blinkerPattern);
}

// 插入滑翔机炮（Gosper glider gun）
void CellWorld::insertGliderGun(int startRow, int startCol) {
    static const std::vector<std::vector<bool>> gliderGunPattern = {
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1},
        {0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1},
        {1,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {1,1,0,0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
    };
    insertPattern(startRow, startCol, gliderGunPattern);
}

// 设置规则对象并通知变化
void CellWorld::setRules(const std::shared_ptr<GameRules>& newrules) {
    rules = newrules;
    update();
}

// 将当前世界保存到自定义格式文件（可附带规则）
bool CellWorld::saveToFile(const std::string& filename,bool includeRules) const {
    std::ofstream outFile(filename);
    if (!outFile.is_open()) return false;
    outFile << rows << " " << cols << "\n";
    outFile << static_cast<int>(boundaryType) << "\n";
    if (includeRules && rules) outFile << rules->getRuleString() << "\n";
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) outFile << (grid[x][y] ? '1' : '0');
        outFile << "\n";
    }
    outFile.close();
    return true;
}

// 从自定义格式文件加载世界（替换当前世界）
// 加载后保持 boundaryType 不变
bool CellWorld::loadFromFile(const std::string& filename) {
    std::ifstream inFile(filename);
    if (!inFile.is_open()) return false;
    std::string line;
    if (!std::getline(inFile, line)) return false;
    std::istringstream sizeStream(line);
    int newRows, newCols;
    if (!(sizeStream >> newRows >> newCols)) return false;
    resize(newRows, newCols);
    // 读取每行二进制字符数据填充网格
    int y = 0;
    while (std::getline(inFile, line) && y < rows) {
        if (line.empty()) continue;
        for (int x = 0; x < cols && x < static_cast<int>(line.size()); ++x) {
            grid[y][x] = (line[x] == '1');
        }
        ++y;
    }
    generation = 0;
    history.clear();
    inFile.close();
    return true;
}

// 导出为 RLE 格式（简化实现）
bool CellWorld::saveAsRLE(const std::string& filename) const {
    std::ofstream File(filename);
    if (!File.is_open()) return false;
    File << "#N Life pattern" << std::endl;
    File << "#C Generated by CellWorld Simulator" << std::endl;
    File << "x = " << cols << ", y = " << rows << ", rule = ";
    if (rules) File << rules->getRuleString() << std::endl; else File << "B3/S23" << std::endl;
    std::stringstream rleData;
    int runCount = 0;
    bool lastCell = false;
    bool firstCell = true;
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < cols; ++y) {
            bool currentCell = grid[x][y];
            if (firstCell) {
                lastCell = currentCell;
                runCount = 1;
                firstCell = false;
            } else if (currentCell == lastCell) {
                ++runCount;
            } else {
                if (runCount > 1) rleData << runCount;
                rleData << (lastCell ? 'o' : 'b');
                lastCell = currentCell;
                runCount = 1;
            }
        }
        if (runCount > 1) rleData << runCount;
        rleData << (lastCell ? 'o' : 'b');
        rleData << "$";
        firstCell = true;
        runCount = 0;
    }
    std::string rleString = rleData.str();
    if (!rleString.empty() && rleString.back() == '$') rleString.back() = '!';
    else rleString += '!';
    File << rleString << std::endl;
    return true;
}

// 从 RLE 文件加载（简单解析）
bool CellWorld::loadFromRLE(const std::string& filename) {
    std::ifstream FILE(filename);
    if (!FILE.is_open()) return false;
    std::string line;
    int patternRows = 0, patternCols = 0;
    std::string ruleString = "B3/S23";
    std::string rleData;
    while (std::getline(FILE, line)) {
        if (line.empty() || line[0] == '#') continue;
        rleData += line;
        if (line.find('!') != std::string::npos) break;
    }
    if (rleData.empty()) return false;
    clear();
    rules = std::make_shared<GameRules>(ruleString);
    int x = 0, y = 0, count = 0;
    for (char c : rleData) {
        if (isdigit(c)) { count = count * 10 + (c - '0'); continue; }
        if (c == 'b' || c == 'o') {
            if (count == 0) count = 1;
            for (int i = 0; i < count; ++i) {
                if (x < rows && y < cols) grid[x][y] = (c == 'o');
                ++y;
            }
            count = 0;
        } else if (c == '$') {
            if (count == 0) count = 1;
            x += count; y = 0; count = 0;
        } else if (c == '!') break;
        count = 0;
    }
    FILE.close();
    return true;
}

// 将当前网格状态压入历史（用于撤销）
void CellWorld::pushHistory() {
    if (rows <= 0 || cols <= 0) return;
    history.emplace_back(grid);
    if (history.size() > maxHistorySize) history.erase(history.begin());
}

// 撤销到上一次历史状态
bool CellWorld::undo() {
    if (history.empty()) return false;
    grid = history.back();
    history.pop_back();
    if (generation > 0) --generation;
    return true;
}

// 复制区域到二维布尔数组 region（参数为任意顺序的两个角坐标）
void CellWorld::copyRegion(int x1, int y1, int x2, int y2, std::vector<std::vector<bool>>& region) const {
    int regionRows = abs(x2 - x1) + 1;
    int regionCols = abs(y2 - y1) + 1;
    region.resize(regionRows, std::vector<bool>(regionCols, false));
    for (int i = 0; i < regionRows; ++i) {
        for (int j = 0; j < regionCols; ++j) {
            int worldRow = std::min(x1, x2) + i;
            int worldCol = std::min(y1, y2) + j;
            if (isValidCoordinate(worldRow, worldCol)) region[i][j] = grid[worldRow][worldCol];
        }
    }
}

// 将 region 粘贴到世界的指定位置（左上角为 x1,y1）
// 若为 INFINITE，会自动扩展以容纳 region
void CellWorld::pasteRegion(int x1, int y1, const std::vector<std::vector<bool>>& region) {
    if (region.empty()) return;
    int regionRows = region.size();
    int regionCols = region[0].size();
    bool changed = false;

    if (boundaryType == INFINITE) {
        int addTop = 0, addLeft = 0, addBottom = 0, addRight = 0;
        if (x1 < 0) addTop = -x1;
        if (y1 < 0) addLeft = -y1;
        if (x1 + regionRows > rows) addBottom = (x1 + regionRows) - rows;
        if (y1 + regionCols > cols) addRight = (y1 + regionCols) - cols;
        if (addTop || addLeft || addBottom || addRight) {
            expandGrid(addTop, addLeft, addBottom, addRight);
            x1 += addTop;
            y1 += addLeft;
        }
    }

    for (int i = 0; i < regionRows; ++i) {
        for (int j = 0; j < regionCols; ++j) {
            int worldRow = x1 + i;
            int worldCol = y1 + j;
            if (isValidCoordinate(worldRow, worldCol)) {
                if (grid[worldRow][worldCol] != region[i][j]) {
                    grid[worldRow][worldCol] = region[i][j];
                    changed = true;
                }
            }
        }
    }
    if (changed) update();
}

// 执行一步演化（根据当前 rules）
// 在 INFINITE 模式下，先尝试按需扩展边界以允许增长
void CellWorld::step() {
    if (rows <= 0 || cols <= 0) return;

    // 若为无限（自动扩展模式），先检查并扩展边界（margin 可调）
    if (boundaryType == INFINITE) {
        expandForInfiniteIfNeeded(10); // margin 10，可按需调整或暴露为参数
    }

    if (static_cast<int>(nextGrid.size()) != rows || static_cast<int>(nextGrid[0].size()) != cols) {
        nextGrid.assign(rows, std::vector<bool>(cols, false));
    } else {
        for (int r = 0; r < rows; ++r) std::fill(nextGrid[r].begin(), nextGrid[r].end(), false);
    }
    std::set<int> survivalConditions;
    std::set<int> birthConditions;
    if (rules) {
        survivalConditions = rules->getSurvivalConditions();
        birthConditions = rules->getBirthConditions();
    }
    if (survivalConditions.empty() && birthConditions.empty()) {
        survivalConditions = {2,3}; birthConditions = {3};
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int n = getNeighborCount(r, c);
            if (grid[r][c]) nextGrid[r][c] = (survivalConditions.find(n) != survivalConditions.end());
            else nextGrid[r][c] = (birthConditions.find(n) != birthConditions.end());
        }
    }
    grid.swap(nextGrid);
    ++generation;
}

// 获取简单统计信息（当前实现为基本字段）
CellWorld::Statistics CellWorld::getStatistics(int historySize) const {
    CellWorld::Statistics stats;
    stats.generation = generation;
    stats.aliveCount = getAliveCount();
    stats.density = getdensity();
    stats.isStable = false;
    stats.maxPopulation = stats.aliveCount;
    stats.minPopulation = stats.aliveCount;
    return stats;
}

// 获取边界类型字符串（本地化文本可在上层处理）
std::string CellWorld::getBoundaryTypeString() const {
    switch (boundaryType) {
    case TOROIDAL: return "环绕";
    case FIXED: return "固定";
    case INFINITE: return "无限";
    case REFLECTIVE: return "反射";
    default: return "未知";
    }
}

// 旋转网格，并更新行列值
void CellWorld::rotateGrid(bool clockwise) {
    if (rows <= 0 || cols <= 0) return;

    std::vector<std::vector<bool>> newGrid(cols, std::vector<bool>(rows, false));

    if (clockwise) {
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < cols; ++y) {
                newGrid[y][rows - 1 - x] = grid[x][y];
            }
        }
    }
    else {
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < cols; ++y) {
                newGrid[cols - 1 - y][x] = grid[x][y];
            }
        }
    }

    grid = std::move(newGrid);
    std::swap(rows, cols);
    nextGrid.assign(rows, std::vector<bool>(cols, false));
    update();
}

// 翻转网格（水平或垂直）
void CellWorld::flipGrid(bool horizontal) {
    if (rows <= 0 || cols <= 0) return;

    std::vector<std::vector<bool>> newGrid(rows, std::vector<bool>(cols, false));

    if (horizontal) {
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < cols; ++y) {
                newGrid[x][cols - 1 - y] = grid[x][y];
            }
        }
    }
    else {
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < cols; ++y) {
                newGrid[rows - 1 - x][y] = grid[x][y];
            }
        }
    }

    grid = std::move(newGrid);
    nextGrid.assign(rows, std::vector<bool>(cols, false));
    update();
}

// setSize 代理到 resize
void CellWorld::setSize(int newRows, int newCols)
{
    resize(newRows, newCols);
}