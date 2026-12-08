#pragma once
#include <cstring>

inline int uploadSeconds(const char *line) {
    if (std::strlen(line)!=13 || std::strncmp(line,"TIME ",5) || line[7]!=':' || line[10]!=':') return -1;
    auto pair=[&](int i) {
        char a=line[i], b=line[i+1];
        if (a<'0' || a>'9' || b<'0' || b>'9') return -1;
        return (a-'0')*10+b-'0';
    };
    int h=pair(5), m=pair(8), s=pair(11);
    return h>=0 && h<24 && m>=0 && m<60 && s>=0 && s<60 ? h*3600+m*60+s : -1;
}
