// 控制面板实现：包含按钮、滑块、提示（tooltip）、主题切换与输入控件的逻辑
// 负责：界面布局、用户交互（点击/悬停/输入）、将用户操作通过回调通知上层应用
#include "ControlPanel.h"
#include <iostream>
#include <locale>
#include <ctime>
#include <codecvt>
#ifdef _WIN32
#include <windows.h>
#endif

// UTF-8 -> wstring 辅助
static std::wstring utf8_to_wstring(const std::string& str) {
#ifdef _WIN32
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), nullptr, 0);
    if (size_needed <= 0) return std::wstring();
    std::wstring wstr(size_needed, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), &wstr[0], size_needed);
    return wstr;
#else
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    return conv.from_bytes(str);
#endif
}

/* Button类实现 */

// Button 构造：设置形状、文字、默认颜色与文本位置
Button::Button(const sf::Vector2f& position, const sf::Vector2f& size,
    const sf::String& label, sf::Font& font, unsigned int characterSize)
    : isActive(false), isVisible(true) {

    shape.setPosition(position);
    shape.setSize(size);

    text.setFont(font);
    text.setString(label);
    text.setCharacterSize(characterSize);

    const float padding = 12.0f;
    sf::FloatRect textBounds = text.getLocalBounds();
    float textX = position.x + padding;
    float textY = position.y + (size.y - textBounds.height) / 2.0f - textBounds.top;
    text.setOrigin(0.0f, 0.0f);
    text.setPosition(textX, textY);

    // 默认颜色
    defaultColor = sf::Color(70, 70, 70);
    hoverColor = sf::Color(100, 100, 100);
    activeColor = sf::Color(50, 150, 50);

    shape.setFillColor(defaultColor);
    text.setFillColor(sf::Color::White);
}

// 颜色设置
void Button::setColors(const sf::Color& defaultColor,
    const sf::Color& hoverColor,
    const sf::Color& activeColor) {
    this->defaultColor = defaultColor;
    this->hoverColor = hoverColor;
    this->activeColor = activeColor;
}

// 重设位置并同步文字位置
void Button::setPosition(const sf::Vector2f& position) {
    shape.setPosition(position);
    sf::Vector2f size = shape.getSize();
    const float padding = 12.0f;
    sf::FloatRect textBounds = text.getLocalBounds();
    float textX = position.x + padding;
    float textY = position.y + (size.y - textBounds.height) / 2.0f - textBounds.top;
    text.setOrigin(0.0f, 0.0f);
    text.setPosition(textX, textY);
}

// 更新文本并重新对齐
void Button::setText(const sf::String& label) {
    text.setString(label);
    sf::FloatRect textBounds = text.getLocalBounds();
    const float padding = 12.0f;
    sf::Vector2f pos = shape.getPosition();
    sf::Vector2f size = shape.getSize();
    float textX = pos.x + padding;
    float textY = pos.y + (size.y - textBounds.height) / 2.0f - textBounds.top;
    text.setOrigin(0.0f, 0.0f);
    text.setPosition(textX, textY);
}

void Button::setActive(bool active) {
    isActive = active;
}

void Button::setVisible(bool visible) {
    isVisible = visible;
}

// 判断点是否在按钮内
bool Button::contains(const sf::Vector2f& point) const {
    return shape.getGlobalBounds().contains(point);
}

// 鼠标是否在按钮上（同时检查可见性）
bool Button::isMouseOver(const sf::Vector2f& mousePos) const {
    return isVisible && shape.getGlobalBounds().contains(mousePos);
}

// 判断是否为点击（mousePressed 为当前帧按下状态）
bool Button::isPressed(const sf::Vector2f& mousePos, bool mousePressed) const {
    return isVisible && mousePressed && shape.getGlobalBounds().contains(mousePos);
}

// 每帧更新外观（根据悬停/激活状态切换颜色）
void Button::update(const sf::Vector2f& mousePos) {
    if (!isVisible) return;
    if (isActive) shape.setFillColor(activeColor);
    else if (shape.getGlobalBounds().contains(mousePos)) shape.setFillColor(hoverColor);
    else shape.setFillColor(defaultColor);
}

// 绘制
void Button::draw(sf::RenderWindow& window) const {
    if (!isVisible) return;
    window.draw(shape);
    window.draw(text);
}

// 更换字体后重置文本位置
void Button::setFont(sf::Font& font) {
    text.setFont(font);
    sf::FloatRect textBounds = text.getLocalBounds();
    sf::Vector2f pos = shape.getPosition();
    sf::Vector2f size = shape.getSize();
    const float padding = 12.0f;
    float textX = pos.x + padding;
    float textY = pos.y + (size.y - textBounds.height) / 2.0f - textBounds.top;
    text.setOrigin(0.0f, 0.0f);
    text.setPosition(textX, textY);
}


/* Slider 实现 */

// 构造：创建轨道与滑块并设置初值
Slider::Slider(const sf::Vector2f& position, float length,
    float minVal, float maxVal, float initialValue)
    : minValue(minVal), maxValue(maxVal), currentValue(initialValue), dragging(false) {

    track.setPosition(position);
    track.setSize(sf::Vector2f(length, 6.0f));
    track.setFillColor(sf::Color(100, 100, 100));

    thumb.setRadius(10.0f);
    thumb.setFillColor(sf::Color(200, 200, 200));

    setValue(initialValue);
}

// 设置颜色
void Slider::setColors(const sf::Color& trackColor, const sf::Color& thumbColor) {
    track.setFillColor(trackColor);
    thumb.setFillColor(thumbColor);
}

// 重设位置并同步滑块
void Slider::setPosition(const sf::Vector2f& position) {
    track.setPosition(position);
    setValue(currentValue);
}

// 判断点是否在滑动条或滑块上
bool Slider::contains(const sf::Vector2f& point) const {
    return track.getGlobalBounds().contains(point) || thumb.getGlobalBounds().contains(point);
}

bool Slider::isMouseOver(const sf::Vector2f& mousePos) const {
    return track.getGlobalBounds().contains(mousePos) || thumb.getGlobalBounds().contains(mousePos);
}

// 每帧更新：根据鼠标拖拽调整数值
void Slider::update(const sf::Vector2f& mousePos, bool mousePressed) {
    if (dragging) {
        if (mousePressed) {
            float relativeX = mousePos.x - track.getPosition().x;
            relativeX = std::max(0.0f, std::min(relativeX, track.getSize().x));
            float t = relativeX / track.getSize().x;
            setValue(minValue + t * (maxValue - minValue));
        } else {
            dragging = false;
        }
    } else if (mousePressed && (thumb.getGlobalBounds().contains(mousePos) || track.getGlobalBounds().contains(mousePos))) {
        float relativeX = mousePos.x - track.getPosition().x;
        relativeX = std::max(0.0f, std::min(relativeX, track.getSize().x));
        float t = relativeX / track.getSize().x;
        setValue(minValue + t * (maxValue - minValue));
        dragging = true;
    }
}

