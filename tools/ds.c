#include <CoreGraphics/CoreGraphics.h>
#include <stdio.h>
#include <stdlib.h>
extern int DisplayServicesSetBrightness(CGDirectDisplayID,float);
extern int DisplayServicesGetBrightness(CGDirectDisplayID,float*);
int main(int c,char**v){CGDirectDisplayID d=CGMainDisplayID();float b=-1;if(c>1)printf("set rc=%d\n",DisplayServicesSetBrightness(d,atof(v[1])));DisplayServicesGetBrightness(d,&b);printf("slider=%.3f\n",b);return 0;}
