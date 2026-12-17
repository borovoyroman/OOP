#include "AbilityStatusTests.h"
#include "SessionTests.h"
#include "ArchitectureTests.h"
int main() {
    TestRunner runner;
    AbilityStatusTests(runner).Run();
    SessionTests(runner).Run();
    ArchitectureTests(runner).Run();
    return runner.Finish();
}