// 绘制滑动条与滑块
void Slider::draw(sf::RenderWindow& window) const {
    window.draw(track);
    window.draw(thumb);
}

// 设置滑动值并定位滑块
void Slider::setValue(float value) {
    currentValue = std::max(minValue, std::min(maxValue, value));
    float t = (currentValue - minValue) / (maxValue - minValue);
    float thumbX = track.getPosition().x + t * track.getSize().x;
    thumb.setPosition(thumbX - thumb.getRadius(), track.getPosition().y - thumb.getRadius() + (track.getSize().y / 2.0f));
}


/* ControlPanel 构造与初始化 */

// 构造：创建所有控件、加载字体、初始化布局与提示信息
ControlPanel::ControlPanel(const sf::Vector2f& position, const sf::Vector2f& size)
    : panel(),
    playPauseBtn(sf::Vector2f(20, 20), sf::Vector2f(140, 40), sf::String(L"播放/暂停"), font),
    stepBtn(sf::Vector2f(170, 20), sf::Vector2f(140, 40), sf::String(L"单步"), font),
    clearBtn(sf::Vector2f(320, 20), sf::Vector2f(140, 40), sf::String(L"清除"), font),
    randomBtn(sf::Vector2f(20, 70), sf::Vector2f(140, 40), sf::String(L"随机"), font),
    saveBtn(sf::Vector2f(170, 70), sf::Vector2f(140, 40), sf::String(L"保存"), font),
    loadBtn(sf::Vector2f(320, 70), sf::Vector2f(140, 40), sf::String(L"加载"), font),
    saveRLEBtn(sf::Vector2f(20, 120), sf::Vector2f(140, 40), sf::String(L"保存RLE"), font),
    loadRLEBtn(sf::Vector2f(170, 120), sf::Vector2f(140, 40), sf::String(L"加载RLE"), font),
    gliderBtn(sf::Vector2f(20, 170), sf::Vector2f(140, 40), sf::String(L"滑翔机"), font),
    blinkerBtn(sf::Vector2f(170, 170), sf::Vector2f(140, 40), sf::String(L"闪烁器"), font),
    gliderGunBtn(sf::Vector2f(320, 170), sf::Vector2f(140, 40), sf::String(L"滑翔机炮"), font),
    toroidalBtn(sf::Vector2f(20, 220), sf::Vector2f(140, 40), sf::String(L"环绕"), font),
    fixedBtn(sf::Vector2f(170, 220), sf::Vector2f(140, 40), sf::String(L"固定"), font),
    infiniteBtn(sf::Vector2f(320, 220), sf::Vector2f(140, 40), sf::String(L"无限"), font),
    reflectiveBtn(sf::Vector2f(20, 270), sf::Vector2f(140, 40), sf::String(L"反射"), font),
    classicRuleBtn(sf::Vector2f(170, 270), sf::Vector2f(140, 40), sf::String(L"经典"), font),
    highlifeRuleBtn(sf::Vector2f(320, 270), sf::Vector2f(140, 40), sf::String(L"高生命"), font),
    seedsRuleBtn(sf::Vector2f(20, 320), sf::Vector2f(140, 40), sf::String(L"种子"), font),
    mazeRuleBtn(sf::Vector2f(170, 320), sf::Vector2f(140, 40), sf::String(L"迷宫"), font),
    diamondRuleBtn(sf::Vector2f(320, 320), sf::Vector2f(140, 40), sf::String(L"钻石"), font),
    rotateBtn(sf::Vector2f(20, 370), sf::Vector2f(140, 40), sf::String(L"旋转"), font),
    flipHBtn(sf::Vector2f(170, 370), sf::Vector2f(140, 40), sf::String(L"水平翻转"), font),
    flipVBtn(sf::Vector2f(320, 370), sf::Vector2f(140, 40), sf::String(L"垂直翻转"), font),
    zoomInBtn(sf::Vector2f(20, 420), sf::Vector2f(140, 40), sf::String(L"放大"), font),
    zoomOutBtn(sf::Vector2f(170, 420), sf::Vector2f(140, 40), sf::String(L"缩小"), font),
    themeBtn(sf::Vector2f(320, 420), sf::Vector2f(140, 40), sf::String(L"切换主题"), font),
    // 取消/撤销
    cancelBtn(sf::Vector2f(20, 1000), sf::Vector2f(140, 40), sf::String(L"取消预置"), font),
    undoBtn(sf::Vector2f(170, 1000), sf::Vector2f(140, 40), sf::String(L"撤销"), font),
    // 规则输入与应用
    ruleInputBox(), ruleInputText(), ruleInputBuffer(), ruleInputActive(false),
    applyRuleBtn(sf::Vector2f(20, 550), sf::Vector2f(140, 36), sf::String(L"应用规则"), font),
    // 网格大小输入（行/列）及应用按钮
    rowsInputBox(), colsInputBox(), rowsInputText(), colsInputText(),
    rowsInputBuffer("100"), colsInputBuffer("80"), rowsInputActive(false), colsInputActive(false),
    applyResizeBtn(sf::Vector2f(170, 550), sf::Vector2f(140, 36), sf::String(L"应用网格大小"), font),
    speedSlider(sf::Vector2f(20, 680), 300.0f, 0.1f, 10.0f, 1.0f),
    densitySlider(sf::Vector2f(20, 740), 300.0f, 0.0f, 1.0f, 0.3f),
    isPlaying(false), currentSpeed(1.0f),
    hoveredButtonId(-1), hoverElapsed(0.0f), showTooltip(false), lastMousePos(0,0),
    cursorTimer(0.0f), cursorVisible(true),
    currentThemeIndex(0),
    themeList({"Classic","Monokai","Solarized","Rainbow"}) {

    // 面板样式
    panel.setPosition(sf::Vector2f(0, 0));
    panel.setSize(size);
    panel.setFillColor(sf::Color(40, 40, 40));
    panel.setOutlineColor(sf::Color(80, 80, 80));
    panel.setOutlineThickness(2.0f);

    // 加载字体（尽量支持中文）
    std::vector<std::string> fontCandidates = {
        "fonts/NotoSansSC-Regular.otf",
        "fonts/NotoSansSC-Regular.ttf",
        "fonts/NotoSansSC-Regular.ttc",
        "Arial.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/SimHei.ttf",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };
    bool fontLoaded = false;
    for (const auto& path : fontCandidates) {
        if (font.loadFromFile(path)) { fontLoaded = true; break; }
    }
    if (!fontLoaded) std::cerr << "警告: 未加载到支持中文的字体，界面中文可能显示异常\n";

    // 统计文本与状态
    generationText.setFont(font); generationText.setCharacterSize(22); generationText.setFillColor(sf::Color::White); generationText.setPosition(20, 660);
    aliveCountText.setFont(font); aliveCountText.setCharacterSize(22); aliveCountText.setFillColor(sf::Color::White); aliveCountText.setPosition(20, 690);
    densityText.setFont(font); densityText.setCharacterSize(22); densityText.setFillColor(sf::Color::White); densityText.setPosition(20, 720);
    ruleText.setFont(font); ruleText.setCharacterSize(22); ruleText.setFillColor(sf::Color::White); ruleText.setPosition(20, 750);
    boundaryText.setFont(font); boundaryText.setCharacterSize(22); boundaryText.setFillColor(sf::Color::White); boundaryText.setPosition(20, 780);

    statusText.setFont(font);
    statusText.setCharacterSize(22);
    statusText.setFillColor(sf::Color::Yellow);
    statusText.setOutlineColor(sf::Color::Black);
    statusText.setOutlineThickness(1.0f);
    statusText.setPosition(20, 810);

    // 主题显示文本（新增）
    themeText.setFont(font);
    themeText.setCharacterSize(20);
    themeText.setFillColor(sf::Color::Cyan);
    themeTextOffset = sf::Vector2f(20, 940);
    themeText.setPosition(themeTextOffset);
    // 显示初始主题文字
    themeText.setString(sf::String(std::wstring(L"主题: ") + utf8_to_wstring(themeList[currentThemeIndex])));

    // 其余控件初始化...
    ruleInputBox.setSize(sf::Vector2f(300.0f, 32.0f));
    ruleInputBox.setFillColor(sf::Color(60,60,60));
    ruleInputBox.setOutlineColor(sf::Color(120,120,120));
    ruleInputBox.setOutlineThickness(1.0f);

    ruleInputText.setFont(font);
    ruleInputText.setCharacterSize(18);
    ruleInputText.setFillColor(sf::Color::White);
    ruleInputBuffer = "B3/S23";
    ruleInputText.setString(sf::String(ruleInputBuffer));

    // 网格大小输入视觉
    rowsInputBox.setSize(sf::Vector2f(120.0f, 28.0f));
    rowsInputBox.setFillColor(sf::Color(60,60,60));
    rowsInputBox.setOutlineColor(sf::Color(120,120,120));
    rowsInputBox.setOutlineThickness(1.0f);
    colsInputBox.setSize(sf::Vector2f(120.0f, 28.0f));
    colsInputBox.setFillColor(sf::Color(60,60,60));
    colsInputBox.setOutlineColor(sf::Color(120,120,120));
    colsInputBox.setOutlineThickness(1.0f);

    rowsInputText.setFont(font);
    rowsInputText.setCharacterSize(16);
    rowsInputText.setFillColor(sf::Color::White);
    rowsInputText.setString(sf::String(rowsInputBuffer));

    colsInputText.setFont(font);
    colsInputText.setCharacterSize(16);
    colsInputText.setFillColor(sf::Color::White);
    colsInputText.setString(sf::String(colsInputBuffer));

    // 偏移记录（先从控件获取默认偏移）
    playPauseOffset = playPauseBtn.getPosition();
    stepOffset = stepBtn.getPosition();
    clearOffset = clearBtn.getPosition();
    randomOffset = randomBtn.getPosition();
    saveOffset = saveBtn.getPosition();
    loadOffset = loadBtn.getPosition();
    saveRLEOffset = saveRLEBtn.getPosition();
    loadRLEOffset = loadRLEBtn.getPosition();

    gliderOffset = gliderBtn.getPosition();
    blinkerOffset = blinkerBtn.getPosition();
    gliderGunOffset = gliderGunBtn.getPosition();

    toroidalOffset = toroidalBtn.getPosition();
    fixedOffset = fixedBtn.getPosition();
    infiniteOffset = infiniteBtn.getPosition();
    reflectiveOffset = reflectiveBtn.getPosition();

    classicRuleOffset = classicRuleBtn.getPosition();
    highlifeRuleOffset = highlifeRuleBtn.getPosition();
    seedsRuleOffset = seedsRuleBtn.getPosition();
    mazeRuleOffset = mazeRuleBtn.getPosition();
    diamondRuleOffset = diamondRuleBtn.getPosition();

    rotateOffset = rotateBtn.getPosition();
    flipHOffset = flipHBtn.getPosition();
    flipVOffset = flipVBtn.getPosition();
    zoomInOffset = zoomInBtn.getPosition();
    zoomOutOffset = zoomOutBtn.getPosition();

    ruleInputBoxOffset = sf::Vector2f(20, 470);
    applyRuleOffset = applyRuleBtn.getPosition();

    rowsInputBoxOffset = sf::Vector2f(20, 510);
    colsInputBoxOffset = sf::Vector2f(150, 510);
    applyResizeOffset = applyResizeBtn.getPosition();

    speedSliderOffset = sf::Vector2f(20, 640);
    densitySliderOffset = sf::Vector2f(20, 700);

    generationTextOffset = sf::Vector2f(20, 760);
    aliveCountTextOffset = sf::Vector2f(20, 790);
    densityTextOffset = sf::Vector2f(20, 820);
    ruleTextOffset = sf::Vector2f(20, 850);
    boundaryTextOffset = sf::Vector2f(20, 880);
    statusTextOffset = sf::Vector2f(20, 910);

    cancelOffset = cancelBtn.getPosition();
    undoOffset = undoBtn.getPosition();

    setPosition(position);

    classicRuleBtn.setActive(true);
    toroidalBtn.setActive(true);

    // tooltip 初始化
    initTooltips();
}

