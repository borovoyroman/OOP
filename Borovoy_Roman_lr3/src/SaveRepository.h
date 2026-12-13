#pragma once
#include "Session.h"
#include <string>
#include <istream>
#include <ostream>
class SaveRepository {
public:
	void Save(const Session& state,const std::string& path) const;
	std::unique_ptr<Session> Load(const std::string& path) const;
private:
	int Read(std::istream& in,int low,int high) const;
	void WriteRobot(std::ostream& out,const Robot& robot) const;
	std::unique_ptr<Robot> ReadRobot(std::istream& in,bool player) const;
};
