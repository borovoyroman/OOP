#include "Application.h"
#include "CommandInput.h"
#include "ConfiguredView.h"
#include "Logger.h"
#include <iostream>

int main() {
#ifdef ROBOTS_STANDARD_VIEW
    using View = ConsoleInterface;
#else
    using View = ConfiguredView;
#endif
#if defined(ROBOTS_NO_LOG)
    using Log = Logger<NoFileLog>;
#elif defined(ROBOTS_SINGLE_LOG)
    using Log = Logger<SingleFileLog>;
#else
    using Log = Logger<SplitFileLog>;
#endif
    CommandInput input(std::cin, "controls.cfg");
    View view(std::cout);
    Log log;
    Application<CommandInput, View, Log> application(input, view, log);
    application.Run();
}
