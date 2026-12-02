#include "movie_layout.h"
#include <stdexcept>
int main() {
    auto a=movie_layout::fit(1920,1080,640,427);
    if(a.canvas.x!=240||a.canvas.y!=0||a.canvas.w!=1440||a.canvas.h!=1080)return 1;
    if(a.content.x!=240||a.content.y!=59||a.content.w!=1440||a.content.h!=961)return 2;
    auto b=movie_layout::fit(640,480,640,480);
    if(b.content.x||b.content.y||b.content.w!=640||b.content.h!=480)return 3;
    auto c=movie_layout::fit(1280,1024,640,480);
    if(c.canvas.x||c.canvas.y!=32||c.canvas.w!=1280||c.canvas.h!=960)return 4;
    auto e=movie_layout::fit(1080,1920,320,240);
    if(e.canvas.w!=1080||e.canvas.h!=810||e.content.w!=540||e.content.h!=405)return 5;
    try{movie_layout::fit(1920,1080,1024,512);return 6;}catch(const std::runtime_error&){}
    try{movie_layout::fit(1920,1080,0,427);return 7;}catch(const std::runtime_error&){}
    return 0;
}
