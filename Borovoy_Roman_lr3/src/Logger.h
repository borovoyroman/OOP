#pragma once
#include <fstream>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>

template<bool Split> class Logger {
public:
	explicit Logger(int mask):mask_(mask) {}
	void Write(int kind,const std::string& message) const {
		if(kind<0 || kind>3 || !(mask_ & (1<<kind))) return;
		std::ofstream file(Split?(kind<2?"info.log":"errors.log"):"game.log",std::ios::app);
		if(!file) return;
		const char* names[]={"PROGRAM","GAME","PROGRAM_ERROR","GAME_ERROR"};
		auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
		if(auto* local=std::localtime(&now)) file<<std::put_time(local,"%Y-%m-%d %H:%M:%S")<<' ';
		file<<names[kind]<<" "<<message<<'\n';
	}
private:
	int mask_;
};