bool ControlPanel::loadFont(const std::string& fontPath) {
    if (fontPath.empty()) {
        return font.loadFromFile("arial.ttf");
    }
    return font.loadFromFile(fontPath);
}

void ControlPanel::initTooltips() {
    tooltipMap.clear();
    // 为按钮分配 ID（用于 tooltip），使用宽字符串字面量以避免中文乱码
    tooltipMap[1] = TooltipInfo(L"播放/暂停", L"Space", L"开始或暂停模拟");
    tooltipMap[2] = TooltipInfo(L"单步", L"Right", L"执行一代");
    tooltipMap[3] = TooltipInfo(L"清除", L"C", L"清空网格");
    tooltipMap[4] = TooltipInfo(L"随机", L"R", L"随机初始化网格");
    tooltipMap[5] = TooltipInfo(L"保存", L"S", L"保存当前状态到文件");
    tooltipMap[6] = TooltipInfo(L"加载", L"L", L"从文件加载状态");
    tooltipMap[7] = TooltipInfo(L"应用规则", L"Enter", L"将输入的规则字符串应用到模拟");
    tooltipTextTitle.setFont(font); tooltipTextTitle.setCharacterSize(16); tooltipTextTitle.setFillColor(sf::Color::White);
    tooltipTextBody.setFont(font); tooltipTextBody.setCharacterSize(14); tooltipTextBody.setFillColor(sf::Color::White);
    tooltipBg.setFillColor(sf::Color(20,20,20,220));
    tooltipBg.setOutlineColor(sf::Color(200,200,200,180));
    tooltipBg.setOutlineThickness(1.0f);
}

