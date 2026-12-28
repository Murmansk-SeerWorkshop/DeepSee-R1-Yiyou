-- Seer Unity 2026-12-27 awakendetail.bytes, blob 5ac5f3a7eccf53196ebee0534063d73839dc9cda
-- AdvEffect 2176 / Monster 3994. NewRace 顺序 HP Atk Def SpAtk SpDef Spd。
INSERT OR REPLACE INTO custom_awakened_race
(monster_id,icon_id,hp,atk,def,sp_atk,sp_def,spd) VALUES (3994,2176,183,160,115,80,115,137);
INSERT OR REPLACE INTO custom_skill_selection_routes
(effect_id,phase,state,arg_adapter,schema_version,evidence)
VALUES(2638,'selection','FIRST_MOVE_RIGHT','plain',1,'effect_info 2638 比较自身上限与对手余血，选招生效');
