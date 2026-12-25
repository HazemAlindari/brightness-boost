// Dump C strings of a dyld-shared-cache image by loading it and walking its sections in memory.
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <mach-o/loader.h>
int main(int argc,char**argv){
  if(!dlopen(argv[1],RTLD_NOW)){fprintf(stderr,"dlopen: %s\n",dlerror());return 1;}
  const char*base=strrchr(argv[1],'/')+1;
  for(uint32_t i=0;i<_dyld_image_count();i++){
    const char*n=_dyld_get_image_name(i); if(!strstr(n,base))continue;
    const struct mach_header_64*mh=(void*)_dyld_get_image_header(i);
    const char*secs[][2]={{"__TEXT","__cstring"},{"__TEXT","__objc_methname"},{"__TEXT","__objc_classname"},{"__TEXT","__oslogstring"}};
    for(int s=0;s<4;s++){unsigned long sz=0;const char*p=(const char*)getsectiondata(mh,secs[s][0],secs[s][1],&sz);
      if(!p)continue; const char*e=p+sz; while(p<e){size_t l=strnlen(p,e-p); if(l>1)printf("%s\t%s\n",secs[s][1],p); p+=l+1;}}
    return 0;}
  fprintf(stderr,"image not found\n");return 1;}