void ControlPanel::startHover(int id) {
    if (hoveredButtonId != id) {
        hoveredButtonId = id;
        hoverElapsed = 0.0f;
        showTooltip = false;
    }
}

void ControlPanel::resetHover() {
    hoveredButtonId = -1;
    hoverElapsed = 0.0f;
    showTooltip = false;
}

void ControlPanel::setCallbacks(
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
    std::function<void(int,int)> gridResize,
    std::function<void()> screenshot,
    std::function<void()> help,
    std::function<void()> copy,
    std::function<void()> paste) {

    onPlayPause = playPause;
    onStep = step;
    onClear = clear;
    onRandom = random;
    onSave = save;
    onLoad = load;
    onSaveRLE = saveRLE;
    onLoadRLE = loadRLE;
    onInsertGlider = insertGlider;
    onInsertBlinker = insertBlinker;
    onInsertGliderGun = insertGliderGun;
    onBoundaryChange = boundaryChange;
    onRuleChange = ruleChange;
    onRotate = rotate;
    onFlip = flip;
    onSpeedChange = speedChange;
    onZoom = zoom;
    onCancelPreview = cancelPreview;
    onUndo = undo;

    // 网格大小调整回调
    onGridResize = gridResize;

    // 额外回调
    onScreenshot = screenshot;
    onHelp = help;
    onCopy = copy;
    onPaste = paste;
}

void ControlPanel::setPosition(const sf::Vector2f& position) {
    panel.setPosition(position);
    playPauseBtn.setPosition(position + playPauseOffset);
    stepBtn.setPosition(position + stepOffset);
    clearBtn.setPosition(position + clearOffset);
    randomBtn.setPosition(position + randomOffset);
    saveBtn.setPosition(position + saveOffset);
    loadBtn.setPosition(position + loadOffset);
    saveRLEBtn.setPosition(position + saveRLEOffset);
    loadRLEBtn.setPosition(position + loadRLEOffset);

    gliderBtn.setPosition(position + gliderOffset);
    blinkerBtn.setPosition(position + blinkerOffset);
    gliderGunBtn.setPosition(position + gliderGunOffset);

    toroidalBtn.setPosition(position + toroidalOffset);
    fixedBtn.setPosition(position + fixedOffset);
    infiniteBtn.setPosition(position + infiniteOffset);
    reflectiveBtn.setPosition(position + reflectiveOffset);

    classicRuleBtn.setPosition(position + classicRuleOffset);
    highlifeRuleBtn.setPosition(position + highlifeRuleOffset);
    seedsRuleBtn.setPosition(position + seedsRuleOffset);
    mazeRuleBtn.setPosition(position + mazeRuleOffset);
    diamondRuleBtn.setPosition(position + diamondRuleOffset);

    rotateBtn.setPosition(position + rotateOffset);
    flipHBtn.setPosition(position + flipHOffset);
    flipVBtn.setPosition(position + flipVOffset);
    zoomInBtn.setPosition(position + zoomInOffset);
    zoomOutBtn.setPosition(position + zoomOutOffset);

    // 主题按钮位置
    themeBtn.setPosition(position + sf::Vector2f(320, 420));
    themeText.setPosition(position + themeTextOffset);

    speedSlider.setPosition(position + speedSliderOffset);
    densitySlider.setPosition(position + densitySliderOffset);

    generationText.setPosition(position + generationTextOffset);
    aliveCountText.setPosition(position + aliveCountTextOffset);
    densityText.setPosition(position + densityTextOffset);
    ruleText.setPosition(position + ruleTextOffset);
    boundaryText.setPosition(position + boundaryTextOffset);
    statusText.setPosition(position + statusTextOffset);

    cancelBtn.setPosition(position + cancelOffset);
    undoBtn.setPosition(position + undoOffset);

    ruleInputBox.setPosition(position + ruleInputBoxOffset);
    ruleInputText.setPosition(position + ruleInputBoxOffset + sf::Vector2f(6.0f, 4.0f));
    applyRuleBtn.setPosition(position + applyRuleOffset);

    rowsInputBox.setPosition(position + rowsInputBoxOffset);
    colsInputBox.setPosition(position + colsInputBoxOffset);
    rowsInputText.setPosition(position + rowsInputBoxOffset + sf::Vector2f(6.0f, 4.0f));
    colsInputText.setPosition(position + colsInputBoxOffset + sf::Vector2f(6.0f, 4.0f));
    applyResizeBtn.setPosition(position + applyResizeOffset);
}

void ControlPanel::setSize(const sf::Vector2f& size) {
    panel.setSize(size);
}

void ControlPanel::handleTextEntered(sf::Uint32 unicode) {
    // 支持规则/行数/列数输入
    if (ruleInputActive) {
        if (unicode == 13) return;
        if (unicode == 8) { // 退格
            if (!ruleInputBuffer.empty()) ruleInputBuffer.pop_back();
        } else if (unicode >= 32) {
            ruleInputBuffer.push_back(static_cast<char>(unicode));
        }
        ruleInputText.setString(sf::String(ruleInputBuffer + (cursorVisible ? "|" : "")));
    } else if (rowsInputActive) {
        if (unicode == 13) return;
        if (unicode == 8) {
            if (!rowsInputBuffer.empty()) rowsInputBuffer.pop_back();
        } else if (unicode >= '0' && unicode <= '9') {
            rowsInputBuffer.push_back(static_cast<char>(unicode));
        }
        rowsInputText.setString(sf::String(rowsInputBuffer + (cursorVisible ? "|" : "")));
    } else if (colsInputActive) {
        if (unicode == 13) return;
        if (unicode == 8) {
            if (!colsInputBuffer.empty()) colsInputBuffer.pop_back();
        } else if (unicode >= '0' && unicode <= '9') {
            colsInputBuffer.push_back(static_cast<char>(unicode));
        }
        colsInputText.setString(sf::String(colsInputBuffer + (cursorVisible ? "|" : "")));
    }
}

