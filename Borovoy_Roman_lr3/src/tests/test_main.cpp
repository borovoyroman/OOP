#include "AbilityStatusTests.h"
#include "SessionTests.h"
int main() {
	TestRunner runner;
	AbilityStatusTests(runner).Run();
	SessionTests(runner).Run();
	return runner.Finish();
}
