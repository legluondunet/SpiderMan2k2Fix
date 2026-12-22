#ifdef NDEBUG
#undef NDEBUG
#endif
#include "screenshot_toast_runtime.h"
#include <cassert>
#include <array>
using namespace screenshot_toast::d3d8;
namespace {
constexpr UINT pitch=512*4+16;
struct Texture {
    void** table;
    std::vector<unsigned char> data=std::vector<unsigned char>(pitch*512);
    unsigned releases=0,locks=0,unlocks=0;
};
struct Device {
    void** table;
    Texture* texture;
    unsigned creates=0;
};
ULONG WINAPI release(void* p) {return ++static_cast<Texture*>(p)->releases;}
HRESULT WINAPI lock(void* p,UINT,void* out,const RECT*,DWORD) {
    auto& t=*static_cast<Texture*>(p);++t.locks;
    *static_cast<Locked*>(out)={INT(pitch),t.data.data()};return 0;
}
HRESULT WINAPI unlock(void* p,UINT) {++static_cast<Texture*>(p)->unlocks;return 0;}
HRESULT WINAPI create(void* p,UINT w,UINT h,UINT levels,DWORD usage,DWORD format,DWORD pool,void** out) {
    auto& d=*static_cast<Device*>(p);++d.creates;
    assert(w==512&&h==512&&levels==1&&usage==0&&format==21&&pool==1);
    *out=d.texture;return 0;
}
}
int main() {
    std::array<void*,18> texture_table{};
    texture_table[2]=reinterpret_cast<void*>(&release);
    texture_table[16]=reinterpret_cast<void*>(&lock);
    texture_table[17]=reinterpret_cast<void*>(&unlock);
    Texture source{texture_table.data()},temporary{texture_table.data()};
    std::array<void*,21> device_table{};
    device_table[20]=reinterpret_cast<void*>(&create);
    Device device{device_table.data(),&temporary};
    source.data[0]=42;source.data[pitch]=77;source.data[pitch*511+2047]=91;
    {
        Font font;
        font.on_device(&device);
        assert(font.read_native(&source,21)&&font.ready());
        assert(source.locks==1&&source.unlocks==1&&source.releases==0&&device.creates==0);
        assert(font.pixels.size()==512*512*4);
        for(unsigned i=0;i<2;++i) {
            Ref frame;
            assert(font.upload(&device,frame));
            assert(frame.p==&temporary&&temporary.releases==i);
            assert(temporary.data[0]==42&&temporary.data[pitch]==77&&temporary.data[pitch*511+2047]==91);
        }
        assert(device.creates==2&&temporary.releases==2);
        // No driver calls when dropping/replacing the CPU cache, including
        // an exit that bypasses the GUI window-destruction callback.
        font.on_device(nullptr);
        assert(!font.ready()&&temporary.releases==2);
        font.on_device(&device);
        assert(font.read_native(&source,21));
    }
    assert(device.creates==2&&temporary.releases==2&&source.releases==0);
}
