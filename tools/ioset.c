// ioset REGISTRY_ID_HEX KEY INTVALUE
#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach/mach_error.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
  uint64_t id=strtoull(argv[1],0,16);
  io_service_t s=IOServiceGetMatchingService(kIOMainPortDefault,IORegistryEntryIDMatching(id));
  if(!s){printf("no service\n");return 1;}
  CFStringRef k=CFStringCreateWithCString(0,argv[2],kCFStringEncodingUTF8);
  long long v=atoll(argv[3]); CFNumberRef num=CFNumberCreate(0,kCFNumberSInt64Type,&v);
  kern_return_t kr=IORegistryEntrySetCFProperty(s,k,num);
  printf("0x%llx set %s=%lld (%.1f) -> kr=0x%x (%s)\n",id,argv[2],v,v/65536.0,kr,mach_error_string(kr)); return 0;}
