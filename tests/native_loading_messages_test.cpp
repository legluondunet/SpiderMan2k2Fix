#include "native_loading_messages.h"
int main() {
    using namespace native_loading_messages;
    for(std::size_t i=0;i<phases.size();++i) {
        // A fixed buffer avoids a locale-specific formatting dependency.
        char line[128]{};
        const auto prefix=phases[i].prefix;
        std::size_t n=0;
        for(char ch:prefix)line[n++]=ch;
        for(char ch:std::string_view("0.703000 seconds\r\n"))line[n++]=ch;
        const auto message=parse({line,n});
        if(!message.valid||message.phase!=i||message.microseconds!=703000)return 1;
    }
    if(parse("Level load time: 12.345678 seconds").microseconds!=12345678)return 2;
    if(parse("Level load time: 0.000000 seconds").valid==false)return 3;
    if(parse("Level load time: nan seconds").valid||
       parse("Level load time: -1.000000 seconds").valid||
       parse("Level load time: 1,000000 seconds").valid||
       parse("Level load time: 1.0 seconds").valid||
       parse("Level load time: 1000000.000000 seconds").valid||
       parse("Level load time: 1.000000 seconds\nsecret").valid||
       parse("unrelated debug output").valid||
       parse("Level load time: 1.000000 seconds extra").valid)return 4;
    return 0;
}
