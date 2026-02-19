#include "Gamerules.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>


/*游戏规则*/


//构造与析构
GameRules::GameRules() : type(CLASSIC) {
	birthConditions = { 3 };
	survivalConditions = { 2, 3 };
	description = "经典生命游戏规则：B3/S23";
}

GameRules::GameRules(const std::string& ruleString) {
	setRuleString(ruleString);
}

GameRules::GameRules(RuleType type){
	setType(type);
}

GameRules::~GameRules() {
    // pass
}


//规则设置
void GameRules::setRuleString(const std::string& ruleString){
	parseRuleString(ruleString);
	updateTypeBasedOnConditions();
}

std::string GameRules::getRuleString() const{
	return generateRuleString();
}


//预定义规则
std::shared_ptr<GameRules> GameRules::createClassicRules(){
	return std::make_shared<GameRules>(CLASSIC);
}

std::shared_ptr<GameRules> GameRules::createHighLifeRules(){
	return std::make_shared<GameRules>(HIGHLIFE);
}

std::shared_ptr<GameRules> GameRules::createSeedsRules(){
	return std::make_shared<GameRules>(SEEDS);
}

std::shared_ptr<GameRules> GameRules::createMazeRules(){
	return std::make_shared<GameRules>(MAZE);
}

std::shared_ptr<GameRules> GameRules::createDiamondRules(){
	return std::make_shared<GameRules>(DIAMOND);
}


//自定义规则设置
void GameRules::setSurvivalConditions(const std::set<int>& survivalConditions) {
	this->survivalConditions = survivalConditions;
	updateTypeBasedOnConditions();
}

void GameRules::addSurvivalConditions(int neighbors){
	if (neighbors >= 0 && neighbors <= 8) {
		survivalConditions.insert(neighbors);
		updateTypeBasedOnConditions();
	}
}

void GameRules::removeSurvivalCondition(int condition) {
	birthConditions.erase(condition);
	updateTypeBasedOnConditions();
}

void GameRules::setBirthConditions(const std::set<int>& birthConditions) {
	this->birthConditions = birthConditions;
	updateTypeBasedOnConditions();
}

void GameRules::addBirthConditions(int neighbors) {
	if (neighbors >= 0 && neighbors <= 8) {
		birthConditions.insert(neighbors);
		updateTypeBasedOnConditions();
	}
}

void GameRules::removeBirthCondition(int condition) {
	survivalConditions.erase(condition);
	updateTypeBasedOnConditions();
}


//规则类型
std::string GameRules::getTypeString() const {
	switch (type) {
		case CLASSIC:
			return "经典生命游戏";
		case HIGHLIFE:
			return "高生命规则";
		case SEEDS:
			return "种子规则";
		case MAZE:
			return "迷宫规则";
		case DIAMOND:
			return "钻石规则";
		case CUSTOM:
			return "自定义规则";
		default:
			return "未知规则类型";
	}
}


//规则比较
bool GameRules::operator==(const GameRules& other) const {
	return (birthConditions == other.birthConditions) && (survivalConditions == other.survivalConditions);
}

bool GameRules::operator!=(const GameRules& other) const {
	return !(*this == other);
}


//规则持久化
bool GameRules::saveToFile(const std::string& filename) const {
	std::ofstream outFile(filename);
	if (!outFile.is_open()) {
		return false;
	}
	outFile << generateRuleString() << std::endl;
	outFile << description << std::endl;

	outFile.close();
	return true;
}

bool GameRules::loadFromFile(const std::string& filename) {
	std::ifstream inFile(filename);
	if (!inFile.is_open()) {
		return false;
	}
	std::string ruleStr,desc;
	if (std::getline(inFile,ruleStr)&&std::getline(inFile,desc)) {
		parseRuleString(ruleStr);
		description = desc;
		updateTypeBasedOnConditions();
		inFile.close();
		return true;
	}
	inFile.close();
	return false;
}


//规则描述
std::string GameRules::getDescription() const {
	return description;
}


//克隆规则
std::shared_ptr<GameRules> GameRules::clone() const {
	auto newRules = std::make_shared<GameRules>();
	newRules->birthConditions = this->birthConditions;
	newRules->survivalConditions = this->survivalConditions;
	newRules->type = this->type;
	newRules->description = this->description;
	newRules->updateTypeBasedOnConditions();
	return newRules;
}

