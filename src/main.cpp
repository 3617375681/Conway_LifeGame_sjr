#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <cstdlib>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#undef INFINITE
#else
#include <unistd.h>
#endif
#include "CellWorld.h"
#include "Gamerules.h"
#include "ControlPanel.h"
#include "GridView.h"

#include <locale>
#include <codecvt>

// 将宽字符串转换为 UTF-8（用于控制面板状态显示等）
static std::string wstring_to_utf8(const std::wstring& w) {
#ifdef _WIN32
    if (w.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size_needed <= 0) return std::string();
    std::string str(size_needed - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &str[0], size_needed, nullptr, nullptr);
    return str;
#else
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    return conv.to_bytes(w);
#endif
}

// 主应用类声明
class GameOfLifeApp {
private:
    sf::RenderWindow window;
    sf::Clock clock;
    sf::Time updateInterval;

    std::shared_ptr<CellWorld> world;
    std::unique_ptr<GridView> gridView;
    std::unique_ptr<ControlPanel> controlPanel;

    bool isPlaying;
    float simulationSpeed;

    // 控制面板宽度（可调整）
    float panelWidth;

    // 用于文件对话框
    std::string currentDirectory;

    // 预置模式标记（空为无）
    std::string selectedPatternName;

    // 复制粘贴剪贴板
    std::vector<std::vector<bool>> clipboard;

    // 声明：将网格调整为指定行/列（绝对值）
    void resizeGrid(int newRows, int newCols);

public:
    GameOfLifeApp()
        : window(sf::VideoMode(1920, 1080), sf::String(L"康威生命游戏 - Conway's Game of Life")),
        updateInterval(sf::seconds(0.1f)),
        isPlaying(false),
        simulationSpeed(1.0f),
        panelWidth(520.0f),
        selectedPatternName() {

        // 初始化世界
        world = std::make_shared<CellWorld>(110, 140);

        // 计算网格与面板像素尺寸
        float gridWidth = static_cast<float>(window.getSize().x) - panelWidth;
        if (gridWidth < 400.0f) gridWidth = 400.0f;

        gridView = std::make_unique<GridView>(world, sf::Vector2f(0, 0), sf::Vector2f(gridWidth, static_cast<float>(window.getSize().y)));
        gridView->setColors(sf::Color(20, 20, 20), sf::Color(0, 255, 0), sf::Color(50, 50, 50));

        controlPanel = std::make_unique<ControlPanel>(sf::Vector2f(gridWidth, 0), sf::Vector2f(panelWidth, static_cast<float>(window.getSize().y)));

        setupCallbacks();

        updateStats();
        controlPanel->setStatus(wstring_to_utf8(L"就绪"));

        // 注册主题回调：同步 GridView 颜色并让 ControlPanel 自身也应用主题
        controlPanel->setThemeCallback([this](const std::string& themeName) {
            if (themeName == "Classic") {
                gridView->setRainbowMode(false);
                gridView->setColors(sf::Color(20,20,20), sf::Color(0,255,0), sf::Color(50,50,50));
            } else if (themeName == "Monokai") {
                gridView->setRainbowMode(false);
                gridView->setColors(sf::Color(39,40,34), sf::Color(249,38,114), sf::Color(68,71,76));
            } else if (themeName == "Solarized") {
                gridView->setRainbowMode(false);
                gridView->setColors(sf::Color(7,54,66), sf::Color(38,139,210), sf::Color(88,110,117));
            } else if (themeName == "Rainbow") {
                // Rainbow 七色（红 橙 黄 绿 蓝 靛 紫）
                std::vector<sf::Color> rainbow = {
                    sf::Color(255,   0,   0), // Red
                    sf::Color(255, 127,   0), // Orange
                    sf::Color(255, 255,   0), // Yellow
                    sf::Color(  0, 255,   0), // Green
                    sf::Color(  0,   0, 255), // Blue
                    sf::Color( 75,   0, 130), // Indigo
                    sf::Color(148,   0, 211)  // Violet
                };
                gridView->setColors(sf::Color(10,10,14), sf::Color(255,140,0), sf::Color(50,20,80));
                // 设置 palette 并启用 rainbow 模式
                gridView->setAlivePalette(rainbow);
                gridView->setRainbowMode(true);
            }
             // 让 ControlPanel 自己也应用（改变背景/按钮等）
             controlPanel->applyTheme(themeName);
             controlPanel->setStatus(wstring_to_utf8(L"主题已切换: ") + themeName);
         });

        // 初始化应用默认主题（与 themeBtn 的 currentThemeIndex 保持一致）
        controlPanel->applyTheme(std::string("Classic"));

        currentDirectory = getCurrentDirectory();
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();

            // 自动演化（播放）
            if (isPlaying) {
                sf::Time elapsed = clock.getElapsedTime();
                if (elapsed >= updateInterval / simulationSpeed) {
                    world->step();
                    updateStats();
                    clock.restart();
                }
            }

            // 每帧更新视图（包含预览检测）
            gridView->update();

            // 绘制
            window.clear(sf::Color(30, 30, 30));
            gridView->draw(window);
            controlPanel->draw(window);
            window.display();
        }
    }

    // 基准测试：演变指定代数并返回经过时间（秒）。默认 1000 代。
    // 该函数会在开始前 pushHistory()，在结束后尝试 undo() 恢复初始状态（若 restore=true）。
    // 在运行时按 F8 可以触发该函数（允许先交互设置状态）。
    double benchmarkGenerations(int generations = 1000, bool restore = true) {
        if (!world) return 0.0;
        controlPanel->setStatus(wstring_to_utf8(L"基准测试开始..."));
        // 保存初始状态以便恢复
        world->pushHistory();
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < generations; ++i) {
            world->step();
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> diff = t1 - t0;
        double seconds = diff.count();
        if (restore) {
            if (world->undo()) {
                gridView->update();
                updateStats();
                controlPanel->setStatus(wstring_to_utf8(L"基准测试完成: ") + std::to_string(seconds) + "s");
            } else {
                controlPanel->setStatus(wstring_to_utf8(L"基准测试完成，但恢复失败"));
            }
        } else {
            controlPanel->setStatus(wstring_to_utf8(L"基准测试完成: ") + std::to_string(seconds) + "s");
        }
        return seconds;
    }

