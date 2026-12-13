#pragma once
#include "LevelBuilder.h"
#include <random>
#include <algorithm>
class RandomLevels {
public:
	int Count() const { return 3; }
	World Generate(int level,int difficulty) const {
		std::mt19937 random(std::random_device{}());
		std::vector<std::string> rows(12,std::string(16,'.'));
		for(int y=0;y<12;++y) for(int x=0;x<16;++x) {
			if(y==0||x==0||y==11||x==15) rows[y][x]='#';
			else if(random()%7==0) rows[y][x]='~';
		}
		rows[1][1]='P'; int enemies=std::min(12,2+level);
		while(enemies>0) { int x=5+random()%10,y=1+random()%10; if(rows[y][x]!='E') { rows[y][x]='E'; --enemies; } }
		return LevelBuilder{}.Build(rows,std::min(999999,level-1+difficulty));
	}
};
