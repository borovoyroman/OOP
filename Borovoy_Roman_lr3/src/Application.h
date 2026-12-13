#pragma once
#include "Game.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include "EndlessLevels.h"
#include "CommandInput.h"
#include "ConfiguredView.h"
#include "SaveRepository.h"
#include "Logger.h"
#include <iostream>
#include <sstream>

template<class View,bool SplitLogs> class Application {
public:
	void Run() {
		CommandInput input(std::cin,"controls.cfg");
		View view(std::cout);
		if(input.UsedDefaults()) view.ShowMessage("Некорректный controls.cfg: управление по умолчанию");
		view.ShowMessage("Маска логирования 0..15: 1 программа, 2 игра, 4 ошибки программы, 8 ошибки игры");
		int mask;
		if(!ReadNumber(mask,0,15)) return;
		Logger<SplitLogs> log(mask);
		if(input.UsedDefaults()) log.Write(GameEvent::ProgramError,"invalid controls configuration");
		log.Write(GameEvent::Program,"application start");
		std::unique_ptr<Session> saved;
		int mode=0,difficulty=0;
		while(true) {
			try {
				if(!saved) {
					view.ShowMessage("Меню: 1 фиксированные уровни, 2 случайные, 3 бесконечные, 4 загрузить, 0 выход, 5 логирование");
					std::string line;
					if(!std::getline(std::cin,line)||line=="0") { log.Write(GameEvent::Program,"application exit"); return; }
					if(line=="5") {
						view.ShowMessage("Маска логирования 0..15:");
						if(!ReadNumber(mask,0,15)) { if(!std::cin) return; continue; }
						log=Logger<SplitLogs>(mask);
						continue;
					}
					if(line=="4") {
						log.Write(GameEvent::Program,"menu load attempt");
						saved=repository_.Load("save.txt");
						log.Write(GameEvent::Program,"load success");
					} else if(line=="1"||line=="2"||line=="3") {
						mode=line[0]-'1';
						view.ShowMessage("Сложность 0..3 (число случайных модификаторов):");
						if(!ReadNumber(difficulty,0,3)) { if(!std::cin) return; continue; }
						log.Write(GameEvent::Program,"new game mode="+std::to_string(mode)+" difficulty="+std::to_string(difficulty));
					} else continue;
				}
				if(saved) { mode=saved->GetMode(); difficulty=saved->GetDifficulty(); }
				if(mode==0) saved=Play<FixedLevels>(mode,difficulty,std::move(saved),input,view,log);
				else if(mode==1) saved=Play<RandomLevels>(mode,difficulty,std::move(saved),input,view,log);
				else saved=Play<EndlessLevels>(mode,difficulty,std::move(saved),input,view,log);
			} catch(const std::exception& e) {
				log.Write(GameEvent::ProgramError,e.what());
				view.ShowMessage(e.what());
				saved.reset();
			}
		}
	}
private:
	bool ReadNumber(int& value,int low,int high) const {
		std::string line,extra;
		if(!std::getline(std::cin,line)) return false;
		std::istringstream parser(line);
		return (parser>>value) && !(parser>>extra) && value>=low && value<=high;
	}
	SaveRepository repository_;
	template<class Levels> std::unique_ptr<Session> Play(int mode,int difficulty,std::unique_ptr<Session> saved,CommandInput& input,View& view,Logger<SplitLogs>& log) {
		auto sink=[&log](int type,const std::string& message) { log.Write(type,message); };
		std::unique_ptr<Game<Levels>> game;
		if(saved) game=std::make_unique<Game<Levels>>(std::move(saved),sink);
		else game=std::make_unique<Game<Levels>>(mode,difficulty,sink);
		log.Write(GameEvent::Program,"session start");
		view.ShowHelp();
		view.ShowMessage("k - сохранить, o - загрузить, q - меню (клавиши по умолчанию)");
		view.ShowMessage("Модификаторы: 1 одна способность за ход; 2 случайный статус; 4 сохранять статусы; 8 запрет улучшений");
		while(game->State().GetOutcome()==GameOutcome::InProgress) {
			const auto& s=game->State();
			view.SetMode(s.GetViewMode());
			view.ShowMessage("Уровень "+std::to_string(s.GetLevel())+" | маска модификаторов "+std::to_string(s.GetModifiers()));
			view.Render(s.GetWorld(),s.GetVisibility(),s.GetTurn());
			view.ShowPrompt();
			auto cmd=input.Read();
			try {
				if(cmd.type==Command::Type::Save) {
					log.Write(GameEvent::Program,"save attempt");
					repository_.Save(s,"save.txt");
					log.Write(GameEvent::Program,"save success");
					view.ShowMessage("Сохранено");
					continue;
				}
				if(cmd.type==Command::Type::Load) {
					log.Write(GameEvent::Program,"load attempt");
					auto candidate=repository_.Load("save.txt");
					log.Write(GameEvent::Program,"load success");
					if(candidate->GetMode()!=mode) return candidate;
					game->Restore(std::move(candidate));
					view.ShowMessage("Загружено");
					continue;
				}
				view.ShowMessage(game->Execute(cmd));
			} catch(const std::exception& e) {
				log.Write(GameEvent::ProgramError,e.what());
				view.ShowMessage(e.what());
			}
		}
		view.ShowOutcome(game->State().GetOutcome());
		log.Write(GameEvent::Program,"session end / return to menu");
		return nullptr;
	}
};