private:
    // 获取当前工作目录
    std::string getCurrentDirectory() {
        char buffer[1024];
#ifdef _WIN32
        DWORD length = GetCurrentDirectoryA(sizeof(buffer), buffer);
        if (length > 0) return std::string(buffer);
#else
        if (getcwd(buffer, sizeof(buffer)) != nullptr) return std::string(buffer);
#endif
        return ".";
    }

    // 事件处理主循环（增加中键拖拽平移视图）
    void handleEvents() {
        sf::Event event;
        static bool mousePressed = false;
        static bool middlePressed = false;             // 中键拖动标记
        static sf::Vector2f mousePos;
        static sf::Vector2f middleLastPos;             // 中键拖动上一次位置（像素）

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            else if (event.type == sf::Event::MouseButtonPressed) {
                // 标记任意鼠标按下（用于 controlPanel 的拖动等）
                mousePressed = true;
                // 将像素坐标显式转换为 float，消除警告
                mousePos = sf::Vector2f(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

                // 判断是否为中键按下
                if (event.mouseButton.button == sf::Mouse::Middle) {
                    middlePressed = true;
                    middleLastPos = mousePos;
                }

                float panelX = controlPanel->getPosition().x;
                float panelW = controlPanel->getSize().x;

                // 点击在面板上：把事件传递给面板（中键按下也交给面板以便不干扰）
                if (mousePos.x >= panelX && mousePos.x <= panelX + panelW) {
                    controlPanel->update(mousePos, true);
                }
                else {
                    // 点击在网格上
                    if (!selectedPatternName.empty()) {
                        // 放置当前预置（GridView 会处理历史）
                        gridView->setPreviewPositionFromScreen(mousePos);
                        gridView->placePreviewAtCurrentPosition();

                        // 清除预置状态与高亮
                        selectedPatternName.clear();
                        controlPanel->clearPatternSelection();
                        controlPanel->setStatus(wstring_to_utf8(L"已生成预置元素"));

                        gridView->update();
                        updateStats();
                    }
                    else {
                        // 中键按下时不要触发绘制/选择逻辑
                        if (!middlePressed) {
                            // 正常单元切换或选择
                            gridView->handleMouseClick(mousePos,
                                event.mouseButton.button == sf::Mouse::Left,
                                event.mouseButton.button == sf::Mouse::Right);
                        }
                    }
                }
            }

            else if (event.type == sf::Event::MouseButtonReleased) {
                // 更新鼠标释放状态
                mousePressed = false;
                mousePos = sf::Vector2f(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

                // 若释放的是中键，结束中键拖动
                if (event.mouseButton.button == sf::Mouse::Middle) {
                    middlePressed = false;
                }

                // 通知 controlPanel 停止鼠标拖动
                controlPanel->update(mousePos, false);

                // 结束可能的选区
                gridView->endSelection();
            }

            else if (event.type == sf::Event::MouseMoved) {
                // 更新当前鼠标位置（像素）
                sf::Vector2f curPos(static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y));
                mousePos = curPos;

                float panelX = controlPanel->getPosition().x;
                float panelW = controlPanel->getSize().x;

                // 鼠标在面板上：把真实按下状态传递给面板，用于滑动条拖动
                if (mousePos.x >= panelX && mousePos.x <= panelX + panelW) {
                    controlPanel->update(mousePos, mousePressed);
                }

                // 鼠标在网格上：
                if (mousePos.x < panelX) {
                    // 如果处于预置模式 -> 实时更新预览位置
                    if (!selectedPatternName.empty()) {
                        gridView->setPreviewPositionFromScreen(mousePos);
                        gridView->update();
                    }

                    // 中键拖动 -> 平移视图（像素增量）
                    if (middlePressed) {
                        sf::Vector2f delta = curPos - middleLastPos;
                        // 将像素增量传给 GridView::pan（内部会除以 cellSize）
                        gridView->pan(delta);
                        middleLastPos = curPos;
                        gridView->update();
                    }
                    // 处理网格拖动（画笔），当不是中键拖动时
                    else if (mousePressed) {
                        gridView->handleMouseDrag(mousePos,
                            sf::Mouse::isButtonPressed(sf::Mouse::Left),
                            sf::Mouse::isButtonPressed(sf::Mouse::Right));
                    }
                }
            }

            else if (event.type == sf::Event::MouseWheelScrolled) {
                // 将坐标转换为 float
                mousePos = sf::Vector2f(static_cast<float>(event.mouseWheelScroll.x), static_cast<float>(event.mouseWheelScroll.y));
                float panelX = controlPanel->getPosition().x;
                if (mousePos.x < panelX) {
                    gridView->handleMouseWheel(event.mouseWheelScroll.delta, mousePos);
                }
            }

            else if (event.type == sf::Event::TextEntered) {
                // 将文本事件转发给 controlPanel（controlPanel 根据活跃输入框处理）
                controlPanel->handleTextEntered(event.text.unicode);
            }

            else if (event.type == sf::Event::KeyPressed) {
                // 先让 controlPanel 处理按键（如果任一输入框激活）
                if (controlPanel->isAnyInputActive()) {
                    controlPanel->handleKeyPressed(event.key.code);
                } else {
                    // 否则应用处理快捷键
                    handleKeyPress(event.key.code);
                }
            }

            else if (event.type == sf::Event::Resized) {
                handleResize(event.size.width, event.size.height);
            }
        }
    }

    // 键盘快捷键处理
    void handleKeyPress(sf::Keyboard::Key key) {
        switch (key) {
        case sf::Keyboard::Space:
            togglePlayPause();
            break;
        case sf::Keyboard::Right:
            step();
            break;
        case sf::Keyboard::C:
            clear();
            break;
        case sf::Keyboard::R:
            randomize();
            break;
        case sf::Keyboard::S:
            saveToFile();
            break;
        case sf::Keyboard::L:
            loadFromFile();
            break;
        case sf::Keyboard::Add:
        case sf::Keyboard::Equal:
            zoomIn();
            break;
        case sf::Keyboard::Subtract:
        case sf::Keyboard::Hyphen:
            zoomOut();
            break;
        case sf::Keyboard::Escape:
            window.close();
            break;

        // 功能快捷键
        case sf::Keyboard::F1:
            showHelp();
            break;
        case sf::Keyboard::F2:
            saveToFile();
            break;
        case sf::Keyboard::F3:
            loadFromFile();
            break;
        case sf::Keyboard::F5:
            takeScreenshot();
            break;
        case sf::Keyboard::F6:
            copySelection();
            break;
        case sf::Keyboard::F7:
            pasteClipboardAtMouse();
            break;
        case sf::Keyboard::F8:
            // 运行基准测试：允许用户先设置好网格状态，再按 F8 开始测量
            {
                controlPanel->setStatus(wstring_to_utf8(L"准备基准测试（1000代）..."));
                // 调用 benchmark（内部会保存并尝试恢复初始状态）
                double t = benchmarkGenerations(1000);
                std::cout << "Elapsed for 1000 generations: " << t << " s\n";
            }
            break;
        case sf::Keyboard::Num0:
            simulationSpeed = 1.0f;
            controlPanel->setStatus(wstring_to_utf8(L"速度已重置为 1x"));
            break;
        case sf::Keyboard::LBracket: // Ctrl + [ : 缩小网格（行/列各 -10）
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::LControl) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::RControl)) {
                int nr = std::max(10, world->getHeight() - 10);
                int nc = std::max(10, world->getWidth() - 10);
                resizeGrid(nr, nc);
            }
            break;
        case sf::Keyboard::RBracket: // Ctrl + ] : 放大网格（行/列各 +10）
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::LControl) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::RControl)) {
                int nr = world->getHeight() + 10;
                int nc = world->getWidth() + 10;
                resizeGrid(nr, nc);
            }
            break;
        default:
            break;
        }
    }

    // 窗口大小改变时调整布局
    void handleResize(unsigned int width, unsigned int height) {
        float gridWidth = static_cast<float>(width) - panelWidth;
        if (gridWidth < 400.0f) gridWidth = 400.0f;

        gridView->setSize(sf::Vector2f(gridWidth, static_cast<float>(height)));
        controlPanel->setPosition(sf::Vector2f(gridWidth, 0));
        controlPanel->setSize(sf::Vector2f(static_cast<float>(width) - gridWidth, static_cast<float>(height)));

        window.setView(sf::View(sf::FloatRect(0, 0, static_cast<float>(width), static_cast<float>(height))));
    }

    // 绑定 ControlPanel 回调（参数顺序必须与 ControlPanel.h 中声明一致）
    void setupCallbacks() {
        controlPanel->setCallbacks(
            // 1 播放/暂停
            [this]() { togglePlayPause(); },

            // 2 单步
            [this]() { step(); },

            // 3 清除
            [this]() { clear(); },

            // 4 随机（float density）
            [this](float density) { randomize(density); },

            // 5 保存
            [this]() { saveToFile(); },

            // 6 加载
            [this]() { loadFromFile(); },

            // 7 保存RLE
            [this]() { saveAsRLE(); },

            // 8 加载RLE
            [this]() { loadFromRLE(); },

            // 9 插入滑翔机（触发预置预览）
            [this]() {
                std::vector<std::vector<bool>> glider = {
                    { false, true, false },
                    { false, false, true },
                    { true,  true,  true }
                };
                selectedPatternName = "glider";
                gridView->setPreviewPattern(glider);
                controlPanel->setStatus(wstring_to_utf8(L"预置: 滑翔机 - \n移动到网格并左键点击生成，或点击取消"));
            },

            // 10 插入闪烁器（触发预置预览）
            [this]() {
                std::vector<std::vector<bool>> blinker = {
                    { true, true, true }
                };
                selectedPatternName = "blinker";
                gridView->setPreviewPattern(blinker);
                controlPanel->setStatus(wstring_to_utf8(L"预置: 闪烁器 - \n移动到网格并左键点击生成，或点击取消"));
            },

            // 11 插入滑翔机炮（触发预置预览）
            [this]() {
                std::vector<std::vector<bool>> gun = {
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
                selectedPatternName = "gliderGun";
                gridView->setPreviewPattern(gun);
                controlPanel->setStatus(wstring_to_utf8(L"预置: 滑翔机炮 - \n移动到网格并左键点击生成，或点击取消"));
            },

            // 12 边界条件更改（string）
            [this](const std::string& boundary) {
                world->setBoundaryType(boundary);
                updateStats();
                controlPanel->setStatus(wstring_to_utf8(L"边界条件已设置为: ") + boundary);
            },

            // 13 规则改变（string）
            [this](const std::string& rule) {
                auto newRules = std::make_shared<GameRules>(rule);
                world->setRules(newRules);
                updateStats();
                // 同步 ControlPanel 的规则输入框显示
                controlPanel->setRuleInput(rule);
                controlPanel->setStatus(wstring_to_utf8(L"规则已设置为: ") + rule);
            },

            // 14 旋转
            [this]() {
                world->pushHistory();
                world->rotateGrid();
                gridView->update();
                updateStats();
                controlPanel->setStatus(wstring_to_utf8(L"网格已旋转"));
            },

            // 15 翻转（bool horizontal）
            [this](bool horizontal) {
                world->pushHistory();
                world->flipGrid(horizontal);
                gridView->update();
                updateStats();
                controlPanel->setStatus(horizontal ? wstring_to_utf8(L"水平翻转完成") : wstring_to_utf8(L"垂直翻转完成"));
            },

            // 16 速度（float）
            [this](float speed) {
                simulationSpeed = speed;
                controlPanel->setStatus(wstring_to_utf8(L"速度: ") + std::to_string(static_cast<int>(speed * 10)) + "x");
            },

            // 17 缩放（float factor）
            [this](float factor) {
                gridView->zoom(factor, sf::Vector2f(400, 400));
                controlPanel->setStatus(wstring_to_utf8(L"缩放: ") + std::to_string(static_cast<int>(gridView->getCellSize())));
            },

            // 18 取消预置
            [this]() {
                selectedPatternName.clear();
                gridView->clearPreview();
                controlPanel->clearPatternSelection();
                controlPanel->setStatus(wstring_to_utf8(L"已取消预置"));
            },

            // 19 撤销
            [this]() {
                if (world->undo()) {
                    gridView->update();
                    updateStats();
                    controlPanel->setStatus(wstring_to_utf8(L"撤销成功"));
                } else {
                    controlPanel->setStatus(wstring_to_utf8(L"无法撤销"));
                }
            },

            // 20 面板触发的网格大小调整回调（绝对行, 列）
            [this](int rows, int cols) {
                resizeGrid(rows, cols);
            },

            // 21 截图
            [this]() { takeScreenshot(); },

            // 22 帮助
            [this]() { showHelp(); },

            // 23 复制
            [this]() { copySelection(); },

            // 24 粘贴
            [this]() { pasteClipboardAtMouse(); }
        );
    }

    // 播放/暂停切换
    void togglePlayPause() {
        isPlaying = !isPlaying;
        controlPanel->setPlaying(isPlaying);
        controlPanel->setStatus(isPlaying ? wstring_to_utf8(L"模拟运行中...") : wstring_to_utf8(L"模拟已暂停"));
        if (isPlaying) clock.restart();
    }

    // 单步
    void step() {
        world->step();
        updateStats();
        controlPanel->setStatus(wstring_to_utf8(L"单步执行完成"));
    }

    // 清除
    void clear() {
        world->clear();
        gridView->update();
        updateStats();
        controlPanel->setStatus(wstring_to_utf8(L"网格已清除"));
    }

    // 随机
    void randomize(float density = 0.3f) {
        world->randomize(density);
        gridView->update();
        updateStats();
        controlPanel->setStatus(wstring_to_utf8(L"随机初始化完成"));
    }

    // 保存（自定义格式）
    void saveToFile() {
        std::string filename = "life_save.txt";
        if (world->saveToFile(filename, true)) controlPanel->setStatus(wstring_to_utf8(L"保存成功: ") + filename);
        else controlPanel->setStatus(wstring_to_utf8(L"保存失败"));
    }

    // 加载（自定义格式）
    void loadFromFile() {
        std::string filename = "life_save.txt";
        if (world->loadFromFile(filename)) {
            gridView->update();
            updateStats();
            controlPanel->setGridSizeInputs(world->getHeight(), world->getWidth());
            controlPanel->setStatus(wstring_to_utf8(L"加载成功: ") + filename);
        } else controlPanel->setStatus(wstring_to_utf8(L"加载失败"));
    }

    // 保存为 RLE
    void saveAsRLE() {
        std::string filename = "pattern.rle";
        if (world->saveAsRLE(filename)) controlPanel->setStatus(wstring_to_utf8(L"RLE保存成功: ") + filename);
        else controlPanel->setStatus(wstring_to_utf8(L"RLE保存失败"));
    }

    // 从 RLE 加载
    void loadFromRLE() {
        std::string filename = "pattern.rle";
        if (world->loadFromRLE(filename)) {
            gridView->update();
            updateStats();
            controlPanel->setStatus(wstring_to_utf8(L"RLE加载成功: ") + filename);
        } else controlPanel->setStatus(wstring_to_utf8(L"RLE加载失败"));
    }

    // 插入预置（中心）
    void insertPattern(const std::string& pattern) {
        int centerX = world->getHeight() / 2;
        int centerY = world->getWidth() / 2;

        if (pattern == "glider") {
            world->pushHistory();
            world->insertGlider(centerX, centerY);
            controlPanel->setStatus(wstring_to_utf8(L"滑翔机已插入到中心"));
        }
        else if (pattern == "blinker") {
            world->pushHistory();
            world->insertBlinker(centerX, centerY);
            controlPanel->setStatus(wstring_to_utf8(L"闪烁器已插入到中心"));
        }
        else if (pattern == "gliderGun") {
            world->pushHistory();
            world->insertGliderGun(centerX - 5, centerY - 18);
            controlPanel->setStatus(wstring_to_utf8(L"滑翔机炮已插入"));
        }

        gridView->update();
        updateStats();
    }

    void zoomIn() {
        gridView->zoom(1.2f, sf::Vector2f(400, 400));
    }

    void zoomOut() {
        gridView->zoom(0.8f, sf::Vector2f(400, 400));
    }

    // 更新统计信息显示
    void updateStats() {
        int generation = world->getGeneration();
        int aliveCount = world->getAliveCount();
        float density = world->getdensity();

        std::string rule = world->getRules() ? world->getRules()->getRuleString() : "B3/S23";
        std::wstring boundary;

        switch (world->getBoundaryType()) {
        case CellWorld::TOROIDAL: boundary = L"环绕"; break;
        case CellWorld::FIXED: boundary = L"固定"; break;
        case CellWorld::INFINITE: boundary = L"无限"; break;
        case CellWorld::REFLECTIVE: boundary = L"反射"; break;
        default: boundary = L"未知";
        }

        controlPanel->updateStats(generation, aliveCount, density, rule, wstring_to_utf8(boundary));
    }

    // 截图
    void takeScreenshot() {
        try {
            sf::Texture texture;
            texture.create(window.getSize().x, window.getSize().y);
            texture.update(window);
            sf::Image screenshot = texture.copyToImage();
            std::string filename = "screenshot_" + std::to_string(static_cast<unsigned long>(std::time(nullptr))) + ".png";
            if (screenshot.saveToFile(filename)) {
                controlPanel->setStatus(wstring_to_utf8(L"已保存截图: ") + filename);
            } else {
                controlPanel->setStatus(wstring_to_utf8(L"截图保存失败"));
            }
        } catch (...) {
            controlPanel->setStatus(wstring_to_utf8(L"截图时发生异常"));
        }
    }

    void showHelp() {
        controlPanel->setStatus(wstring_to_utf8(L"帮助: F2 保存 F3 加载 F5 截图 F6 复制 F7 粘贴 0 重置速度 F8 基准测试"));
        std::cout << "Help: F2 Save, F3 Load, \nF5 Screenshot, F6 Copy Selection, \nF7 Paste, 0 Reset Speed, F8 Benchmark\n";
    }

    // 复制选区到剪贴板
    void copySelection() {
        if (!gridView) { controlPanel->setStatus(wstring_to_utf8(L"复制失败: 无视图")); return; }
        int sx, sy, ex, ey;
        gridView->getSelectedRegion(sx, sy, ex, ey);
        if (sx > ex || sy > ey) {
            controlPanel->setStatus(wstring_to_utf8(L"无选区可复制"));
            return;
        }
        clipboard.clear();
        world->copyRegion(sx, sy, ex, ey, clipboard);
        if (clipboard.empty()) {
            controlPanel->setStatus(wstring_to_utf8(L"复制到剪贴板：空"));
        } else {
            controlPanel->setStatus(wstring_to_utf8(L"已复制区域到剪贴板"));
        }
    }

    // 粘贴剪贴板到鼠标位置
    void pasteClipboardAtMouse() {
        if (clipboard.empty()) {
            controlPanel->setStatus(wstring_to_utf8(L"粘贴失败：剪贴板为空"));
            return;
        }
        sf::Vector2i mousePosPx = sf::Mouse::getPosition(window);
        sf::Vector2f mousePosF(static_cast<float>(mousePosPx.x), static_cast<float>(mousePosPx.y));
        auto worldPosPair = gridView->screenToWorld(mousePosF.x, mousePosF.y);
        int wx = worldPosPair.first;
        int wy = worldPosPair.second;
        world->pushHistory();
        world->pasteRegion(wx, wy, clipboard);
        gridView->update();
        updateStats();
        controlPanel->setStatus(wstring_to_utf8(L"已将剪贴板内容粘贴到当前位置"));
    }
};

// resizeGrid 的成员函数实现
void GameOfLifeApp::resizeGrid(int newRows, int newCols) {
    int rows = std::max(10, newRows);
    int cols = std::max(10, newCols);

    world->pushHistory();
    world->resize(rows, cols);
    gridView->setWorld(world);
    gridView->update();
    updateStats();
    // 同步 ControlPanel 的 rows/cols 输入框显示
    controlPanel->setGridSizeInputs(rows, cols);
    controlPanel->setStatus(wstring_to_utf8(L"网格大小已调整为: ") + std::to_string(cols) + "x" + std::to_string(rows));
}

int main() {
    try {
        GameOfLifeApp app;
		// 仅用于基准测试
        // double t = app.benchmarkGenerations(1000);
        // std::cout << "Elapsed for 1000 generations: " << t << " s\n";
        // return 0;
        app.run();
    }
    catch (const std::exception& e) {
        std::cerr << wstring_to_utf8(L"错误: ") << e.what() << std::endl;
        return 1;
    }
    return 0;
}
