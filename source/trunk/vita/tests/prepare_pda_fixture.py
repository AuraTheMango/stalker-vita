from pathlib import Path
import sys
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
root=Path(__file__).resolve().parent.parent/"xrGame"
source=(root/"vita_trader_ui.cpp").read_text()
(out/"pda_impl.inc").write_text(source[source.index("bool VitaPdaUI::initialize()"):])
header=(root/"vita_pda_ui.h").read_text()
(out/"pda_class.inc").write_text(header[header.index("class VitaPdaUI"):].replace("private:","public:"))

source=(root/"vita_hud.cpp").read_text()
(out/"pda_map.inc").write_text(source[source.index("void VitaHud::draw_pda("):source.index("void VitaHud::release()")])
