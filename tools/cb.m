// cb get KEY | cb set KEY (b|i|f|s) VALUE  -- talk to corebrightnessd via the private BrightnessSystemClient
#import <Foundation/Foundation.h>
#import <dlfcn.h>
@interface BrightnessSystemClient : NSObject
- (id)copyPropertyForKey:(NSString*)key;
- (BOOL)setProperty:(id)value forKey:(NSString*)key;
@end
int main(int argc,char**argv){@autoreleasepool{
  dlopen("/System/Library/PrivateFrameworks/CoreBrightness.framework/CoreBrightness",RTLD_NOW);
  BrightnessSystemClient*c=[NSClassFromString(@"BrightnessSystemClient") new];
  if(!c){fprintf(stderr,"no client\n");return 1;}
  if(argc>=3&&!strcmp(argv[1],"get")){for(int i=2;i<argc;i++){id v=[c copyPropertyForKey:@(argv[i])];printf("%s = %s\n",argv[i],[[v description] UTF8String]?:"(nil)");}}
  else if(argc==5&&!strcmp(argv[1],"set")){id v; switch(argv[3][0]){case 'b':v=@(atoi(argv[4])!=0);v=[NSNumber numberWithBool:atoi(argv[4])];break;case 'i':v=@(atoi(argv[4]));break;case 'f':v=@(atof(argv[4]));break;default:v=@(argv[4]);}
    BOOL ok=[c setProperty:v forKey:@(argv[2])];printf("set %s -> %s : %s\n",argv[2],argv[4],ok?"OK":"FAILED");}
  else {fprintf(stderr,"usage\n");return 2;}
}return 0;}