void ControlPanel::handleKeyPressed(sf::Keyboard::Key key) {
    // 规则输入提交处理
    if (ruleInputActive) {
        if (key == sf::Keyboard::Enter) {
            if (onRuleChange) {
                onRuleChange(ruleInputBuffer);
                ruleInputActive = false;
            }
        } else if (key == sf::Keyboard::BackSpace) {
            if (!ruleInputBuffer.empty()) ruleInputBuffer.pop_back();
            ruleInputText.setString(sf::String(ruleInputBuffer + (cursorVisible ? "|" : "")));
        }
    } else if (rowsInputActive) {
        if (key == sf::Keyboard::Enter) {
            if (onGridResize) {
                int r = rowsInputBuffer.empty() ? 10 : std::max(10, std::stoi(rowsInputBuffer));
                int c = colsInputBuffer.empty() ? 10 : std::max(10, std::stoi(colsInputBuffer));
                onGridResize(r, c);
                rowsInputActive = false;
                colsInputActive = false;
            }
        } else if (key == sf::Keyboard::BackSpace) {
            if (!rowsInputBuffer.empty()) rowsInputBuffer.pop_back();
            rowsInputText.setString(sf::String(rowsInputBuffer + (cursorVisible ? "|" : "")));
        }
    } else if (colsInputActive) {
        if (key == sf::Keyboard::Enter) {
            if (onGridResize) {
                int r = rowsInputBuffer.empty() ? 10 : std::max(10, std::stoi(rowsInputBuffer));
                int c = colsInputBuffer.empty() ? 10 : std::max(10, std::stoi(colsInputBuffer));
                onGridResize(r, c);
                rowsInputActive = false;
                colsInputActive = false;
            }
        } else if (key == sf::Keyboard::BackSpace) {
            if (!colsInputBuffer.empty()) colsInputBuffer.pop_back();
            colsInputText.setString(sf::String(colsInputBuffer + (cursorVisible ? "|" : "")));
        }
    }
}

