#pragma once
 
 
namespace dido66 {
constexpr int pool=196401, stage=196402, expiry=196403, next=196404, duration=196405;
inline void clear(ElfPet& p) {
    remove_mark(p.marks,pool);
    remove_mark(p.marks,stage);
    p.on_stage_storage.erase(expiry);
}
inline void set(ElfPet& p,int field,int end) {
    clear(p);
    add_mark(p.marks,field,field==pool?"灵籁泳馆":"星璨舞台");
    p.on_stage_storage[expiry]=end;
}
}
