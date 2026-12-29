from pathlib import Path
import json,sys,tempfile
f=Path(__file__).resolve().parents[1]/'forecast.json'
data=json.loads(f.read_bytes())
data['on']={'on':True,'off':False}[sys.argv[1]]
with tempfile.NamedTemporaryFile(dir=f.parent,delete=False) as out:
    out.write(json.dumps(data).encode())
Path(out.name).replace(f)
print('推演已'+('打开' if data['on'] else '关闭')+'，重开助手后生效。')
input('按回车键关闭。')
