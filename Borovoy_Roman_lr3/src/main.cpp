#include "Application.h"
int main() {
#ifdef ROBOTS_STANDARD_VIEW
	using View=ConsoleInterface;
#else
	using View=ConfiguredView;
#endif
#ifdef ROBOTS_SINGLE_LOG
	Application<View,false> application;
#else
	Application<View,true> application;
#endif
	application.Run();
}
