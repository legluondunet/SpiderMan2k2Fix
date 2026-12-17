#include "compass_layout.h"
#include <limits>
int main() {
    using namespace compass_layout;
    const Matrix original{.6f,.8f,0,0,-.8f,.6f,0,0,0,0,1,0,12,34,56,1};
    for(const auto dims:std::array<std::array<int,2>,11>{{{{1920,1200}},{{1920,1080}},{{1280,800}},{{1280,720}},{{1366,768}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{3840,1600}},{{5120,2160}}}}) {
        const int width=dims[0],height=dims[1];
        const int canvas=graphics::fit_4_3(width,height).w;
        auto matrix=original;
        if(!narrow_horizontal(matrix,width,height))return 1;
        for(unsigned i=0;i<16;++i) {
            const float expected=(i==0||i==4||i==8)?original[i]*float(canvas)/width:original[i];
            if(std::fabs(matrix[i]-expected)>1e-6f)return 2;
        }
    }
    if(!carousel_candidate(true,true,false,true,.7f,.5f)||
       carousel_candidate(true,true,false,false,.7f,.5f)||
       carousel_candidate(true,false,true,true,.7f,.5f)||
       carousel_candidate(true,true,true,true,.7f,.5f)||
       carousel_candidate(false,true,false,true,.7f,.5f)||
       carousel_candidate(true,true,false,true,.794375f,.845f))return 11;
    for(const auto dims:std::array<std::array<int,2>,7>{{{{1920,1080}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{3840,1600}},{{5120,2160}}}}) {
        CarouselViewport v{};
        if(!carousel_viewport(dims[0],dims[1],v))return 12;
        const auto canvas=graphics::fit_4_3(dims[0],dims[1]);
        const double center=(dims[0]-canvas.w)*.5+canvas.w*.7;
        if(v.width!=canvas.w||std::fabs(v.x+center*v.width/dims[0]-center)>.50001)return 13;
    }
    CarouselViewport v{};
    if(carousel_viewport(1440,1080,v)||carousel_viewport(5120,1440,v))return 14;
    if(!carousel_viewport(2560,1080,v)||v.x!=686||v.width!=1440)return 15;
    if(!carousel_mesh_signature(false,true,5,1056,64)||
       !carousel_mesh_signature(true,false,5,1097,0x80000040u)||
       !carousel_mesh_signature(true,true,5,1700,0x80000040u)||
       carousel_mesh_signature(false,false,5,1056,64)||
       carousel_mesh_signature(false,true,5,1097,64)||
       carousel_mesh_signature(true,true,5,1056,0x80000040u)||
       carousel_mesh_signature(true,true,5,1700,64)||
       carousel_mesh_signature(false,true,4,1056,64)||
       carousel_mesh_signature(true,true,5,1701,0x80000040u))return 16;
    auto matrix=original;
    if(narrow_horizontal(matrix,1600,1200)||matrix!=original)return 3;
    if(narrow_horizontal(matrix,5120,1440)||matrix!=original)return 4;
    if(narrow_horizontal(matrix,0,0)||matrix!=original)return 5;
    if(narrow_horizontal(matrix,3841,1600)||matrix!=original)return 8;
    if(narrow_horizontal(matrix,5121,2160)||matrix!=original)return 9;
    if(narrow_horizontal(matrix,640,481)||matrix!=original)return 10;
    matrix[3]=.1f;
    const auto non_affine=matrix;
    if(narrow_horizontal(matrix,1920,1200)||matrix!=non_affine)return 6;
    matrix=original;matrix[5]=std::numeric_limits<float>::infinity();
    if(narrow_horizontal(matrix,1920,1200)||!std::isinf(matrix[5]))return 7;
    return 0;
}
