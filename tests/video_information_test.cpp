#include "video_information.h"
int main() {
    using namespace video_information;
    video_mode_observation::Sample s{};
    auto a=rows(s);
    if(a[0].source!=Source::unavailable||a[0].value!="UNAVAILABLE"||
       a[1].source!=Source::unavailable||a[1].value!="UNAVAILABLE")return 1;
    s.available=true;s.surface.width=1920;s.surface.height=1080;s.surface.format=22;
    a=rows(s);
    if(a[0].value!="1920 X 1080"||a[1].value!="32 BIT"||
       a[0].source!=Source::measured_backbuffer||a[1].source!=Source::measured_backbuffer)return 2;
    if(a[2].value!="UNLIMITED"||a[3].value!="OFF"||a[4].value!="EVERYTHING"||
       a[5].value!="ON"||a[6].value!="HIGH RES")return 3;
    for(unsigned i=2;i<a.size();++i)if(a[i].source!=Source::requested_quality)return 4;
    s.surface.width=1024;s.surface.height=768;s.surface.format=23;
    a=rows(s);if(a[0].value!="1024 X 768"||a[1].value!="16 BIT")return 5;
    s.surface.format=999;a=rows(s);
    if(a[1].source!=Source::unavailable||a[1].value!="UNAVAILABLE")return 6;
    for(const auto dims:{std::array<int,2>{1920,1080},std::array<int,2>{1920,1200},std::array<int,2>{1024,768}}) {
        const auto l=layout(dims[0],dims[1]);
        const auto c=graphics::fit_4_3(dims[0],dims[1]);
        if(l.left<=c.x||l.right>=c.x+c.w||l.left>=l.right||
           l.back_x!=c.x+c.w/2||l.back_y<=l.row_y.back())return 7;
        for(unsigned i=1;i<l.row_y.size();++i)if(l.row_y[i]<=l.row_y[i-1])return 8;
    }
    if(action(Input::cancel)!=Action::back||action(Input::confirm)!=Action::back)return 9;
    for(auto input:{Input::left,Input::right,Input::up,Input::down,Input::defaults,Input::custom_setup})
        if(action(input)!=Action::none)return 10;
    if(std::wstring_view(quality_settings[0].value)!=L"32"||
       std::wstring_view(quality_settings[2].value)!=L"0"||
       std::wstring_view(quality_settings[3].value)!=L"0"||
       std::wstring_view(quality_settings[4].value)!=L"3"||
       std::wstring_view(quality_settings[5].value)!=L"1"||
       std::wstring_view(quality_settings[6].value)!=L"2")return 11;
    return 0;
}
