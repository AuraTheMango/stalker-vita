from pathlib import Path
import sys
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
root=Path(__file__).resolve().parent.parent/"xrGame"
s=(root/"vita_cinematics.cpp").read_text()
s="\n".join(line for line in s.splitlines() if not line.startswith("#include <psp2/") and line!='#include "vita_cinematics.h"')
(out/"cinematic_player.inc").write_text(s)
s=(root/"vita_trader_ui.cpp").read_text()
a=s.index("GLuint prepare_vita_movie_hint(")
(out/"cinematic_ui.inc").write_text(s[a:])
