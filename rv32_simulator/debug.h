//main.c以外からinclude
extern unsigned char DebugLevel;
#define DEBUG_OUT(x,l) if(DebugLevel<l)x