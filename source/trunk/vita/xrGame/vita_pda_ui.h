#pragma once
#include "vita_pda.h"
#include "vita_ui_canvas.h"
#include "vita_ui_page_cache.h"
class VitaPdaUI{
public:
 ~VitaPdaUI(){release();}
 bool open(VitaPdaDocument document);
 bool change_tab(int direction);
 bool move_page(int direction);
 void draw(bool has_map)const;
 void release();
 VitaPdaNavigation navigation;
private:
 bool initialize();
 bool show(const VitaPdaNavigation&next);
 VitaPdaDocument m_document;
 VitaUiCanvas m_canvas;
 VitaUiPageCache<4>m_cache;
 std::array<GLuint,vita_pda_tab_count>m_tabs{};
 GLuint m_white=0,m_hint=0,m_map_hint=0,m_title=0,m_body=0,m_page=0;
 unsigned m_language=99;
};
