// ior [substring...] : sample IOReport channels whose group/subgroup/name contains any substring (case-insensitive)
#import <Foundation/Foundation.h>
typedef struct IOReportSubscription* IOReportSubscriptionRef;
extern CFDictionaryRef IOReportCopyAllChannels(uint64_t,uint64_t);
extern IOReportSubscriptionRef IOReportCreateSubscription(void*,CFMutableDictionaryRef,CFMutableDictionaryRef*,uint64_t,CFTypeRef);
extern CFDictionaryRef IOReportCreateSamples(IOReportSubscriptionRef,CFMutableDictionaryRef,CFTypeRef);
extern void IOReportIterate(CFDictionaryRef,int(^)(CFDictionaryRef));
extern CFStringRef IOReportChannelGetGroup(CFDictionaryRef);
extern CFStringRef IOReportChannelGetSubGroup(CFDictionaryRef);
extern CFStringRef IOReportChannelGetChannelName(CFDictionaryRef);
extern int IOReportChannelGetFormat(CFDictionaryRef);
extern int64_t IOReportSimpleGetIntegerValue(CFDictionaryRef,int*);
int main(int argc,char**argv){@autoreleasepool{
  CFMutableDictionaryRef all=CFDictionaryCreateMutableCopy(0,0,IOReportCopyAllChannels(0,0));
  CFMutableDictionaryRef sub=NULL; IOReportSubscriptionRef s=IOReportCreateSubscription(NULL,all,&sub,0,NULL);
  if(!s){fprintf(stderr,"subscription failed\n");return 1;}
  CFDictionaryRef samp=IOReportCreateSamples(s,sub,NULL);
  IOReportIterate(samp,^int(CFDictionaryRef ch){
    NSString*g=(__bridge id)IOReportChannelGetGroup(ch),*sg=(__bridge id)IOReportChannelGetSubGroup(ch),*n=(__bridge id)IOReportChannelGetChannelName(ch);
    NSString*full=[[NSString stringWithFormat:@"%@ / %@ / %@",g,sg,n] lowercaseString]; BOOL m=argc<2;
    for(int i=1;i<argc;i++) if([full containsString:[@(argv[i]) lowercaseString]]) m=YES;
    if(m){int fmt=IOReportChannelGetFormat(ch); if(fmt==1) printf("%s / %s / %s = %lld\n",g.UTF8String,sg.UTF8String,n.UTF8String,IOReportSimpleGetIntegerValue(ch,NULL)); else printf("%s / %s / %s (fmt %d)\n",g.UTF8String,sg.UTF8String,n.UTF8String,fmt);}
    return 0;});
}return 0;}