void GameRules::updateTypeBasedOnConditions(){
	std::string ruleStr = generateRuleString();

	if (ruleStr == "B3/S23") {
		type = CLASSIC;
		description = "经典生命游戏规则：B3/S23";
	}
	else if (ruleStr == "B36/S23") {
		type = HIGHLIFE;
		description = "高生命规则：B36/S23";
	}
	else if (ruleStr == "B2/S") {
		type = SEEDS;
		description = "种子规则：B2/S";
	}
	else if (ruleStr == "B3/S12345") {
		type = MAZE;
		description = "迷宫规则：B3/S12345";
	}
	else if (ruleStr == "B3567/S2345") {
		type = DIAMOND;
		description = "钻石规则：B3567/S2345";
	}
	else {
		type = CUSTOM;
		description = "自定义规则：" + ruleStr;
	}
}

std::string GameRules::generateRuleString() const{
	std::stringstream ss;
	ss << "B";
	for (int b : birthConditions) {
		ss << b;
	}
	ss << "/S";
	for (int s : survivalConditions) {
		ss << s;
	}
	return ss.str();
}

void GameRules::parseRuleString(const std::string& ruleString){
	birthConditions.clear();
	survivalConditions.clear();

	std::string upperStr = ruleString;
	std::transform(upperStr.begin(), upperStr.end(), upperStr.begin(), ::toupper);	
	//查找B和S的位置
	size_t bPos = upperStr.find('B');
	size_t sPos = upperStr.find('S');
	size_t slashPos = upperStr.find('/');
	if (bPos == std::string::npos || sPos == std::string::npos || slashPos == std::string::npos) {
		throw std::invalid_argument("无效的规则字符串格式");
	}
	//解析出生条件
	size_t birthStart = bPos + 1;
	size_t birthEnd = (sPos != std::string::npos) ? sPos : slashPos;

	for (size_t i = birthStart; i < birthEnd; ++i) {
		if (isdigit(upperStr[i])) {
			int condition = upperStr[i] - '0';
			birthConditions.insert(condition);
		}
	}
	//解析存活条件
	birthStart = bPos + 1;
	for (size_t i=birthStart; i<upperStr.length(); ++i){
		if (isdigit(upperStr[i])){
			int condition = upperStr[i] - '0';
			survivalConditions.insert(condition);
		}
	}

}


/*规则管理*/


//构造
RuleManager::RuleManager(){
	//初始化默认规则
	initializeDefaultRules(*this);
}	


//规则库管理
void RuleManager::addRule(const std::string name, const std::shared_ptr<GameRules>& rule) {
	ruleLibrary[name] = rule;
}

void RuleManager::removeRule(const std::string name) {
	ruleLibrary.erase(name);
}

std::shared_ptr<GameRules> RuleManager::getRule(const std::string name) const {
	auto it = ruleLibrary.find(name);
	if (it != ruleLibrary.end()) {
		return it->second;
	}
	return nullptr;
}


//获取规则名
std::vector<std::string> RuleManager::getRuleNames() const {
	std::vector<std::string> names;
	for (const auto& pair : ruleLibrary) {
		names.push_back(pair.first);
	}
	return names;
}


//保存&加载规则库
bool RuleManager::saveRulesToFile(const std::string& filename) const {
	std::ofstream outFile(filename);
	if (!outFile.is_open()) {
		return false;
	}

	for (const auto& pair : ruleLibrary) {
		outFile << pair.first << std::endl;
		outFile << pair.second->getRuleString() << std::endl;
		outFile << pair.second->getDescription() << std::endl;
	}
	outFile.close();
	return true;
}

bool RuleManager::loadRulesFromFile(const std::string& filename) {
	std::ifstream inFile(filename);
	if (!inFile.is_open()) {
		return false;
	}

	ruleLibrary.clear();
	std::string name, ruleStr, desc;
	while (std::getline(inFile, name) && std::getline(inFile, ruleStr) && std::getline(inFile, desc)) {
		auto rule = std::make_shared<GameRules>();
		rule->setRuleString(ruleStr);
		rule->setDescription(desc);
		ruleLibrary[name] = rule;
	}
	inFile.close();
	return true;
}


//默认规则
void RuleManager::initializeDefaultRules(RuleManager& manager) {
	manager.addRule("经典生命游戏", GameRules::createClassicRules());
	manager.addRule("高生命规则", GameRules::createHighLifeRules());
	manager.addRule("种子规则", GameRules::createSeedsRules());
	manager.addRule("迷宫规则", GameRules::createMazeRules());
	manager.addRule("钻石规则", GameRules::createDiamondRules());

	//一些游戏规则变体
	auto daynNight = std::make_shared<GameRules>("B3678/S34678");
	daynNight->setRuleString("B3678/S34678");
	daynNight->setDescription("昼夜规则：B3678/S34678");
	manager.addRule("昼夜规则", daynNight);

	auto replicator = std::make_shared<GameRules>("B1357/S1357");
	replicator->setRuleString("B1357/S1357");
	replicator->setDescription("复制者规则：B1357/S1357");
	manager.addRule("复制者规则", replicator);

}