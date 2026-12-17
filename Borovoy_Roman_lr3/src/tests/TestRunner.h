#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
class TestRunner {
public:
    void Check(bool condition, const std::string& description) {
        std::cout << (condition ? "[PASS] " : "[FAIL] ") << description << '\n';
        if (condition) ++passed_;
        else ++failed_;
    }
    template<class Action> void Throws(Action action, const std::string& description) {
        bool thrown=false;
        try { action(); } catch(const std::exception&) { thrown=true; }
        Check(thrown,description);
    }
    int Finish() const {
        std::cout << "Passed: " << passed_ << ", failed: " << failed_ << '\n';
        return failed_ ? 1 : 0;
    }
private:
    int passed_=0, failed_=0;
};
