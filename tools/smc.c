// smc dump PREFIXCHARS : print all flt/numeric SMC keys whose first char is in PREFIXCHARS;  smc get KEY...
#include <IOKit/IOKitLib.h>
#include <stdio.h>
#include <string.h>
typedef struct{char major,minor,build,reserved[1];uint16_t release;}vers_t;
typedef struct{uint16_t version,length;uint32_t cpuPLimit,gpuPLimit,memPLimit;}plim_t;
typedef struct{uint32_t dataSize,dataType;char dataAttributes;}kinfo_t;
typedef struct{uint32_t key;vers_t vers;plim_t pLimitData;kinfo_t keyInfo;char result,status,data8;uint32_t data32;unsigned char bytes[32];}smc_t;
static io_connect_t conn;
static int call(smc_t*in,smc_t*out){size_t sz=sizeof(smc_t);return IOConnectCallStructMethod(conn,2,in,sizeof(smc_t),out,&sz);}
static uint32_t k4(const char*s){return (s[0]<<24)|(s[1]<<16)|(s[2]<<8)|s[3];}
static int rd(uint32_t key,smc_t*out,char*type){smc_t in={0};in.key=key;in.data8=9;if(call(&in,out)||out->result)return -1;kinfo_t ki=out->keyInfo;
  uint32_t t=ki.dataType;type[0]=t>>24;type[1]=t>>16;type[2]=t>>8;type[3]=t;type[4]=0;
  memset(&in,0,sizeof in);in.key=key;in.keyInfo.dataSize=ki.dataSize;in.data8=5;if(call(&in,out)||out->result)return -1;out->keyInfo=ki;return 0;}
static void show(uint32_t key){smc_t o;char t[5];if(rd(key,&o,t))return;char k[5]={key>>24,key>>16,key>>8,key,0};
  if(!strcmp(t,"flt ")){float f;memcpy(&f,o.bytes,4);printf("%s %.4f\n",k,f);}
  else if(!strcmp(t,"ui8 "))printf("%s %u\n",k,o.bytes[0]);
  else if(!strcmp(t,"ui16")){uint16_t v;memcpy(&v,o.bytes,2);printf("%s %u\n",k,v);}
  else if(!strcmp(t,"ui32")){uint32_t v;memcpy(&v,o.bytes,4);printf("%s %u\n",k,v);}}
int main(int argc,char**argv){io_service_t s=IOServiceGetMatchingService(kIOMainPortDefault,IOServiceMatching("AppleSMC"));
  if(IOServiceOpen(s,mach_task_self(),0,&conn)){printf("open failed\n");return 1;}
  if(argc>2&&!strcmp(argv[1],"get")){for(int i=2;i<argc;i++)show(k4(argv[i]));return 0;}
  smc_t o;char t[5];rd(k4("#KEY"),&o,t);uint32_t n=(o.bytes[0]<<24)|(o.bytes[1]<<16)|(o.bytes[2]<<8)|o.bytes[3];
  for(uint32_t i=0;i<n;i++){smc_t in={0},out;in.data8=8;in.data32=i;if(call(&in,out.bytes==0?&out:&out)||out.result)continue;char c=out.key>>24;if(argc<3||strchr(argv[2],c))show(out.key);}
  return 0;}
