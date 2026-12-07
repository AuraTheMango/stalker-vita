"""Check actual Vita compiler stack reports for the startup/save path."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def rows(name):
    result=[]
    for f in root.rglob(name):
        for line in f.read_text().splitlines():
            parts=line.split("\t")
            if len(parts)>=3:
                result.append((parts[0],int(parts[1]),parts[2]))
    assert result,name
    return result
save=rows("vita_save.cpp.su")
required=["bool {anonymous}::valid(","list_vita_saves(","read_vita_save(","write_vita_save(","write_vita_slot(","remember_vita_world(","change_vita_zone("]
for key in required:
    matched=[r for r in save if key in r[0]]
    assert matched,key
    for name,size,kind in matched:
        assert size<=1024,(name,size)
        assert kind=="static",(name,kind)
        print(name.split(":")[-1],size,"bytes")
main=[r for r in rows("main.cpp.su") if "int main(int, char**)" in r[0] and "lambda" not in r[0]]
assert len(main)==1,main
assert main[0][1]<=150*1024,main
print("Main frame:",main[0][1],"bytes; save path frames <= 1024 bytes")
