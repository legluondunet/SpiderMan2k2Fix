#include "sdl3_gameplay_axes.h"
#include <limits>
using namespace sdl3_gameplay_axes;
int main() {
    Policy p;State s{};
    s.axes={.5f,-.8f,1.f,-1.f,1.f,1.f};
    p.update(s,1,true);
    if(p.read(x_action)!=0||p.read(y_action)!=0)return 1;
    s.axes[0]=s.axes[1]=0;p.update(s,1,true);
    s.axes[0]=.5f;s.axes[1]=-.8f;p.update(s,1,true);
    if(p.read(x_action)!=.5f||p.read(y_action)!=-.8f||
       p.read(0xc4)!=0||p.read(0xc5)!=0||p.read(0xb8)!=0)return 2;
    if(combine(-1.f,.5f)!=-1.f||combine(1.f,-.8f)!=1.f||
       combine(0.f,-.8f)!=-.8f||combine(0.f,0.f)!=0.f)return 3;
    if(combine(0.f,std::numeric_limits<float>::quiet_NaN())!=0.f)return 4;
    p.update(s,2,true);
    if(p.read(x_action)!=0||p.read(y_action)!=0)return 5;
    s={};p.update(s,2,true);
    s.axes[0]=-1.f;s.axes[1]=1.f;p.update(s,2,true);
    if(p.read(x_action)!=-1.f||p.read(y_action)!=1.f)return 6;
    p.update(s,2,false);
    if(p.read(x_action)!=0||p.read(y_action)!=0)return 7;
    p.update(s,2,true);
    if(p.read(x_action)!=0)return 8;
    s={};p.update(s,2,true);s.axes[1]=.2f;p.update(s,2,true);
    if(p.read(y_action)!=.2f)return 9;
    p.update(s,0,true);
    if(p.read(y_action)!=0)return 10;
    return 0;
}
