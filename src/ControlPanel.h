// 控制面板头文件
#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <functional>
#include <string>
#include <vector>
#include <map>
#include "CellWorld.h"
#include "Gamerules.h"

// 按钮类
class Button {
private:
    sf::RectangleShape shape;
    sf::Text text;
    sf::Color defaultColor;
    sf::Color hoverColor;
    sf::Color activeColor;
    bool isActive;
    bool isVisible;

public:
    Button(const sf::Vector2f& position, const sf::Vector2f& size,
        const sf::String& label, sf::Font& font, unsigned int characterSize = 26);

    void setFont(sf::Font& font);
    void setColors(const sf::Color& defaultColor,
        const sf::Color& hoverColor = sf::Color::Blue,
        const sf::Color& activeColor = sf::Color::Green);
    void setPosition(const sf::Vector2f& position);
    void setText(const sf::String& label);
    void setActive(bool active);
    void setVisible(bool visible);

    bool contains(const sf::Vector2f& point) const;
    bool isMouseOver(const sf::Vector2f& mousePos) const;
    bool isPressed(const sf::Vector2f& mousePos, bool mousePressed) const;

    void update(const sf::Vector2f& mousePos);
    void draw(sf::RenderWindow& window) const;

    sf::Vector2f getPosition() const { return shape.getPosition(); }
    sf::Vector2f getSize() const { return shape.getSize(); }
    bool getActive() const { return isActive; }
    bool getVisible() const { return isVisible; }
};

// 滑动条类
class Slider {
private:
    sf::RectangleShape track;
    sf::CircleShape thumb;
    float minValue;
    float maxValue;
    float currentValue;
    bool dragging;

public:
    Slider(const sf::Vector2f& position, float length,
        float minVal = 0.0f, float maxVal = 1.0f, float initialValue = 0.5f);

    void setColors(const sf::Color& trackColor, const sf::Color& thumbColor);
    void setPosition(const sf::Vector2f& position);

    bool contains(const sf::Vector2f& point) const;
    bool isMouseOver(const sf::Vector2f& mousePos) const;

    void update(const sf::Vector2f& mousePos, bool mousePressed);
    void draw(sf::RenderWindow& window) const;

    float getValue() const { return currentValue; }
    void setValue(float value);

    sf::Vector2f getPosition() const { return track.getPosition(); }
    float getLength() const { return track.getSize().x; }
};

// 提示信息结构
struct TooltipInfo {
    // 改为宽字符串以避免中文在显示时乱码
    std::wstring title;
    std::wstring shortcut;
    std::wstring description;
    TooltipInfo() = default;
    TooltipInfo(const std::wstring& t, const std::wstring& s, const std::wstring& d) : title(t), shortcut(s), description(d) {}
};

// 控制面板类
class ControlPanel {
private:
    sf::RectangleShape panel;
    sf::Font font;

    // 控制按钮
    Button playPauseBtn;
    Button stepBtn;
    Button clearBtn;
    Button randomBtn;
    Button saveBtn;
    Button loadBtn;
    Button saveRLEBtn;
    Button loadRLEBtn;

    // 模式按钮
    Button gliderBtn;
    Button blinkerBtn;
    Button gliderGunBtn;

    // 边界条件按钮
    Button toroidalBtn;
    Button fixedBtn;
    Button infiniteBtn;
    Button reflectiveBtn;

    // 规则选择按钮
    Button classicRuleBtn;
    Button highlifeRuleBtn;
    Button seedsRuleBtn;
    Button mazeRuleBtn;
    Button diamondRuleBtn;

    // 其他按钮
    Button rotateBtn;
    Button flipHBtn;
    Button flipVBtn;
    Button zoomInBtn;
    Button zoomOutBtn;

    // 新增：主题切换按钮
    Button themeBtn;
    sf::Text themeText;
    sf::Vector2f themeTextOffset;
    int currentThemeIndex;
    std::vector<std::string> themeList;

    // 取消/撤销按钮
    Button cancelBtn;
    Button undoBtn;

    // 滑动条
    Slider speedSlider;
    Slider densitySlider;

    // 规则输入（新增）
    sf::RectangleShape ruleInputBox;
    sf::Text ruleInputText;
    std::string ruleInputBuffer;
    bool ruleInputActive;
    Button applyRuleBtn;

    // 网格大小输入（行/列）
    sf::RectangleShape rowsInputBox;
    sf::RectangleShape colsInputBox;
    sf::Text rowsInputText;
    sf::Text colsInputText;
    std::string rowsInputBuffer;
    std::string colsInputBuffer;
    bool rowsInputActive;
    bool colsInputActive;
    Button applyResizeBtn;

    // 游标闪烁计时
    float cursorTimer;
    bool cursorVisible;

    // 统计信息显示
    sf::Text generationText;
    sf::Text aliveCountText;
    sf::Text densityText;
    sf::Text ruleText;
    sf::Text boundaryText;
    sf::Text statusText;

    // 回调函数
    std::function<void()> onPlayPause;
    std::function<void()> onStep;
    std::function<void()> onClear;
    std::function<void(float)> onRandom;
    std::function<void()> onSave;
    std::function<void()> onLoad;
    std::function<void()> onSaveRLE;
    std::function<void()> onLoadRLE;
    std::function<void()> onInsertGlider;
    std::function<void()> onInsertBlinker;
    std::function<void()> onInsertGliderGun;
    std::function<void(const std::string&)> onBoundaryChange;
    std::function<void(const std::string&)> onRuleChange;
    std::function<void()> onRotate;
    std::function<void(bool)> onFlip;
    std::function<void(float)> onSpeedChange;
    std::function<void(float)> onZoom;

