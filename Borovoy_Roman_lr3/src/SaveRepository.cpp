#include "SaveRepository.h"
#include "AbilityFactory.h"
#include "StatusFactory.h"
#include <fstream>
#include <algorithm>
#include <filesystem>
#include <stdexcept>
int SaveRepository::Read(std::istream& in,int low,int high) const {
	int value; if(!(in>>value)||value<low||value>high) throw std::runtime_error("invalid save value"); return value;
}
void SaveRepository::WriteRobot(std::ostream& out,const Robot& r) const {
	out<<int(r.team_)<<' '<<r.rank_<<' '<<r.attack_<<' '<<r.speed_<<' '<<r.visionRadius_<<' '<<r.energyRegeneration_<<' '<<r.actionEnergyCost_<<' '<<r.remainingMovement_<<' ';
	for(auto* v:{&r.health_,&r.energy_,&r.experience_}) out<<v->GetMaximum()<<' '<<v->GetCurrent()<<' ';
	out<<r.pendingUpgrades_<<' '<<r.attackBoost_<<' '<<r.abilities_.size()<<' ';
	for(auto& a:r.abilities_) out<<a->Kind()<<' '<<a->Level()<<' ';
	int count=0; for(auto& s:r.statuses_) if(s->Amount()>0) ++count; out<<count<<' ';
	for(auto& s:r.statuses_) if(s->Amount()>0) out<<s->Kind()<<' '<<s->Amount()<<' ';
	for(int i=0;i<3;++i) out<<(r.inventory_?r.inventory_->Count(i):0)<<' ';
	out<<'\n';
}
std::unique_ptr<Robot> SaveRepository::ReadRobot(std::istream& in,bool player) const {
	int team=Read(in,0,1),rank=Read(in,1,1000000); Robot::Config cfg;
	cfg.attack=Read(in,1,100000000); cfg.speed=Read(in,1,1000); cfg.visionRadius=Read(in,0,50); cfg.energyRegeneration=Read(in,0,1000000); cfg.actionEnergyCost=Read(in,1,1000000);
	int movement=Read(in,0,cfg.speed); cfg.maxHealth=Read(in,1,100000000); int hp=Read(in,1,cfg.maxHealth); cfg.maxEnergy=Read(in,1,100000000); int energy=Read(in,0,cfg.maxEnergy); cfg.experienceToRankUp=Read(in,1,100000000); int xp=Read(in,0,cfg.experienceToRankUp-1);
	if(player && team!=0) throw std::runtime_error("invalid player team");
	auto r=std::make_unique<Robot>(Team(team),cfg); r->rank_=rank; r->remainingMovement_=movement; r->health_=BoundedValue(cfg.maxHealth,hp); r->energy_=BoundedValue(cfg.maxEnergy,energy); r->experience_=BoundedValue(cfg.experienceToRankUp,xp); if(player) r->EnablePlayer();
	r->pendingUpgrades_=Read(in,0,rank-1); r->attackBoost_=Read(in,0,3);
	int n=Read(in,0,4);
	if(!player && ((team==1 && n!=1)||(team==0 && n!=0))) throw std::runtime_error("invalid ability count");
	bool seen[4]={}; for(int i=0;i<n;++i) { int kind=Read(in,0,3),level=Read(in,1,1000); if(seen[kind] || (!player && (team!=1||kind<2||n!=1||level!=1))) throw std::runtime_error("invalid ability"); seen[kind]=true; r->abilities_.push_back(AbilityFactory{}.Create(kind,level)); }
	n=Read(in,0,4); bool statuses[4]={}; for(int i=0;i<n;++i) { int kind=Read(in,0,3),amount=Read(in,1,1000000); if(statuses[kind] || (kind==1&&amount!=1)) throw std::runtime_error("invalid status"); statuses[kind]=true; r->AddStatus(StatusFactory{}.Create(kind,amount)); }
	for(int i=0;i<3;++i) { int count=Read(in,0,1000000); if(!player&&count) throw std::runtime_error("invalid inventory"); if(player) r->inventory_->counts_[i]=count; }
	return r;
}
void SaveRepository::Save(const Session& s,const std::string& path) const {
	if(s.outcome_!=GameOutcome::InProgress || !s.world_.GetPlayer().IsAlive() || s.world_.CountAliveEnemies()==0) throw std::runtime_error("no active game to save");
	std::ofstream out(path+".tmp"); if(!out) throw std::runtime_error("cannot write save");
	const auto& w=s.world_; const auto& f=w.GetField();
	out<<"ROBOTS3 2\n"<<s.mode_<<' '<<s.level_<<' '<<s.turn_<<' '<<s.difficulty_<<' '<<s.modifiers_<<' '<<s.abilityUses_<<' '<<s.viewMode_<<' '<<f.GetWidth()<<' '<<f.GetHeight()<<'\n';
	for(int y=0;y<f.GetHeight();++y) for(int x=0;x<f.GetWidth();++x) {
		auto& c=f.GetCell(Position(x,y)); auto memory=s.visibility_.GetRememberedType(Position(x,y));
		out<<int(c.GetType())<<' '<<(memory?int(*memory):-1)<<' '<<c.Effects().size()<<' '; for(auto [kind,amount]:c.Effects()) out<<kind<<' '<<amount<<' '; out<<'\n';
	}
	auto robots=w.GetAliveRobots(); out<<robots.size()<<'\n'; for(auto* r:robots) { auto pos=f.GetRobotPosition(*r); out<<pos.GetX()<<' '<<pos.GetY()<<' '; WriteRobot(out,*r); }
	out<<w.factories_.size()<<'\n'; for(auto& a:w.factories_) { auto c=a.enemyConfig_; out<<a.topLeft_.GetX()<<' '<<a.topLeft_.GetY()<<' '<<a.turnsBetweenSpawns_<<' '<<a.turnsSinceLastSpawn_<<' '<<c.maxHealth<<' '<<c.attack<<' '<<c.maxEnergy<<' '<<c.energyRegeneration<<' '<<c.actionEnergyCost<<' '<<c.experienceToRankUp<<' '<<c.speed<<' '<<c.visionRadius<<'\n'; }
	out.close(); if(!out) throw std::runtime_error("write failed"); std::filesystem::rename(path+".tmp",path);
}
std::unique_ptr<Session> SaveRepository::Load(const std::string& path) const {
	std::ifstream in(path); std::string magic; if(!(in>>magic)||magic!="ROBOTS3"||Read(in,2,2)!=2) throw std::runtime_error("missing or invalid save header");
	int mode=Read(in,0,2),level=Read(in,1,1000000),turn=Read(in,1,100000000),difficulty=Read(in,0,3),modifiers=Read(in,0,15),uses=Read(in,0,1000000),viewMode=Read(in,0,3),width=Read(in,5,50),height=Read(in,5,50);
	int modifierCount=0; for(int i=0;i<4;++i) if(modifiers&(1<<i)) ++modifierCount;
	if(modifierCount!=difficulty || ((modifiers&1) && uses>1)) throw std::runtime_error("invalid difficulty settings");
	if((mode==0&&level>2)||(mode==1&&level>3)) throw std::runtime_error("invalid level");
	auto s=std::make_unique<Session>(World(width,height)); s->mode_=mode;s->level_=level;s->turn_=turn;s->difficulty_=difficulty;s->modifiers_=modifiers;s->abilityUses_=uses; s->viewMode_=viewMode;
	auto& w=s->world_; auto& f=w.GetField(); std::vector<Position> factoryCells;
	for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
		Position pos(x,y); int type=Read(in,0,3),memory=Read(in,-1,3),count=Read(in,0,2);
		if(type==3) factoryCells.push_back(pos); else if(!f.TrySetCellType(pos,CellType(type))) throw std::runtime_error("invalid terrain");
		if(memory>=0) { if(memory!=type) throw std::runtime_error("invalid visibility"); s->visibility_.rememberedTypes_[f.GetCellIndex(pos)]=CellType(memory); }
		if(type>=2&&count) throw std::runtime_error("invalid cell effects");
		for(int i=0;i<count;++i) { int kind=Read(in,0,4),amount=Read(in,1,1000000); f.AddEffect(pos,kind,amount); }
	}
	int n=Read(in,1,width*height); for(int i=0;i<n;++i) { int x=Read(in,0,width-1),y=Read(in,0,height-1); auto robot=ReadRobot(in,i==0); bool ok=i==0?w.TrySetPlayer(std::move(robot),Position(x,y)):w.TryAddComputerRobot(std::move(robot),Position(x,y)); if(!ok) throw std::runtime_error("invalid robot position"); }
	n=Read(in,0,width*height/4); for(int i=0;i<n;++i) {
		int x=Read(in,0,width-2),y=Read(in,0,height-2),period=Read(in,1,1000000),timer=Read(in,0,period); Robot::Config c;
		c.maxHealth=Read(in,1,100000000); c.attack=Read(in,1,100000000); c.maxEnergy=Read(in,1,100000000); c.energyRegeneration=Read(in,0,1000000); c.actionEnergyCost=Read(in,1,1000000); c.experienceToRankUp=Read(in,1,100000000); c.speed=Read(in,1,1000); c.visionRadius=Read(in,0,50);
		RobotFactory factory(Position(x,y),period,c); factory.turnsSinceLastSpawn_=timer;
		for(auto pos:factory.GetOccupiedPositions()) { auto it=std::find(factoryCells.begin(),factoryCells.end(),pos); if(it==factoryCells.end()) throw std::runtime_error("factory footprint"); factoryCells.erase(it); }
		if(!w.TryAddFactory(std::move(factory))) throw std::runtime_error("invalid factory");
	}
	std::string extra; if(!factoryCells.empty()||in>>extra||in.bad()||w.CountAliveEnemies()==0) throw std::runtime_error("invalid end of save");
	return s;
}
