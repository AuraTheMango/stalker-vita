#pragma once
#include "vita_cinematic_state.h"
#include "vita_ogg_decoder.h"
#include "vita_gl_device.h"
#include "vita_gl_texture.h"
#include "vita_ui_canvas.h"
using VitaCinematicLog=void(*)(const char*);
void set_vita_cinematic_source(VitaMediaOpen);
VitaMovieResult play_vita_movie(VitaGLDevice&,unsigned movie,unsigned volume,VitaCinematicLog log);
void browse_vita_cinematics(VitaGLDevice&,const VitaGLTexture&background,unsigned volume,VitaCinematicLog log);
GLuint prepare_vita_movie_hint(bool scene=false);
class VitaCinemaMenu {
public:
 ~VitaCinemaMenu(){release();}
 bool initialize();void release();
 void draw(VitaGLDevice&,const VitaGLTexture&,unsigned selected,bool error)const;
private:
 VitaUiCanvas m_canvas;
 GLuint m_title=0,m_hint=0,m_error=0;
 std::array<GLuint,vita_cinematics.size()>m_labels{};
};
