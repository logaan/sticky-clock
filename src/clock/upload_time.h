#pragma once
#include <cstring>

inline int decimalPair(const char *s,int limit) {
    if (s[0]<'0' || s[0]>'9' || s[1]<'0' || s[1]>'9') return -1;
    int n=(s[0]-'0')*10+s[1]-'0';
    return n<limit ? n : -1;
}

inline int uploadSeconds(const char *line) {
    if (std::strlen(line)!=13 || std::strncmp(line,"TIME ",5) || line[7]!=':' || line[10]!=':') return -1;
    int h=decimalPair(line+5,24), m=decimalPair(line+8,60), s=decimalPair(line+11,60);
    return h<0 || m<0 || s<0 ? -1 : h*3600+m*60+s;
}
