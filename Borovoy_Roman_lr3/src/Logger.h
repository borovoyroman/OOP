#pragma once
#include <fstream>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <stdexcept>

struct SingleFileLog {
    const char* Path(int) const { return "game.log"; }
};
struct SplitFileLog {
    const char* Path(int kind) const {
        return kind < 2 ? "info.log" : "errors.log";
    }
};
struct NoFileLog {
    const char* Path(int) const { return nullptr; }
};

template<class Destination> class Logger {
public:
    explicit Logger(int mask = 15) { SetMask(mask); }
    void SetMask(int mask) {
        if (mask < 0 || mask > 15) throw std::invalid_argument("invalid log mask");
        mask_ = mask;
    }
    bool Write(int kind, const std::string& message) const {
        if (kind < 0 || kind > 3 || !(mask_ & (1 << kind))) return true;
        const char* path = destination_.Path(kind);
        if (!path) return true;
        std::ofstream file(path, std::ios::app);
        if (!file) return false;
        const char* names[] = {"PROGRAM", "GAME", "PROGRAM_ERROR", "GAME_ERROR"};
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        if (auto* local = std::localtime(&now))
            file << std::put_time(local, "%Y-%m-%d %H:%M:%S") << ' ';
        file << names[kind] << ' ' << message << '\n';
        file.close();
        return bool(file);
    }
private:
    Destination destination_;
    int mask_ = 15;
};
