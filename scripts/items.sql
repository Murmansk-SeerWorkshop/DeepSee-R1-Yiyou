-- engine-next-91 原物品定义。保留现有的训练药池。
INSERT INTO battle_items(item_id,name,item_type,hp,pp,remove_mon_stat,remove_all_mon_stat,remove_bt_lv_down,bonus,max_count,raw_json) VALUES
(300013,'高级体力药剂',NULL,100,NULL,NULL,NULL,NULL,NULL,9999,'{"ID": 300013, "Name": "高级体力药剂", "Max": 9999, "Desc": "恢复精灵100体力（不能在巅峰对决中使用）", "HP": 100}'),
(300017,'中级活力药剂',NULL,NULL,10,NULL,NULL,NULL,NULL,999,'{"ID": 300017, "Name": "中级活力药剂", "Max": 999, "Desc": "恢复精灵技能使用次数10次", "PP": 10}'),
(300157,'上等体力药剂',NULL,200,NULL,NULL,NULL,NULL,NULL,999,'{"ID": 300157, "Name": "上等体力药剂", "Max": 999, "Desc": "上等体力药剂:恢复精灵200体力，在任意对战中均可使用", "HP": 200}')
ON CONFLICT(item_id) DO NOTHING;
