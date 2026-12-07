
#include "vita_underground.h"
#include <cassert>
#include <cstdio>
struct Ground{
 bool wall=false;
 bool height_at(float,float,float y,float,float,float&out){out=y;return true;}
 bool blocks_ray(const float*,const float*,float){return wall;}
 void slide_move(float,float,float&,float&,float&){}
};
int main(){
 Ground g;VitaUnderground u;VitaMutantState s;s.initialized=true;s.position={{{0,0,0},{100,0,0}}};
 assert(u.restore(s,g));auto e=u.update(g,100000,{0,0,2},true);assert(e[0].kind==4&&!e[0].damage);
 e=u.update(g,300000,{0,0,2},true);assert(!e[0].damage);
 e=u.update(g,700000,{0,0,2},true);assert(e[0].damage==18);
 assert(u.damage(0,12,800000));e=u.update(g,6000000,{0,0,2},true);assert(!e[0].damage&&!u.saved.health[0]);
 assert(u.restore(s,g));g.wall=true;e=u.update(g,100000,{0,0,2},true);assert(!e[0].kind);
 g.wall=false;e=u.update(g,300000,{100,0,15},true);assert(e[1].kind==4&&!e[1].damage);
 u.pause(5000000);e=u.update(g,5500000,{100,0,15},true);assert(!e[1].damage);
 g.wall=true;e=u.update(g,7000000,{100,0,15},true);assert(!e[1].damage);
 g.wall=false;e=u.update(g,12000000,{100,0,15},true);assert(e[1].kind==4);
 assert(!u.damage(1,1,12200000));e=u.update(g,14000000,{100,0,15},true);assert(!e[1].damage);
 e=u.update(g,16000000,{100,0,15},true);assert(e[1].damage==15);e=u.update(g,18000000,{100,0,15},true);assert(!e[1].damage);
 auto saved=u.saved;assert(u.restore(saved,g)&&u.saved.health[1]==17);
 printf("Mutants: occlusion, windup, attack timing, hit interruption, death, pause and persistence passed\n");
}
