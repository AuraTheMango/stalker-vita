from pathlib import Path
import sys
root=Path(__file__).resolve().parent.parent/"xrGame"
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
s=(root/"main.cpp").read_text()
a=s.index("const auto select_mobile_view =")
b=s.index("\n\tstd::vector<size_t> terrain_coverage_draws",a)
(out/"mobile_selection.inc").write_text(s[a:b])
