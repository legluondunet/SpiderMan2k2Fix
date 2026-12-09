#include "compass_layout.h"
#include <limits>
int main() {
    using namespace compass_layout;
    const Matrix original{.6f,.8f,0,0,-.8f,.6f,0,0,0,0,1,0,12,34,56,1};
    for(int width:{1920,1280}) {
        for(int height:{width==1920?1200:800,width==1920?1080:720}) {
            const int canvas=4*height/3;
            auto matrix=original;
            if(!narrow_horizontal(matrix,width,canvas))return 1;
            for(unsigned i=0;i<16;++i) {
                const float expected=(i==0||i==4||i==8)?original[i]*float(canvas)/width:original[i];
                if(std::fabs(matrix[i]-expected)>1e-6f)return 2;
            }
        }
    }
    auto matrix=original;
    if(narrow_horizontal(matrix,1600,1600)||matrix!=original)return 3;
    if(narrow_horizontal(matrix,2560,1440)||matrix!=original)return 4;
    if(narrow_horizontal(matrix,0,0)||matrix!=original)return 5;
    matrix[3]=.1f;
    const auto non_affine=matrix;
    if(narrow_horizontal(matrix,1920,1600)||matrix!=non_affine)return 6;
    matrix=original;matrix[5]=std::numeric_limits<float>::infinity();
    if(narrow_horizontal(matrix,1920,1600)||!std::isinf(matrix[5]))return 7;
    return 0;
}