void ControlPanel::update(const sf::Vector2f& mousePos, bool mousePressed) {
    // 每帧更新位置
    lastMousePos = mousePos;

    // 更新按钮状态
    playPauseBtn.update(mousePos);
    stepBtn.update(mousePos);
    clearBtn.update(mousePos);
    randomBtn.update(mousePos);
    saveBtn.update(mousePos);
    loadBtn.update(mousePos);
    saveRLEBtn.update(mousePos);
    loadRLEBtn.update(mousePos);
    gliderBtn.update(mousePos);
    blinkerBtn.update(mousePos);
    gliderGunBtn.update(mousePos);
    toroidalBtn.update(mousePos);
    fixedBtn.update(mousePos);
    infiniteBtn.update(mousePos);
    reflectiveBtn.update(mousePos);
    classicRuleBtn.update(mousePos);
    highlifeRuleBtn.update(mousePos);
    seedsRuleBtn.update(mousePos);
    mazeRuleBtn.update(mousePos);
    diamondRuleBtn.update(mousePos);
    rotateBtn.update(mousePos);
    flipHBtn.update(mousePos);
    flipVBtn.update(mousePos);
    zoomInBtn.update(mousePos);
    zoomOutBtn.update(mousePos);

    // 主题按钮更新
    themeBtn.update(mousePos);

    cancelBtn.update(mousePos);
    undoBtn.update(mousePos);

    applyRuleBtn.update(mousePos);
    applyResizeBtn.update(mousePos);

    speedSlider.update(mousePos, mousePressed);
    densitySlider.update(mousePos, mousePressed);

    // hover 检测
    int hoveredId = -1;
    if (playPauseBtn.isMouseOver(mousePos)) hoveredId = 1;
    else if (stepBtn.isMouseOver(mousePos)) hoveredId = 2;
    else if (clearBtn.isMouseOver(mousePos)) hoveredId = 3;
    else if (randomBtn.isMouseOver(mousePos)) hoveredId = 4;
    else if (saveBtn.isMouseOver(mousePos)) hoveredId = 5;
    else if (loadBtn.isMouseOver(mousePos)) hoveredId = 6;
    else if (applyRuleBtn.isMouseOver(mousePos)) hoveredId = 7;
    else hoveredId = -1;

    if (hoveredId != hoveredButtonId) {
        startHover(hoveredId);
    } else if (hoveredButtonId != -1) {
        hoverElapsed += 1.0f/60.0f; // 近似每帧时间
        if (!showTooltip && hoverElapsed >= 0.3f) { // 从 0.7 -> 0.3
            showTooltip = true;
        }
    }

    // 输入框激活判断
    if (mousePressed && ruleInputBox.getGlobalBounds().contains(mousePos)) {
        ruleInputActive = true;
        rowsInputActive = false;
        colsInputActive = false;
    } else if (mousePressed && rowsInputBox.getGlobalBounds().contains(mousePos)) {
        rowsInputActive = true;
        colsInputActive = false;
        ruleInputActive = false;
    } else if (mousePressed && colsInputBox.getGlobalBounds().contains(mousePos)) {
        colsInputActive = true;
        rowsInputActive = false;
        ruleInputActive = false;
    } else if (mousePressed && !panel.getGlobalBounds().contains(mousePos)) {
        // 点击面板外取消所有输入框激活
        ruleInputActive = false;
        rowsInputActive = false;
        colsInputActive = false;
    }

    // 按钮点击处理
    if (mousePressed) {
        if (playPauseBtn.isPressed(mousePos, true) && onPlayPause) {
            onPlayPause();
            isPlaying = !isPlaying;
        }
        if (stepBtn.isPressed(mousePos, true) && onStep) onStep();
        if (clearBtn.isPressed(mousePos, true) && onClear) onClear();
        if (randomBtn.isPressed(mousePos, true) && onRandom) onRandom(densitySlider.getValue());
        if (saveBtn.isPressed(mousePos, true) && onSave) onSave();
        if (loadBtn.isPressed(mousePos, true) && onLoad) onLoad();
        if (saveRLEBtn.isPressed(mousePos, true) && onSaveRLE) onSaveRLE();
        if (loadRLEBtn.isPressed(mousePos, true) && onLoadRLE) onLoadRLE();
        if (gliderBtn.isPressed(mousePos, true) && onInsertGlider) {
            onInsertGlider();
            gliderBtn.setActive(true);
        }
        if (blinkerBtn.isPressed(mousePos, true) && onInsertBlinker) {
            onInsertBlinker();
            blinkerBtn.setActive(true);
        }
        if (gliderGunBtn.isPressed(mousePos, true) && onInsertGliderGun) {
            onInsertGliderGun();
            gliderGunBtn.setActive(true);
        }

        if (cancelBtn.isPressed(mousePos, true) && onCancelPreview) {
            onCancelPreview();
        }
        if (undoBtn.isPressed(mousePos, true) && onUndo) {
            onUndo();
        }

        if (applyRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            onRuleChange(ruleInputBuffer);
            ruleInputActive = false;
            applyRuleBtn.setActive(false);
        }

        // 网格大小应用
        if (applyResizeBtn.isPressed(mousePos, true) && onGridResize) {
            int r = rowsInputBuffer.empty() ? 10 : std::max(10, std::stoi(rowsInputBuffer));
            int c = colsInputBuffer.empty() ? 10 : std::max(10, std::stoi(colsInputBuffer));
            onGridResize(r, c);
        }

        if (toroidalBtn.isPressed(mousePos, true) && onBoundaryChange) {
            toroidalBtn.setActive(true);
            fixedBtn.setActive(false);
            infiniteBtn.setActive(false);
            reflectiveBtn.setActive(false);
            onBoundaryChange("TOROIDAL");
        }
        if (fixedBtn.isPressed(mousePos, true) && onBoundaryChange) {
            toroidalBtn.setActive(false);
            fixedBtn.setActive(true);
            infiniteBtn.setActive(false);
            reflectiveBtn.setActive(false);
            onBoundaryChange("FIXED");
        }
        if (infiniteBtn.isPressed(mousePos, true) && onBoundaryChange) {
            toroidalBtn.setActive(false);
            fixedBtn.setActive(false);
            infiniteBtn.setActive(true);
            reflectiveBtn.setActive(false);
            onBoundaryChange("INFINITE");
        }
        if (reflectiveBtn.isPressed(mousePos, true) && onBoundaryChange) {
            toroidalBtn.setActive(false);
            fixedBtn.setActive(false);
            infiniteBtn.setActive(false);
            reflectiveBtn.setActive(true);
            onBoundaryChange("REFLECTIVE");
        }

        if (classicRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            classicRuleBtn.setActive(true);
            highlifeRuleBtn.setActive(false);
            seedsRuleBtn.setActive(false);
            mazeRuleBtn.setActive(false);
            diamondRuleBtn.setActive(false);
            onRuleChange("B3/S23");
        }
        if (highlifeRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            classicRuleBtn.setActive(false);
            highlifeRuleBtn.setActive(true);
            seedsRuleBtn.setActive(false);
            mazeRuleBtn.setActive(false);
            diamondRuleBtn.setActive(false);
            onRuleChange("B36/S23");
        }
        if (seedsRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            classicRuleBtn.setActive(false);
            highlifeRuleBtn.setActive(false);
            seedsRuleBtn.setActive(true);
            mazeRuleBtn.setActive(false);
            diamondRuleBtn.setActive(false);
            onRuleChange("B2/S");
        }
        if (mazeRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            classicRuleBtn.setActive(false);
            highlifeRuleBtn.setActive(false);
            seedsRuleBtn.setActive(false);
            mazeRuleBtn.setActive(true);
            diamondRuleBtn.setActive(false);
            onRuleChange("B3/S12345");
        }
        if (diamondRuleBtn.isPressed(mousePos, true) && onRuleChange) {
            classicRuleBtn.setActive(false);
            highlifeRuleBtn.setActive(false);
            seedsRuleBtn.setActive(false);
            mazeRuleBtn.setActive(false);
            diamondRuleBtn.setActive(true);
            onRuleChange("B3567/S2345");
        }

        if (rotateBtn.isPressed(mousePos, true) && onRotate) onRotate();
        if (flipHBtn.isPressed(mousePos, true) && onFlip) onFlip(true);
        if (flipVBtn.isPressed(mousePos, true) && onFlip) onFlip(false);
        if (zoomInBtn.isPressed(mousePos, true) && onZoom) onZoom(1.2f);
        if (zoomOutBtn.isPressed(mousePos, true) && onZoom) onZoom(0.8f);

        // 主题切换按钮被按下 -> 循环切换主题并调用回调
        if (themeBtn.isPressed(mousePos, true)) {
            currentThemeIndex = (currentThemeIndex + 1) % static_cast<int>(themeList.size());
            // 更新显示文字
            std::string newTheme = themeList[currentThemeIndex];
            themeText.setString(sf::String(std::wstring(L"主题: ") + utf8_to_wstring(newTheme)));
            // 先在面板内部应用主题色（按钮/文字/背景）
            applyTheme(newTheme);
            // 再通知外部（如 main）去同步 GridView 等
            if (onThemeChange) onThemeChange(newTheme);
         }
    }

    float newSpeed = speedSlider.getValue();
    if (newSpeed != currentSpeed && onSpeedChange) {
        currentSpeed = newSpeed;
        onSpeedChange(currentSpeed);
    }

    // 游标闪烁计时（每帧约 1/60 秒）
    cursorTimer += 1.0f/60.0f;
    if (cursorTimer >= 0.5f) {
        cursorVisible = !cursorVisible;
        cursorTimer = 0.0f;
    }

    // 更新文本显示（带闪烁光标）
    if (ruleInputActive) ruleInputText.setString(sf::String(ruleInputBuffer + (cursorVisible ? "|" : "")));
    else ruleInputText.setString(sf::String(ruleInputBuffer));

    if (rowsInputActive) rowsInputText.setString(sf::String(rowsInputBuffer + (cursorVisible ? "|" : "")));
    else rowsInputText.setString(sf::String(rowsInputBuffer));

    if (colsInputActive) colsInputText.setString(sf::String(colsInputBuffer + (cursorVisible ? "|" : "")));
    else colsInputText.setString(sf::String(colsInputBuffer));
}

void ControlPanel::drawTooltip(sf::RenderWindow& window)  {
    if (!showTooltip || hoveredButtonId == -1) return;
    auto it = tooltipMap.find(hoveredButtonId);
    if (it == tooltipMap.end()) return;
    const TooltipInfo& info = it->second;

    // 直接使用宽字符串（已在 TooltipInfo 中存储为 std::wstring）
    std::wstring titleW = info.title;
    std::wstring bodyW = info.shortcut + L" - " + info.description;
    tooltipTextTitle.setString(sf::String(titleW));
    tooltipTextBody.setString(sf::String(bodyW));

    sf::FloatRect t1 = tooltipTextTitle.getLocalBounds();
    sf::FloatRect t2 = tooltipTextBody.getLocalBounds();
    float padding = 8.0f;
    sf::Vector2f size(std::max(t1.width, t2.width) + padding*2, t1.height + t2.height + padding*3);

    sf::Vector2f pos = lastMousePos + sf::Vector2f(16.0f, 16.0f);
    // 大致保证在面板范围内
    tooltipBg.setSize(size);
    tooltipBg.setPosition(pos);
    tooltipTextTitle.setPosition(pos + sf::Vector2f(padding, padding));
    tooltipTextBody.setPosition(pos + sf::Vector2f(padding, padding + t1.height + 6.0f));
    window.draw(tooltipBg);
    window.draw(tooltipTextTitle);
    window.draw(tooltipTextBody);
}

