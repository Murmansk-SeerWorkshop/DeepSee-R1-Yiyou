#ifndef MARK_H
#define MARK_H

#include <vector>
#include <string>
#include <algorithm>

class BattleContext;

 



























class Mark
{
    public:
        Mark(int id, const std::string& name, int count = 0)
            : id(id), name(name), count(count) {}
        ~Mark() = default;

        int id;
        std::string name;
        int count;   
};

 

 


inline bool has_mark(const std::vector<Mark>& marks, int mark_id) {
    for (const auto& m : marks) {
        if (m.id == mark_id && m.count >= 0) {
            return true;
        }
    }
    return false;
}

 


inline void add_mark(std::vector<Mark>& marks, int mark_id,
                     const std::string& name, int count = 0) {
    for (auto& m : marks) {
        if (m.id == mark_id) {
            m.count = count;
            return;
        }
    }
    marks.emplace_back(mark_id, name, count);
}

 


inline void remove_mark(std::vector<Mark>& marks, int mark_id) {
    marks.erase(
        std::remove_if(marks.begin(), marks.end(),
                       [mark_id](const Mark& m) { return m.id == mark_id; }),
        marks.end());
}

 



inline void tick_mark_count(std::vector<Mark>& marks, int mark_id) {
    for (auto it = marks.begin(); it != marks.end(); ++it) {
        if (it->id == mark_id && it->count > 0) {
            --it->count;
            if (it->count <= 0) {
                marks.erase(it);
            }
            return;
        }
    }
}

#endif
