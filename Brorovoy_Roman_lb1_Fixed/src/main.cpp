#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "Game.h"
#include "LevelBuilder.h"

int main() {
	const std::vector<std::string> layout = {
		"##############################",
		"#P...........#...............#",
		"#............#....~~~~.......#",
		"#............#....~~~~.......#",
		"#......####..#...............#",
		"#......#.....................#",
		"#..~~..#......F..............#",
		"#..~~..#..............E......#",
		"#......#.....................#",
		"#..A...#..........~~~........#",
		"#......######................#",
		"#....................~~......#",
		"#..E.........................#",
		"#............................#",
		"##############################",
	};

	try {
		LevelBuilder builder;
		Game game(builder.Build(layout), std::cin, std::cout);
		game.Run();
	} catch (const std::exception& error) {
		std::cerr << "Ошибка: " << error.what() << '\n';
		return 1;
	}
	return 0;
}