void ControlPanel::draw(sf::RenderWindow& window) const {
    window.draw(panel);
    playPauseBtn.draw(window);
    stepBtn.draw(window);
    clearBtn.draw(window);
    randomBtn.draw(window);
    saveBtn.draw(window);
    loadBtn.draw(window);
    saveRLEBtn.draw(window);
    loadRLEBtn.draw(window);
    gliderBtn.draw(window);
    blinkerBtn.draw(window);
    gliderGunBtn.draw(window);
    toroidalBtn.draw(window);
    fixedBtn.draw(window);
    infiniteBtn.draw(window);
    reflectiveBtn.draw(window);
    classicRuleBtn.draw(window);
    highlifeRuleBtn.draw(window);
    seedsRuleBtn.draw(window);
    mazeRuleBtn.draw(window);
    diamondRuleBtn.draw(window);
    rotateBtn.draw(window);
    flipHBtn.draw(window);
    flipVBtn.draw(window);
    zoomInBtn.draw(window);
    zoomOutBtn.draw(window);
    // 主题按钮绘制
    themeBtn.draw(window);
    cancelBtn.draw(window);
    undoBtn.draw(window);

    // 规则输入
    window.draw(ruleInputBox);
    window.draw(ruleInputText);
    applyRuleBtn.draw(window);

    window.draw(rowsInputBox);
    window.draw(colsInputBox);
    window.draw(rowsInputText);
    window.draw(colsInputText);
    applyResizeBtn.draw(window);

    // 使用动态偏移绘制滑动条和对应标签（避免硬编码）
    sf::Text speedLabel(sf::String(L"速度:"), font, 20);
    speedLabel.setFillColor(sf::Color::White);
    speedLabel.setPosition(panel.getPosition() + sf::Vector2f(20, speedSliderOffset.y - 40));
    window.draw(speedLabel);

    sf::Text speedValue(sf::String(std::to_string(static_cast<int>(speedSlider.getValue() * 10)) + "x"), font, 20);
    speedValue.setFillColor(sf::Color::Yellow);
    speedValue.setPosition(panel.getPosition() + sf::Vector2f(340, speedSliderOffset.y));
    window.draw(speedValue);

    sf::Text densityLabel(sf::String(L"密度:"), font, 20);
    densityLabel.setFillColor(sf::Color::White);
    densityLabel.setPosition(panel.getPosition() + sf::Vector2f(20, densitySliderOffset.y - 40));
    window.draw(densityLabel);

    sf::Text densityValue(sf::String(std::to_string(static_cast<int>(densitySlider.getValue() * 100)) + "%"), font, 20);
    densityValue.setFillColor(sf::Color::Yellow);
    densityValue.setPosition(panel.getPosition() + sf::Vector2f(340, densitySliderOffset.y));
    window.draw(densityValue);

    speedSlider.draw(window);
    densitySlider.draw(window);

    window.draw(generationText);
    window.draw(aliveCountText);
    window.draw(densityText);
    window.draw(ruleText);
    window.draw(boundaryText);
    window.draw(statusText);

    // 主题文字绘制
    window.draw(themeText);

    // tooltip 绘制
    const_cast<ControlPanel*>(this)->drawTooltip(window);
}

void ControlPanel::updateStats(int generation, int aliveCount, float density,
    const std::string& rule, const std::string& boundary) {
    generationText.setString(sf::String(std::wstring(L"代数: ") + std::to_wstring(generation)));
    aliveCountText.setString(sf::String(std::wstring(L"存活: ") + std::to_wstring(aliveCount)));
    densityText.setString(sf::String(std::wstring(L"密度: ") + std::to_wstring(static_cast<int>(density * 100)) + L"%"));
    ruleText.setString(sf::String(std::wstring(L"规则: ") + utf8_to_wstring(rule)));
    boundaryText.setString(sf::String(std::wstring(L"边界: ") + utf8_to_wstring(boundary)));
}

void ControlPanel::setStatus(const std::string& status) {
    statusText.setString(sf::String(std::wstring(L"状态: ") + utf8_to_wstring(status)));
}

void ControlPanel::setPlaying(bool playing) {
    isPlaying = playing;
}

void ControlPanel::clearPatternSelection() {
    gliderBtn.setActive(false);
    blinkerBtn.setActive(false);
    gliderGunBtn.setActive(false);
    cancelBtn.setActive(false);
}
void ControlPanel::setRuleInput(const std::string& rule) {
    ruleInputBuffer = rule;
    if (ruleInputActive) ruleInputText.setString(sf::String(ruleInputBuffer + (cursorVisible ? "|" : "")));
    else ruleInputText.setString(sf::String(ruleInputBuffer));
    
}
// 外部设置 rows/cols 输入框内容（更新 buffer 与显示）
void ControlPanel::setGridSizeInputs(int rows, int cols) {
    rowsInputBuffer = std::to_string(rows);
    colsInputBuffer = std::to_string(cols);
    if (rowsInputActive) rowsInputText.setString(sf::String(rowsInputBuffer + (cursorVisible ? "|" : "")));
    else rowsInputText.setString(sf::String(rowsInputBuffer));
    if (colsInputActive) colsInputText.setString(sf::String(colsInputBuffer + (cursorVisible ? "|" : "")));
    else colsInputText.setString(sf::String(colsInputBuffer));
    
}

