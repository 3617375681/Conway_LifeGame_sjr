// CELLWORLD_H
#ifndef CELLWORLD_H
#define CELLWORLD_H

#include <vector>
#include <string>
#include <memory>
#include <set>

// 前向声明
class GameRules;

// 模式数据结构（用于插入预置图案）
struct Pattern {
	std::string name; // 模式名
	std::string discription; // 模式描述（保留原字段名以兼容现有代码）
	int width;
	int height;
	std::vector<std::vector<bool>> shape;
	Pattern(const std::string& n, const std::string& d, int w, int h, const std::vector<std::vector<bool>>& s)
		: name(n), discription(d), width(w), height(h), shape(s) {
		// 根据实际 shape 自动设置宽高
		height = static_cast<int>(shape.size());
		width = height > 0 ? static_cast<int>(shape[0].size()) : 0;
	}
};

class CellWorld {
private:
	int rows;
	int cols;
	std::vector<std::vector<bool> > grid;
	std::vector<std::vector<bool> > nextGrid;
	int getNeighborCount(int row, int col) const;
	bool isValidCoordinate(int row, int col) const;
	bool getCellWithBoundary(int row, int col) const;
	int generation = 0;
	std::shared_ptr<GameRules> rules;
	std::vector<std::vector<std::vector<bool>>> history;
	size_t maxHistorySize = 200;
	void expandForInfiniteIfNeeded(int margin = 10);
	void expandGrid(int addTop, int addLeft, int addBottom, int addRight);
public:
	enum BoundaryType {
		TOROIDAL,//环绕
		FIXED,//固定
		INFINITE,//无限
		REFLECTIVE//反射
	};
	BoundaryType boundaryType;
	CellWorld(int r = 100, int c = 80);
	~CellWorld();

	// 单元操作接口
	void setCell(int row, int col, bool state);
	bool getCell(int row, int col) const;
	void toggleCell(int row, int col);
	void setCells(const std::vector<std::pair<int,int>>& positions,bool state);
	void clear();
	void resize(int newRows, int newCols);
	void randomize(float density = 0.3);

	// 信息获取
	int getWidth() const;
	int getHeight() const;
	int getAliveCount() const;
	float getdensity() const;
	int getGeneration() const { return generation; }

	// 边界条件
	void setBoundaryType(const std::string& type);
	BoundaryType getBoundaryType() const { return boundaryType; }
	std::string getBoundaryTypeString() const;

	// 模式操作
	void insertPattern(int startRow, int startCol, const Pattern& pattern);
	void insertPattern(int startRow, int startCol, const std::vector<std::vector<bool>>& pattern);
	void insertGlider(int startRow, int startCol);//插入滑翔机
	void insertBlinker(int startRow, int startCol);//插入闪烁器
	void insertGliderGun(int startRow, int startCol);//插入滑翔机炮

	// 规则
	void setRules(const std::shared_ptr<GameRules>& newrules);
	std::shared_ptr<GameRules> getRules() const { return rules; }

	// 文件
	bool saveToFile(const std::string& filename, bool includeRules) const;
	bool loadFromFile(const std::string& filename);
	bool saveAsRLE(const std::string& filename) const;
	bool loadFromRLE(const std::string& filename);

	// 历史与撤销
	void pushHistory();
	bool undo();

	void update();

	// 复制/粘贴区域(未实现)
	//void saveStateToHistory(std::vector<std::vector<std::vector<bool>>>& history) const;
	//bool loadStateFromHistory(const std::vector<std::vector<std::vector<bool>>>& history, int index);
	//void clearHistory(std::vector<std::vector<std::vector<bool>>>& history) const;

	// 区域操作
	void rotateGrid(bool clockwise = true);
	void flipGrid(bool horizontal = true);
	void copyRegion(int x1, int y1, int x2, int y2, std::vector<std::vector<bool>>& region) const;
	void pasteRegion(int x1, int y1, const std::vector<std::vector<bool>>& region);
	void step();

	// 统计信息
	struct Statistics {
		int generation = 0;
		int aliveCount = 0;
		float density = 0.0f;
		bool isStable = false;
		int maxPopulation = 0;
		int minPopulation = 0;
		std::vector<int> populationHistory;
	};
	Statistics getStatistics(int historySize=100) const;

	// 设置网格大小
	void setSize(int newRows, int newCols);
};

#endif // CELLWORLD_H