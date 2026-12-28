-- 官方 equip 1300955，四件同文。只在头盔写 per_suit 一份。
INSERT INTO custom_equip_stats(item_id,stat_index,amount,add_way,scope,target_monster,pvp,pve,memo)
SELECT 1300955,i,n,0,'per_suit',0,1,0,'皇御神临战甲：双防速度各55、体力105'
FROM (SELECT 2 i,55 n UNION ALL SELECT 3,55 UNION ALL SELECT 4,55 UNION ALL SELECT 5,105)
WHERE NOT EXISTS(SELECT 1 FROM custom_equip_stats WHERE item_id=1300955 AND stat_index=i);
