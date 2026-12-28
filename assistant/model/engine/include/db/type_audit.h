#ifndef DB_TYPE_AUDIT_H
#define DB_TYPE_AUDIT_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <stdexcept>
#include <string>
#include <vector>

namespace type_audit {

 
struct UnknownRef {
    std::string origin;    
                           
    int id = -1;           
    std::string name;      
    std::string detail;    
    std::string source;    
    bool acknowledged = false;    
    std::string note;             
};

 
 
 
 
struct KnownRef {
    const char* origin;
    int id;               
    const char* name;
    const char* note;
};

inline const std::vector<KnownRef>& known_unknown_refs() {
    static const std::vector<KnownRef> table = {
         
    };
    return table;
}

class Ledger {
public:
     
     
    void record(const std::string& origin, int id, const std::string& name,
                const std::string& detail, const std::string& source) {
        for (UnknownRef& r : refs_) {
            if (r.origin == origin && r.id == id && r.name == name) {
                return;    
            }
        }
        UnknownRef r;
        r.origin = origin;
        r.id = id;
        r.name = name;
        r.detail = detail;
        r.source = source;
        mark_acknowledged(r);
        refs_.push_back(std::move(r));
    }

     
    static void mark_acknowledged(UnknownRef& r) {
        for (const KnownRef& k : known_unknown_refs()) {
            if (k.origin == r.origin && k.id == r.id &&
                (k.name == nullptr || std::string(k.name) == r.name)) {
                r.acknowledged = true;
                r.note = k.note ? k.note : "";
                return;
            }
        }
    }

    bool empty() const { return refs_.empty(); }
    const std::vector<UnknownRef>& refs() const { return refs_; }

     
    std::string report() const {
        if (refs_.empty()) {
            return {};
        }
        std::string out;
        std::size_t fresh = 0;
        for (const UnknownRef& r : refs_) {
            if (!r.acknowledged) {
                ++fresh;
                out += "  ⚠️ 【未知属性引用】[" + r.origin + "] ";
                if (r.id >= 0) {
                    out += "id=" + std::to_string(r.id);
                    if (!r.name.empty()) {
                        out += " name='" + r.name + "'";
                    }
                } else if (!r.name.empty()) {
                    out += "name='" + r.name + "'";
                }
                out += " 没有任何映射\n      " + r.detail + "\n      首见：" + r.source + "\n";
            }
        }
        for (const UnknownRef& r : refs_) {
            if (r.acknowledged) {
                out += "  · [已备案 " + r.origin + " id=" + std::to_string(r.id) +
                       "] " + r.note + "\n";
            }
        }
        if (fresh == 0) {
            out += "  （全部条目已备案）\n";
        }
        return out;
    }

     
     
     
     
     
    std::string finalize(bool strict) const {
        const std::string rep = report();
        if (rep.empty()) {
            return {};
        }
        std::size_t fresh = 0;
        for (const UnknownRef& r : refs_) {
            if (!r.acknowledged) {
                ++fresh;
            }
        }
        const bool fail = (fresh > 0) || (strict && !refs_.empty());
        if (fail) {
            throw std::runtime_error(
                "未知属性引用（数据里的属性 id/名字没有映射，克制与本系判定会静默出错）：\n" +
                rep +
                (fresh > 0
                     ? "新增未知引用必须处置（补 skill_types 行 / 修数据 / 备案白名单）。\n"
                     : "STRICT 模式：已备案存量也不放行。\n"));
        }
        return rep;
    }

    void clear() { refs_.clear(); }

private:
    std::vector<UnknownRef> refs_;
};

 
inline Ledger& instance() {
    static Ledger ledger;
    return ledger;
}

 
 
 
inline std::string audit_now() {
#ifdef SBS_TYPE_AUDIT_STRICT
    constexpr bool kStrict = true;
#else
    constexpr bool kStrict = false;
#endif
    return instance().finalize(kStrict);
}

 
inline std::string source_of(const char* file, int line) {
    std::string s = file ? file : "?";
    s += ":";
    s += std::to_string(line);
    return s;
}

}   

#endif   
