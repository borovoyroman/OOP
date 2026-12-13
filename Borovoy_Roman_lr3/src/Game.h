#pragma once
#include "Session.h"
#include "Command.h"
#include "ComputerController.h"
#include "StatusFactory.h"
#include "GameEvent.h"
#include <random>
#include <string>
#include <utility>

template<class Levels> class Game {
public:
	Game(int mode,int difficulty,GameEvent::Sink sink={}) : sink_(std::move(sink)) {
		if (mode<0 || mode>2 || difficulty<0 || difficulty>3) throw std::invalid_argument("invalid game options");
		state_=std::make_unique<Session>(levels_.Generate(1,difficulty));
		state_->mode_=mode;
		state_->difficulty_=difficulty;
		std::mt19937 random(std::random_device{}());
		// Each difficulty adds one distinct random modifier.
		while (CountModifiers(state_->modifiers_)<difficulty) state_->modifiers_|=1<<(random()%4);
		Refresh();
	}
	explicit Game(std::unique_ptr<Session> candidate,GameEvent::Sink sink={}) : sink_(std::move(sink)) {
		Restore(std::move(candidate));
	}
	const Session& State() const { return *state_; }
	void Restore(std::unique_ptr<Session> candidate) {
		if(!candidate || !candidate->world_.HasPlayer() || !candidate->world_.GetPlayer().IsAlive()) throw std::invalid_argument("invalid session");
		state_=std::move(candidate);
		Refresh();
	}
	std::string Execute(const Command& command) {
		auto& s=*state_;
		auto& player=s.world_.GetPlayer();
		if(s.outcome_!=GameOutcome::InProgress) return "Игра завершена";
		if(command.type==Command::Type::Quit) { s.outcome_=GameOutcome::Quit; return "Возврат в меню"; }
		if(command.type==Command::Type::Mode) { s.viewMode_=(s.viewMode_+1)%4; return "Режим отображения изменён"; }
		if(player.Abilities().empty()) {
			if(command.type==Command::Type::Learn && player.Learn(command.kind,true)) {
				Emit(GameEvent::Gameplay,"initial ability "+std::to_string(command.kind));
				return "Начальная способность изучена";
			}
			return Fail("Сначала выберите способность: l 0..3");
		}
		int rank=player.GetRank();
		std::string message;
		bool success=false;
		switch(command.type) {
			case Command::Type::Move: {
				MovementController movement(s.world_);
				auto origin=s.world_.GetField().GetRobotPosition(player);
				auto dest=origin.Moved(command.direction);
				auto result=movement.TryStep(player,dest);
				success=result==ActionResult::Moved||result==ActionResult::Attacked||result==ActionResult::Healed;
				message="player "+std::to_string(origin.GetX())+","+std::to_string(origin.GetY())+" -> "+std::to_string(dest.GetX())+","+std::to_string(dest.GetY());
				if(result==ActionResult::Blocked) message+=" blocked: obstacle, boundary or invalid target";
				else if(result==ActionResult::NotEnoughMovement) message+=" blocked: movement budget or slow";
				else if(result==ActionResult::NotEnoughEnergy) message+=" blocked: energy";
				else message+=" result="+std::to_string(int(result));
				break;
			}
			case Command::Type::Ability:
				if(!(s.modifiers_&1)||s.abilityUses_==0) {
					success=player.UseAbility(command.kind,s.world_,command.target);
					if(success) ++s.abilityUses_;
				}
				message="player ability "+std::to_string(command.kind)+" target "+std::to_string(command.target.GetX())+","+std::to_string(command.target.GetY());
				if(!success) message+=" blocked: target, energy, overload or modifier";
				break;
			case Command::Type::Learn: {
				bool owned=false;
				for(const auto& a:player.Abilities()) if(a->Kind()==command.kind) owned=true;
				if(!(s.modifiers_&8)||!owned) success=player.Learn(command.kind);
				message="learn/upgrade ability "+std::to_string(command.kind);
				break;
			}
			case Command::Type::Item:
				success=player.UseItem(command.kind);
				message="use item "+std::to_string(command.kind);
				break;
			case Command::Type::EndTurn:
				FinishTurn();
				success=true;
				message="turn finished";
				break;
			default: return Fail("Неизвестная команда");
		}
		Emit(success?GameEvent::Gameplay:GameEvent::GameError,message);
		if(player.GetRank()!=rank) Emit(GameEvent::Gameplay,"player rank up: "+std::to_string(player.GetRank()));
		s.world_.RemoveDeadRobots();
		if(!player.IsAlive()) {
			s.outcome_=GameOutcome::Defeat;
			Emit(GameEvent::Gameplay,"defeat");
		} else if(s.world_.CountAliveEnemies()==0) {
			if(levels_.Count()!=0 && s.level_>=levels_.Count()) {
				s.outcome_=GameOutcome::Victory;
				Emit(GameEvent::Gameplay,"victory");
			} else {
				NextLevel();
				return "Следующий уровень";
			}
		}
		Refresh();
		return success?"Действие выполнено":"Действие отклонено: "+message;
	}
private:
	int CountModifiers(int mask) const { int count=0; for(int i=0;i<4;++i) if(mask&(1<<i)) ++count; return count; }
	void Emit(int type,const std::string& message) const { if(sink_) sink_(type,message); }
	std::string Fail(const std::string& message) const { Emit(GameEvent::GameError,message); return message; }
	void FinishTurn() {
		auto& s=*state_;
		auto& player=s.world_.GetPlayer();
		MovementController movement(s.world_);
		ComputerController computer(s.world_,movement,sink_);
		for(auto* robot:s.world_.GetAliveRobots()) {
			if(robot!=&player && robot->IsAlive() && player.IsAlive()) {
				robot->StartTurn();
				computer.TakeTurn(*robot);
			}
		}
		for(auto* robot:s.world_.GetAliveRobots()) robot->EndTurn();
		s.world_.RemoveDeadRobots();
		if(s.world_.CountAliveEnemies()>0 && player.IsAlive()) s.world_.AdvanceFactories();
		if(player.IsAlive()) {
			player.StartTurn();
			if(s.modifiers_&2) {
				std::mt19937 random(std::random_device{}());
				int kind=random()%4;
				player.AddStatus(StatusFactory{}.Create(kind,kind==3?5:1));
				Emit(GameEvent::Gameplay,"difficulty status "+std::to_string(kind));
			}
		}
		++s.turn_;
		s.abilityUses_=0;
	}
	void NextLevel() {
		auto& s=*state_;
		auto next=std::make_unique<Session>(levels_.Generate(s.level_+1,s.difficulty_));
		next->level_=s.level_+1;
		next->mode_=s.mode_;
		next->difficulty_=s.difficulty_;
		next->modifiers_=s.modifiers_;
		next->viewMode_=s.viewMode_;
		auto robot=s.world_.ReleasePlayer();
		robot->PrepareNextLevel(s.modifiers_&4);
		next->world_.ReplacePlayer(std::move(robot));
		state_=std::move(next);
		Refresh();
		Emit(GameEvent::Gameplay,"next level "+std::to_string(state_->level_));
	}
	void Refresh() {
		auto& s=*state_;
		auto& player=s.world_.GetPlayer();
		if(player.IsAlive()) s.visibility_.Update(s.world_.GetField().GetRobotPosition(player),player.GetVisionRadius());
	}
	Levels levels_;
	std::unique_ptr<Session> state_;
	GameEvent::Sink sink_;
};