    // 取消/撤销回调
    std::function<void()> onCancelPreview;
    std::function<void()> onUndo;

    // 额外回调：截图/帮助/复制/粘贴
    std::function<void()> onScreenshot;
    std::function<void()> onHelp;
    std::function<void()> onCopy;
    std::function<void()> onPaste;

    // 主题切换回调（外部注册）
    std::function<void(const std::string&)> onThemeChange;

    // 面板触发的网格大小调整回调（绝对行, 列）
    std::function<void(int,int)> onGridResize;

    bool isPlaying;
    float currentSpeed;

    // 偏移（相对于面板）
    sf::Vector2f playPauseOffset;
    sf::Vector2f stepOffset;
    sf::Vector2f clearOffset;
    sf::Vector2f randomOffset;
    sf::Vector2f saveOffset;
    sf::Vector2f loadOffset;
    sf::Vector2f saveRLEOffset;
    sf::Vector2f loadRLEOffset;

    sf::Vector2f gliderOffset;
    sf::Vector2f blinkerOffset;
    sf::Vector2f gliderGunOffset;

    sf::Vector2f toroidalOffset;
    sf::Vector2f fixedOffset;
    sf::Vector2f infiniteOffset;
    sf::Vector2f reflectiveOffset;

    sf::Vector2f classicRuleOffset;
    sf::Vector2f highlifeRuleOffset;
    sf::Vector2f seedsRuleOffset;
    sf::Vector2f mazeRuleOffset;
    sf::Vector2f diamondRuleOffset;

    sf::Vector2f rotateOffset;
    sf::Vector2f flipHOffset;
    sf::Vector2f flipVOffset;
    sf::Vector2f zoomInOffset;
    sf::Vector2f zoomOutOffset;

    sf::Vector2f speedSliderOffset;
    sf::Vector2f densitySliderOffset;

    sf::Vector2f generationTextOffset;
    sf::Vector2f aliveCountTextOffset;
    sf::Vector2f densityTextOffset;
    sf::Vector2f ruleTextOffset;
    sf::Vector2f boundaryTextOffset;
    sf::Vector2f statusTextOffset;

    sf::Vector2f cancelOffset;
    sf::Vector2f undoOffset;

    sf::Vector2f ruleInputBoxOffset;
    sf::Vector2f applyRuleOffset;

    // 网格输入偏移
    sf::Vector2f rowsInputBoxOffset;
    sf::Vector2f colsInputBoxOffset;
    sf::Vector2f applyResizeOffset;

    // tooltip 支持
    int hoveredButtonId; // -1 表示无
    float hoverElapsed; // 秒
    bool showTooltip;
    std::map<int, TooltipInfo> tooltipMap;
    sf::Text tooltipTextTitle;
    sf::Text tooltipTextBody;
    sf::RectangleShape tooltipBg;
    sf::Vector2f lastMousePos;

public:
    ControlPanel(const sf::Vector2f& position, const sf::Vector2f& size);

    bool loadFont(const std::string& fontPath = "");
    void setCallbacks(
        std::function<void()> playPause,
        std::function<void()> step,
        std::function<void()> clear,
        std::function<void(float)> random,
        std::function<void()> save,
        std::function<void()> load,
        std::function<void()> saveRLE,
        std::function<void()> loadRLE,
        std::function<void()> insertGlider,
        std::function<void()> insertBlinker,
        std::function<void()> insertGliderGun,
        std::function<void(const std::string&)> boundaryChange,
        std::function<void(const std::string&)> ruleChange,
        std::function<void()> rotate,
        std::function<void(bool)> flip,
        std::function<void(float)> speedChange,
        std::function<void(float)> zoom,
        std::function<void()> cancelPreview,
        std::function<void()> undo,
        // 面板触发的网格大小调整（绝对行、列）
        std::function<void(int,int)> gridResize,
        // 截图/帮助/复制/粘贴
        std::function<void()> screenshot,
        std::function<void()> help,
        std::function<void()> copy,
        std::function<void()> paste
    );

    // 主题回调注册
    void setThemeCallback(std::function<void(const std::string&)> cb) { onThemeChange = cb; }
    // 应用主题色到控制面板（改变面板、按钮、文字颜色）
    void applyTheme(const std::string& themeName);

    void setPosition(const sf::Vector2f& position);
    void setSize(const sf::Vector2f& size);
    void update(const sf::Vector2f& mousePos, bool mousePressed);
    void draw(sf::RenderWindow& window) const;

    // 外部更新面板输入框（当规则或网格尺寸由外部改变时调用）
    void setRuleInput(const std::string& rule);
    void setGridSizeInputs(int rows, int cols);

    // 文本输入处理（支持规则输入与网格输入）
    void handleTextEntered(sf::Uint32 unicode);
    void handleKeyPressed(sf::Keyboard::Key key);

    // 判断任一输入框是否处于激活状态（供主循环决定是否拦截按键）
    bool isAnyInputActive() const { return ruleInputActive || rowsInputActive || colsInputActive; }
    bool isRuleInputActive() const { return ruleInputActive; }

    void updateStats(int generation, int aliveCount, float density,
        const std::string& rule, const std::string& boundary);
    void setStatus(const std::string& status);
    void setPlaying(bool playing);

    void clearPatternSelection();
	sf::Vector2f getSize() const { return panel.getSize(); }
	sf::Vector2f getPosition() const { return panel.getPosition(); }

private:
    void initTooltips();
    void startHover(int id);
    void resetHover();
    void drawTooltip(sf::RenderWindow& window) ;
};

#endif // CONTROLPANEL_H