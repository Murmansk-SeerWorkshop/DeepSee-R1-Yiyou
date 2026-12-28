# 随包数据说明

对战配置由本版本的 SQLite 数据库按列投影得到。精灵 raw_json 仅保留以下字段，额外招式仅保留编号。

def_name, type, gender, hp, atk, def, sp_atk, sp_def, spd, extra_moves, sp_extra_moves

以巴鲁斯 v1.5.0 发行包的裁剪库为底，SHA-256 为 `0c5b6c5a6e36b7647a6fe363405bc32db215064b40494f925cd9b8db91ecb974`。训练使用皇御神临战甲，按本版训练库补回该套装的 4 行属性，未增加列或备注。精灵字段、名称、必要的效果与装备描述等沿用裁剪库。

训练发行包的 `engine/scripts/data/processed/seer_unity.sqlite` 为 8,585,216 字节，SHA-256 为 `cc3d2cf48661290d38ca42eab1b36bbd53db10141f757cb29612c6560e2ff9b5`。下表列出随包库的内容。游戏名称、说明文字和配置归相应权利人所有。

| 表 | 行数 | 列 |
|---|---:|---|
| side_effect | 2024 | id, arg_count |
| effect_info | 2443 | id, args_num, info, param |
| moves | 27516 | id, name, type_id, category, power, accuracy, priority, max_pp, must_hit, crit_rate, side_effect, side_effect_arg, info |
| custom_effect_programs | 6 | effect_id, skill_id, kind, name_zh, unit_json, memo |
| custom_effect_overrides | 17 | effect_id, override_type, map_value, source_scope, rationale |
| custom_skill_combo_rules | 16 | effect_id, min_arg_index, max_arg_index, schema_version, evidence |
| custom_skill_selection_routes | 91 | effect_id, phase, state, arg_adapter, schema_version, evidence |
| monster_learnable_moves | 82874 | monster_id, move_id, learning_lv |
| hide_moves | 2282 | pet_id, move_id |
| sp_hide_moves | 254 | monster, moves |
| monsters | 6579 | id, name, type, type2, hp, atk, def, sp_atk, sp_def, spd, soul_mark_id, raw_json |
| new_se | 400 | idx, stat, effect_id, args, desc, intro, star_level |
| equip | 351 | item_id, name, quality, suit_id, desc |
| suit | 481 | id, name, cloths, suitdes |
| custom_equip_stats | 32 | item_id, stat_index, amount, add_way, scope, target_monster, pvp, pve |
| custom_awakened_race | 29 | monster_id, icon_id, atk, sp_atk, def, sp_def, spd, hp |
| nature | 25 | id, name, atk, sp_atk, def, sp_def, spd |
| title_stats | 605 | id, name, atk, sp_atk, def, sp_def, spd, hp, target_monster, memo |
| mintmark | 3848 | id, name, effect_des, type, grade, quality, class_id, arg_json, base_json, max_json, monster_ids, hide, extra_json |
| battle_items | 15 | item_id, name, item_type, hp, pp, remove_mon_stat, remove_all_mon_stat, remove_bt_lv_down, bonus, max_count |
| effect_icon | 2180 | id, pet_id, effect_id, kind, args, tips, come |
| effect_des | 608 | id, kind, kinddes, desc |
| skill_types | 139 | id, en, cn, att |
| types_relation | 676 | attacker_type, defender_type, multiple |

## 训练配置和存档

仓库提供引擎规则与效果定义、禁选名单、精灵和技能编号、词表、可见信息规则、阵容培养模板、抽样权重、新精灵出场计划和训练超参数。培养与配招含推断值。引擎目录下的 SQL 是历史补丁，随包库已经就绪，不要重放补丁。

数据库和两个 PyTorch 存档仅在训练发行包里。完整档含模型、预测头、优化器、随机状态、训练进度和累计统计。推理档含模型、词表、网络形状、引擎摘要、步数和局数。没有附带玩家对局记录、真实对手阵容样例或外部陪练。运行时生成的日志、存档和评测明细留在本机。
