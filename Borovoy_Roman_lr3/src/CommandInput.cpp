#include "CommandInput.h"
#include <fstream>
#include <sstream>
#include <set>
CommandInput::CommandInput(std::istream& input,const std::string& path):input_(input) {
	const std::map<char,std::string> defaults={{'w',"up"},{'a',"left"},{'s',"down"},{'d',"right"},{'e',"end"},{'q',"menu"},{'b',"ability"},{'l',"learn"},{'i',"item"},{'v',"mode"},{'k',"save"},{'o',"load"}};
	std::set<std::string> required, seen; for(auto& entry:defaults) required.insert(entry.second);
	std::ifstream file(path); std::string line; bool valid=bool(file);
	while(std::getline(file,line)) {
		std::istringstream parser(line); std::string key,name,extra;
		if(!(parser>>key>>name) || parser>>extra || key.size()!=1 || !required.count(name) || !seen.insert(name).second || !keys_.emplace(key[0],name).second) { valid=false; break; }
	}
	if(!valid || seen!=required) { keys_=defaults; fallback_=true; }
}
Command CommandInput::Read() {
	std::string line; if(!std::getline(input_,line)) return {Command::Type::Quit};
	std::istringstream parser(line); char key; if(!(parser>>key) || !keys_.count(key)) return {};
	auto name=keys_.at(key); Command result; std::string extra;
	if(name=="up"||name=="down"||name=="left"||name=="right") { result.type=Command::Type::Move; result.direction=name=="up"?Direction::Up:name=="down"?Direction::Down:name=="left"?Direction::Left:Direction::Right; }
	else if(name=="end") result.type=Command::Type::EndTurn;
	else if(name=="menu") result.type=Command::Type::Quit;
	else if(name=="mode") result.type=Command::Type::Mode;
	else if(name=="save") result.type=Command::Type::Save;
	else if(name=="load") result.type=Command::Type::Load;
	else {
		result.type=name=="ability"?Command::Type::Ability:name=="learn"?Command::Type::Learn:Command::Type::Item;
		if(!(parser>>result.kind)) return {};
		if(name=="ability"&&(result.kind==1||result.kind==3)) { int x,y; if(!(parser>>x>>y)) return {}; result.target=Position(x,y); }
	}
	if(parser>>extra) return {};
	return result;
}
