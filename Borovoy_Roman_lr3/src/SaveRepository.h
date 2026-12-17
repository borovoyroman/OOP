#pragma once
#include <memory>
#include "Session.h"
#include <string>
#include <istream>
#include <ostream>
class SaveRepository {
public:
    void Save(const Session& state,const std::string& path) const;
    Session Load(const std::string& path) const;
private:
    void ReadAbilities(std::istream& in, Robot& robot) const;
    void ReadStatuses(std::istream& in, Robot& robot) const;
    void WriteCells(std::ostream& out, const Session& state) const;
    void WriteRobots(std::ostream& out, const World& world) const;
    void WriteFactories(std::ostream& out, const World& world) const;
    std::vector<Position> ReadCells(std::istream& in, Session& state) const;
    void ReadRobots(std::istream& in, World& world) const;
    void ReadFactories(std::istream& in, World& world, std::vector<Position>& factoryCells) const;
    int Read(std::istream& in,int low,int high) const;
    void WriteRobot(std::ostream& out,const Robot& robot) const;
    std::unique_ptr<Robot> ReadRobot(std::istream& in,bool player) const;
};
