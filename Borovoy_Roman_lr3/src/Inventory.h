#pragma once
#include <array>
class Inventory {
public:
    void Add(int kind) { if(kind>=0 && kind<3 && counts_[kind]<1000000) ++counts_[kind]; }
    bool Take(int kind) {
        if (kind < 0 || kind >= 3 || counts_[kind] == 0) return false;
        --counts_[kind];
        return true;
    }
    int Count(int kind) const { return counts_.at(kind); }
private:
    friend class SaveRepository;
    std::array<int,3> counts_{};
};
