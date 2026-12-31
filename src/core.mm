#include "core.h"
#include <cstdio>
#include <cstdlib>
int encode(NSURL *, int, int, void (^)(double), int bitrate = 0);
bool prepareMusic(NSString*,NSString*,NSString**);
bool combine(NSString*,NSString*,NSString*,NSString**);
static NSString* join(NSString* d,NSString* f){return [d stringByAppendingPathComponent:f];}
static NSData* preview(double t){
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(nullptr,1080,1920,8,1080*4,cs,(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|(CGBitmapInfo)kCGBitmapByteOrder32Little);CGColorSpaceRelease(cs);
    CGContextSetRGBFillColor(ctx,0,0,0,1);CGContextFillRect(ctx,CGRectMake(0,0,1080,1920));
    CGContextTranslateCTM(ctx,0,1920);CGContextScaleCTM(ctx,1,-1);
    drawScene(ctx,t);
    CGImageRef cg=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);
    NSBitmapImageRep* rep=[[NSBitmapImageRep alloc]initWithCGImage:cg];CGImageRelease(cg);
    return [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
}
bool produce(NSString *zip,NSString *music,NSString *dir,int year,NSString* mode,Status progress,NSString**result,NSString**error){
    auto fs=NSFileManager.defaultManager;
    progress(tr(@"读取健康数据", @"Reading Health export"),.02);
    if(!readZIP(zip,year,error))return false;
    NSString* summary=overview();
    if([mode isEqual:@"check"]){*result=summary;return true;}
    if([mode isEqual:@"full"]&&(report::endMonth!=12||report::endDay!=31)){*error=tr(@"导出包尚未覆盖到 12 月 31 日", @"This export does not cover December 31.");return false;}
    NSString *out=join(dir,[NSString stringWithFormat:tr(@"苹果健身年度报告-%d-V12-%@", @"Apple-Fitness-%d-EN-%@"),report::year,[NSUUID.UUID.UUIDString substringToIndex:6]]);
    NSString *tmp=join(NSTemporaryDirectory(), [@"FitnessV12-" stringByAppendingString:NSUUID.UUID.UUIDString]);
    NSError *err=nil;
    if(![fs createDirectoryAtPath:tmp withIntermediateDirectories:YES attributes:nil error:&err]){*error=err.localizedDescription;return false;}
    @try{
        if([mode isEqual:@"preview"]){
            for(double t:{2.,5.6,8.5,12.7,14.1,14.6,15.06,15.6,17.5,19.94,22.7,25.45,26.02,26.52,28.9,33.6,36.15,36.65,37.9})@autoreleasepool{
                if(![preview(t) writeToFile:join(tmp,[NSString stringWithFormat:@"frame%g.png",t]) atomically:YES]){*error=tr(@"预览写入失败", @"Could not save previews.");return false;}
            }
        }else{
            NSString* audio=music;
            if(music){
                progress(tr(@"准备自选音乐", @"Preparing audio"),.105);
                audio=join(tmp,@"audio.m4a");
                if(!prepareMusic(music,audio,error))return false;
            }
            for(int w:{1080,2160})@autoreleasepool{
                NSString *label=w==1080?@"1080p":@"4K";
                NSString *raw=join(tmp,[label stringByAppendingString:@"-video.mp4"]);
                NSString *name=[NSString stringWithFormat:tr(@"苹果健身年度报告-%d-V12-%@.mp4", @"Apple-Fitness-%d-EN-%@.mp4"),report::year,label];
                int code=encode([NSURL fileURLWithPath:raw],2352,w,^(double fraction){
                    progress([tr(@"渲染 ", @"Rendering ") stringByAppendingString:label],w==1080?.12+.23*fraction:.35+.63*fraction);
                });
                if(code){*error=tr(@"本机编码失败，请检查剩余空间和视频编码支持。", @"Encoding failed. Check free space and codec support.");return false;}
                if(!combine(raw,audio,join(tmp,name),error))return false;
            }
        }
        progress(tr(@"核对成片", @"Verifying output"),.99);
        if(![summary writeToFile:join(tmp,tr(@"数据核对.txt", @"Report.txt")) atomically:YES encoding:NSUTF8StringEncoding error:&err]||
          ![fs createDirectoryAtPath:out withIntermediateDirectories:YES attributes:nil error:&err]){*error=err.localizedDescription;return false;}
        for(NSString *name in [fs contentsOfDirectoryAtPath:tmp error:NULL]){
            if([name hasSuffix:@"-video.mp4"]||[name hasSuffix:@".m4a"])continue;
            if(![fs moveItemAtPath:join(tmp,name) toPath:join(out,name) error:&err]){*error=err.localizedDescription;return false;}
        }
        *result=out;progress(tr(@"已完成", @"Complete"),1);return true;
    }@finally{
        // Only this invocation's private encoding intermediates.
        [fs removeItemAtPath:tmp error:NULL];
    }
}