// 根据主题名称调整控制面板视觉风格（背景色、按钮颜色、提示文字颜色等）
void ControlPanel::applyTheme(const std::string& themeName) {
    if (themeName == "Classic") {
        panel.setFillColor(sf::Color(40, 40, 40));
        panel.setOutlineColor(sf::Color(80,80,80));
        // 常规按钮颜色
        sf::Color btnDefault(70,70,70), btnHover(100,100,100), btnActive(50,150,50);
        playPauseBtn.setColors(btnDefault, btnHover, btnActive);
        stepBtn.setColors(btnDefault, btnHover, btnActive);
        clearBtn.setColors(btnDefault, btnHover, btnActive);
        randomBtn.setColors(btnDefault, btnHover, btnActive);
        saveBtn.setColors(btnDefault, btnHover, btnActive);
        loadBtn.setColors(btnDefault, btnHover, btnActive);
        saveRLEBtn.setColors(btnDefault, btnHover, btnActive);
        loadRLEBtn.setColors(btnDefault, btnHover, btnActive);
        gliderBtn.setColors(btnDefault, btnHover, btnActive);
        blinkerBtn.setColors(btnDefault, btnHover, btnActive);
        gliderGunBtn.setColors(btnDefault, btnHover, btnActive);
        toroidalBtn.setColors(btnDefault, btnHover, btnActive);
        fixedBtn.setColors(btnDefault, btnHover, btnActive);
        infiniteBtn.setColors(btnDefault, btnHover, btnActive);
        reflectiveBtn.setColors(btnDefault, btnHover, btnActive);
        rotateBtn.setColors(btnDefault, btnHover, btnActive);
        flipHBtn.setColors(btnDefault, btnHover, btnActive);
        flipVBtn.setColors(btnDefault, btnHover, btnActive);
        zoomInBtn.setColors(btnDefault, btnHover, btnActive);
        zoomOutBtn.setColors(btnDefault, btnHover, btnActive);
        themeBtn.setColors(btnDefault, btnHover, btnActive);
        cancelBtn.setColors(btnDefault, btnHover, btnActive);
        undoBtn.setColors(btnDefault, btnHover, btnActive);
        themeText.setFillColor(sf::Color::Cyan);
    } else if (themeName == "Monokai") {
        panel.setFillColor(sf::Color(39,40,34)); // 背景
        panel.setOutlineColor(sf::Color(68,71,76));
        sf::Color btnDefault(68,71,76), btnHover(90,93,98), btnActive(249,38,114);
        playPauseBtn.setColors(btnDefault, btnHover, btnActive);
        stepBtn.setColors(btnDefault, btnHover, btnActive);
        clearBtn.setColors(btnDefault, btnHover, btnActive);
        randomBtn.setColors(btnDefault, btnHover, btnActive);
        saveBtn.setColors(btnDefault, btnHover, btnActive);
        loadBtn.setColors(btnDefault, btnHover, btnActive);
        saveRLEBtn.setColors(btnDefault, btnHover, btnActive);
        loadRLEBtn.setColors(btnDefault, btnHover, btnActive);
        gliderBtn.setColors(btnDefault, btnHover, btnActive);
        blinkerBtn.setColors(btnDefault, btnHover, btnActive);
        gliderGunBtn.setColors(btnDefault, btnHover, btnActive);
        toroidalBtn.setColors(btnDefault, btnHover, btnActive);
        fixedBtn.setColors(btnDefault, btnHover, btnActive);
        infiniteBtn.setColors(btnDefault, btnHover, btnActive);
        reflectiveBtn.setColors(btnDefault, btnHover, btnActive);
        rotateBtn.setColors(btnDefault, btnHover, btnActive);
        flipHBtn.setColors(btnDefault, btnHover, btnActive);
        flipVBtn.setColors(btnDefault, btnHover, btnActive);
        zoomInBtn.setColors(btnDefault, btnHover, btnActive);
        zoomOutBtn.setColors(btnDefault, btnHover, btnActive);
        themeBtn.setColors(btnDefault, btnHover, btnActive);
        cancelBtn.setColors(btnDefault, btnHover, btnActive);
        undoBtn.setColors(btnDefault, btnHover, btnActive);
        themeText.setFillColor(sf::Color(249,38,114));
    } else if (themeName == "Solarized") {
        panel.setFillColor(sf::Color(7,54,66));
        panel.setOutlineColor(sf::Color(88,110,117));
        sf::Color btnDefault(88,110,117), btnHover(100,130,140), btnActive(38,139,210);
        playPauseBtn.setColors(btnDefault, btnHover, btnActive);
        stepBtn.setColors(btnDefault, btnHover, btnActive);
        clearBtn.setColors(btnDefault, btnHover, btnActive);
        randomBtn.setColors(btnDefault, btnHover, btnActive);
        saveBtn.setColors(btnDefault, btnHover, btnActive);
        loadBtn.setColors(btnDefault, btnHover, btnActive);
        saveRLEBtn.setColors(btnDefault, btnHover, btnActive);
        loadRLEBtn.setColors(btnDefault, btnHover, btnActive);
        gliderBtn.setColors(btnDefault, btnHover, btnActive);
        blinkerBtn.setColors(btnDefault, btnHover, btnActive);
        gliderGunBtn.setColors(btnDefault, btnHover, btnActive);
        toroidalBtn.setColors(btnDefault, btnHover, btnActive);
        fixedBtn.setColors(btnDefault, btnHover, btnActive);
        infiniteBtn.setColors(btnDefault, btnHover, btnActive);
        reflectiveBtn.setColors(btnDefault, btnHover, btnActive);
        rotateBtn.setColors(btnDefault, btnHover, btnActive);
        flipHBtn.setColors(btnDefault, btnHover, btnActive);
        flipVBtn.setColors(btnDefault, btnHover, btnActive);
        zoomInBtn.setColors(btnDefault, btnHover, btnActive);
        zoomOutBtn.setColors(btnDefault, btnHover, btnActive);
        themeBtn.setColors(btnDefault, btnHover, btnActive);
        cancelBtn.setColors(btnDefault, btnHover, btnActive);
        undoBtn.setColors(btnDefault, btnHover, btnActive);
        themeText.setFillColor(sf::Color(38,139,210));
    } else if (themeName == "Rainbow") {
        panel.setFillColor(sf::Color(0, 0, 0));
        panel.setOutlineColor(sf::Color(255,255,255));
        sf::Color btnDefault(50,50,50), btnHover(80,80,80), btnActive(250,250,50);
        playPauseBtn.setColors(btnDefault, btnHover, btnActive);
        stepBtn.setColors(btnDefault, btnHover, btnActive);
        clearBtn.setColors(btnDefault, btnHover, btnActive);
        randomBtn.setColors(btnDefault, btnHover, btnActive);
        saveBtn.setColors(btnDefault, btnHover, btnActive);
        loadBtn.setColors(btnDefault, btnHover, btnActive);
        saveRLEBtn.setColors(btnDefault, btnHover, btnActive);
        loadRLEBtn.setColors(btnDefault, btnHover, btnActive);
        gliderBtn.setColors(btnDefault, btnHover, btnActive);
        blinkerBtn.setColors(btnDefault, btnHover, btnActive);
        gliderGunBtn.setColors(btnDefault, btnHover, btnActive);
        toroidalBtn.setColors(btnDefault, btnHover, btnActive);
        fixedBtn.setColors(btnDefault, btnHover, btnActive);
        infiniteBtn.setColors(btnDefault, btnHover, btnActive);
        reflectiveBtn.setColors(btnDefault, btnHover, btnActive);
        rotateBtn.setColors(btnDefault, btnHover, btnActive);
        flipHBtn.setColors(btnDefault, btnHover, btnActive);
        flipVBtn.setColors(btnDefault, btnHover, btnActive);
        zoomInBtn.setColors(btnDefault, btnHover, btnActive);
        zoomOutBtn.setColors(btnDefault, btnHover, btnActive);
        themeBtn.setColors(btnDefault, btnHover, btnActive);
        cancelBtn.setColors(btnDefault, btnHover, btnActive);
        undoBtn.setColors(btnDefault, btnHover, btnActive);
        themeText.setFillColor(sf::Color(255,165,0));
    }
    // 立刻刷新按钮视觉（下一帧 update 会按位置重绘）
}