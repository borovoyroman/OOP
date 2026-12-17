#pragma once
#include "ConsoleInterface.h"
#include <fstream>
#include <sstream>
class ConfiguredView : public ConsoleInterface {
public:
	explicit ConfiguredView(std::ostream& out) : ConsoleInterface(out) {
		std::ifstream file("view.cfg");
		std::map<std::pair<int,char>,std::pair<char,int>> style;
		const std::string entities="@EAF#~.!";
		std::string line;
		while (std::getline(file,line)) {
			std::istringstream parser(line);
			int mode,color; char key,symbol; std::string extra;
			if (!(parser>>mode>>key>>symbol>>color) || parser>>extra || mode<0 || mode>3 ||
				entities.find(key)==std::string::npos || color<30 || color>37 ||
				!style.emplace(std::make_pair(mode,key),std::make_pair(symbol,color)).second) {
				ShowMessage("Некорректный view.cfg: стандартное оформление");
				return;
			}
		}
		if (style.size()!=4*entities.size()) {
			ShowMessage("Некорректный view.cfg: стандартное оформление");
			return;
		}
		SetStyle(style);
	}
};
