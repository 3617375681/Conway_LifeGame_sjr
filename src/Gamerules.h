#ifndef GAMERULES_H
#define GAMERULES_H

#include<string>
#include<memory>
#include<vector>
#include<set>
#include<map>

class GameRules {
public:
	enum RuleType {
		CLASSIC,
		HIGHLIFE,
		SEEDS,
		MAZE,
		DIAMOND,
		CUSTOM
	};  //规则类型

	GameRules();
	GameRules(const std::string& ruleString);//使用规则字符串初始化
	GameRules(RuleType type);//从预定义规则初始化
	~GameRules();

	//规则设置
	void setRuleString(const std::string& ruleString);
	std::string getRuleString() const;

	//预定义规则
	static std::shared_ptr<GameRules> createClassicRules();
	static std::shared_ptr<GameRules> createHighLifeRules();
	static std::shared_ptr<GameRules> createSeedsRules();
	static std::shared_ptr<GameRules> createMazeRules();
	static std::shared_ptr<GameRules> createDiamondRules();

	//自定义规则设置
	void setSurvivalConditions(const std::set<int>& survivalConditions);
	void addSurvivalConditions(int neighbors);
	void removeSurvivalCondition(int condition);
	void setBirthConditions(const std::set<int>& birthConditions);
	void addBirthConditions(int neighbors);
	void removeBirthCondition(int condition);
	std::set<int> getBirthConditions() const { return birthConditions; }
	std::set<int> getSurvivalConditions() const { return survivalConditions; }

	//规则类型
	RuleType getType() const { return type; }
	void setType(RuleType t) { type = t; }
	std::string getTypeString() const;

	//规则比较
	bool operator==(const GameRules& other) const;
	bool operator!=(const GameRules& other) const;

	//规则持久化
	bool saveToFile(const std::string& filename) const;
	bool loadFromFile(const std::string& filename);

	//规则描述
	std::string getDescription() const;
	void setDescription(const std::string& desc) { description = desc; }

	//克隆规则
	std::shared_ptr<GameRules> clone() const;

private:
	RuleType type;
	std::string description;
	std::set<int> survivalConditions;
	std::set<int> birthConditions;

	void updateTypeBasedOnConditions();
	std::string generateRuleString() const;
	void parseRuleString(const std::string& ruleString);
};

//规则管理器类
class RuleManager {
public:
	RuleManager();

	//规则库管理
	void addRule(const std::string name, const std::shared_ptr<GameRules>& rule);
	void removeRule(const std::string name);
	std::shared_ptr<GameRules> getRule(const std::string name) const;

	//获取规则名
	std::vector<std::string> getRuleNames() const;

	//保存&加载规则库
	bool saveRulesToFile(const std::string& filename) const;
	bool loadRulesFromFile(const std::string& filename);

	//默认规则
	static void initializeDefaultRules(RuleManager& manager);
private:
	std::map<std::string, std::shared_ptr<GameRules>> ruleLibrary;

};

#endif