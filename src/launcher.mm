#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "core.h"

// Draw the same opaque surface in live windows and offscreen documentation previews.
@interface StudioBackground : NSView
@end
@implementation StudioBackground
-(void)drawRect:(NSRect)rect{
    [[NSColor colorWithWhite:.06 alpha:1] setFill];
    NSRectFill(rect);
}
@end

@interface ActionButton : NSButton
@end
@implementation ActionButton
-(void)drawRect:(NSRect)rect{
    NSRect face=NSInsetRect(self.bounds,1,2);
    NSColor *c=self.enabled?[NSColor colorWithRed:.66 green:.96 blue:.08 alpha:1]:[NSColor colorWithWhite:.19 alpha:1];
    if(self.highlighted&&self.enabled)c=[NSColor colorWithRed:.53 green:.84 blue:.07 alpha:1];
    [c setFill];[[NSBezierPath bezierPathWithRoundedRect:face xRadius:14 yRadius:14] fill];
    NSDictionary *attrs=@{NSFontAttributeName:[NSFont systemFontOfSize:16 weight:.38],NSForegroundColorAttributeName:self.enabled?NSColor.blackColor:[NSColor colorWithWhite:.69 alpha:1]};
    NSSize size=[self.title sizeWithAttributes:attrs];
    [self.title drawAtPoint:NSMakePoint(NSMidX(face)-size.width/2,NSMidY(face)-size.height/2) withAttributes:attrs];
}
@end
@interface Studio : NSObject<NSApplicationDelegate,NSWindowDelegate>
@property(strong) NSWindow *window;
@property(strong) NSButton *chooseData,*chooseMusic,*start,*clearMusic;
@property(strong) NSTextField *zipName,*songName,*status;
@property(strong) NSProgressIndicator *bar;
@property(copy) NSString *zip,*music,*out;
@property(strong) NSSegmentedControl *language;
@property(strong) NSTextField *heading,*dataLabel,*musicLabel;
@property BOOL working;
@end
@implementation Studio
-(NSTextField*)title:(NSString*)str x:(CGFloat)x y:(CGFloat)y width:(CGFloat)w size:(CGFloat)s color:(NSColor*)c weight:(CGFloat)weight center:(BOOL)center{
    NSTextField *text=[NSTextField labelWithString:str];
    text.font=[NSFont systemFontOfSize:s weight:weight];
    text.frame=NSMakeRect(x,y,w,ceil(s*1.5));text.textColor=c;
    text.alignment=center?NSTextAlignmentCenter:NSTextAlignmentLeft;
    text.lineBreakMode=NSLineBreakByTruncatingMiddle;
    [self.window.contentView addSubview:text];return text;
}
-(NSButton*)button:(NSString*)text action:(SEL)action x:(CGFloat)x y:(CGFloat)y w:(CGFloat)w{
    NSButton* button=[NSButton buttonWithTitle:text target:self action:action];
    button.bezelStyle=NSBezelStyleRounded;
    button.frame=NSMakeRect(x,y,w,36);
    [self.window.contentView addSubview:button];return button;
}
-(void)group:(CGFloat)y{
    NSView* region=[[NSView alloc]initWithFrame:NSMakeRect(28,y,454,78)];
    region.wantsLayer=YES;region.layer.cornerRadius=15;
    region.layer.backgroundColor=[NSColor colorWithWhite:.134 alpha:1].CGColor;
    [self.window.contentView addSubview:region];
}
-(void)makeWindow{
    self.window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,510,558)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskFullSizeContentView
        backing:NSBackingStoreBuffered defer:NO];
    self.window.contentView=[[StudioBackground alloc]initWithFrame:self.window.contentView.bounds];
    self.window.delegate=self;self.window.releasedWhenClosed=NO;
    self.window.title=@"Apple 健身年度报告";
    self.window.titleVisibility=NSWindowTitleHidden;
    self.window.titlebarAppearsTransparent=YES;
    self.window.movableByWindowBackground=YES;
    self.window.backgroundColor=[NSColor colorWithWhite:.06 alpha:1];
    self.window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    NSColor *gray=[NSColor colorWithWhite:.72 alpha:1],*white=NSColor.whiteColor;
    NSImageView *icon=[[NSImageView alloc]initWithFrame:NSMakeRect(206,428,98,98)];
    icon.image=iconImage();icon.imageScaling=NSImageScaleProportionallyUpOrDown;[self.window.contentView addSubview:icon];
    self.heading=[self title:@"Apple 健身年度报告" x:20 y:373 width:470 size:30 color:white weight:.52 center:YES];
    self.language=[NSSegmentedControl segmentedControlWithLabels:@[@"中文",@"English"]
        trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(changeLanguage:)];
    self.language.frame=NSMakeRect(145,340,220,30);
    self.language.selectedSegment=video::english?1:0;
    self.language.accessibilityLabel=@"视频语言 / Video language";
    [self.window.contentView addSubview:self.language];
    [self group:252];[self group:162];
    self.dataLabel=[self title:@"健康数据" x:47 y:291 width:257 size:16 color:white weight:.35 center:NO];
    self.zipName=[self title:@"选择 Apple 健康导出的 ZIP 原文件" x:47 y:266 width:300 size:13 color:gray weight:.12 center:NO];
    self.chooseData=[self button:@"选择 ZIP…" action:@selector(data:) x:354 y:273 w:111];
    self.musicLabel=[self title:@"背景音乐" x:47 y:201 width:260 size:16 color:white weight:.35 center:NO];
    self.songName=[self title:@"选本地音乐或视频，留空则导出静音版" x:47 y:176 width:293 size:13 color:gray weight:.12 center:NO];
    self.chooseMusic=[self button:@"选择配乐…" action:@selector(song:) x:354 y:183 w:111];
    self.clearMusic=[self button:@"清除" action:@selector(clear:) x:290 y:183 w:61];self.clearMusic.hidden=YES;
    self.bar=[[NSProgressIndicator alloc]initWithFrame:NSMakeRect(42,135,426,8)];
    self.bar.indeterminate=NO;self.bar.hidden=YES;self.bar.maxValue=1;
    [self.window.contentView addSubview:self.bar];
    self.status=[self title:@"仅在本机处理，视频保存在 ZIP 旁的新文件夹" x:26 y:105 width:458 size:13 color:gray weight:.15 center:YES];
    self.start=[[ActionButton alloc]initWithFrame:NSMakeRect(72,37,366,50)];
    self.start.title=@"生成 1080p 和 4K 视频";self.start.target=self;self.start.action=@selector(run:);
    self.start.bordered=NO;[self.window.contentView addSubview:self.start];
    self.start.keyEquivalent=@"\r";self.start.enabled=NO;
    [self changeLanguage:self.language];
    [self.window center];
}
-(void)changeLanguage:(NSSegmentedControl*)sender{
    video::english=sender.selectedSegment==1;
    self.window.title=tr(@"Apple 健身年度报告",@"Apple Fitness Year in Review");
    self.heading.stringValue=self.window.title;
    self.heading.font=[NSFont systemFontOfSize:video::english?26:30 weight:.52];
    self.dataLabel.stringValue=tr(@"健康数据",@"Apple Health export");
    self.musicLabel.stringValue=tr(@"背景音乐",@"Music (optional)");
    self.chooseData.title=tr(@"选择 ZIP…",@"Choose ZIP…");
    self.chooseMusic.title=tr(@"选择配乐…",@"Add audio…");
    self.clearMusic.title=tr(@"清除",@"Clear");
    if(!self.zip)self.zipName.stringValue=tr(@"选择 Apple 健康导出的 ZIP 原文件",@"Use the original ZIP from Apple Health");
    if(!self.music)self.songName.stringValue=tr(@"选本地音乐或视频，留空则导出静音版",@"Select audio or video, or leave silent");
    [self reset];
}
-(void)applicationDidFinishLaunching:(NSNotification*)note{
    [self makeWindow];[self.window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender{return YES;}
-(BOOL)windowShouldClose:(NSWindow*)sender{return !self.working;}
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender{
    return self.working?NSTerminateCancel:NSTerminateNow;
}
-(void)reset{
    self.out=nil;self.start.title=tr(@"生成 1080p 和 4K 视频", @"Export 1080p and 4K videos");
    self.bar.hidden=YES;self.start.enabled=self.zip.length>0;
    self.status.stringValue=tr(@"仅在本机处理，视频保存在 ZIP 旁的新文件夹", @"Processed locally. Files are saved next to your ZIP.");
}
-(void)data:(id)sender{
    NSOpenPanel *o=[NSOpenPanel openPanel];o.allowedContentTypes=@[UTTypeZIP];o.prompt=tr(@"选用健康数据", @"Select export");
    o.canChooseDirectories=NO;o.allowsMultipleSelection=NO;
    [o beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse response){
        if(response==NSModalResponseOK){self.zip=o.URL.path;self.zipName.stringValue=o.URL.lastPathComponent;[self reset];}
    }];
}
-(void)song:(id)sender{
    NSOpenPanel *o=[NSOpenPanel openPanel];o.allowedContentTypes=@[UTTypeAudio,UTTypeMovie];
    o.message=tr(@"从开头连续播放 39.2 秒，末尾渐出。短音轨结束后保留静音。", @"Play from the start and fade out. Short tracks end in silence.");o.prompt=tr(@"使用此音轨", @"Use audio");
    [o beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse response){
        if(response==NSModalResponseOK){
            self.music=o.URL.path;self.songName.stringValue=o.URL.lastPathComponent;
            [self.songName setFrameSize:NSMakeSize(233,21)];self.clearMusic.hidden=NO;[self reset];
        }
    }];
}
-(void)clear:(id)sender{
    self.music=nil;self.songName.stringValue=tr(@"选本地音乐或视频，留空则导出静音版", @"Select audio or video, or leave silent");
    [self.songName setFrameSize:NSMakeSize(293,21)];self.clearMusic.hidden=YES;[self reset];
}
-(void)setBusy:(BOOL)b{
    self.working=b;self.start.enabled=!b;self.language.enabled=!b;
    self.chooseData.enabled=!b;self.chooseMusic.enabled=!b;self.clearMusic.enabled=!b;
    self.start.title=b?tr(@"正在生成…", @"Exporting…"):tr(@"生成 1080p 和 4K 视频", @"Export 1080p and 4K videos");
}
-(void)run:(id)sender{
    if(self.out){[NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:self.out]];return;}
    if(!self.zip.length||self.working)return;
    [self setBusy:YES];self.bar.hidden=NO;self.bar.doubleValue=0;self.status.stringValue=tr(@"准备读取健康数据", @"Preparing export");
    NSString *helper=[NSBundle.mainBundle.executablePath.stringByDeletingLastPathComponent stringByAppendingPathComponent:@"Render"];
    NSArray *args=@[self.zip,self.zip.stringByDeletingLastPathComponent,@"render",self.music?:@"",@"--lang",video::english?@"en":@"zh"];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0), ^{@autoreleasepool{
        NSTask *task=[NSTask new];task.executableURL=[NSURL fileURLWithPath:helper];task.arguments=args;
        NSPipe *pipe=[NSPipe pipe];task.standardOutput=pipe;task.standardError=pipe;
        NSString *path=nil,*failure=tr(@"请检查 ZIP 和配乐文件，再试一次。", @"Check the ZIP and audio file, then try again.");
        NSError *err=nil;
        if([task launchAndReturnError:&err]){
            FILE *file=fdopen(dup(pipe.fileHandleForReading.fileDescriptor),"r");
            char *buf=nullptr;size_t cap=0;
            while(getline(&buf,&cap,file)>0)@autoreleasepool{
                NSString *line=[[NSString stringWithUTF8String:buf] stringByTrimmingCharactersInSet:NSCharacterSet.newlineCharacterSet];
                if(!line.length)continue;
                if([line hasPrefix:@"OK\t"]){path=[line substringFromIndex:3];continue;}
                NSArray *fields=[line componentsSeparatedByString:@"\t"];
                if(fields.count<2){failure=line;continue;}
                double f=[fields[0] doubleValue];
                NSString *title=[NSString stringWithFormat:@"%@   %.0f%%",fields[1],f*100.];
                dispatch_async(dispatch_get_main_queue(), ^{self.bar.doubleValue=f;self.status.stringValue=title;});
            }
            free(buf);fclose(file);[task waitUntilExit];if(task.terminationStatus!=0)path=nil;
        }else failure=err.localizedDescription;
        dispatch_async(dispatch_get_main_queue(), ^{
            [self setBusy:NO];self.out=path;
            if(path){self.status.stringValue=tr(@"已保存两版视频和数据核对表", @"Both videos and your report have been saved.");self.start.title=tr(@"打开输出文件夹", @"Open output folder");}
            else{
                self.bar.hidden=YES;self.status.stringValue=tr(@"未完成生成", @"Export interrupted");
                NSAlert* msg=[NSAlert new];msg.messageText=tr(@"无法完成导出", @"Export failed");msg.informativeText=failure;
                [msg beginSheetModalForWindow:self.window completionHandler:nil];
            }
        });
    }});
}
@end
int main(int argc,char** argv){@autoreleasepool{
    NSApplication* app=[NSApplication sharedApplication];__attribute__((objc_precise_lifetime)) Studio *s=[Studio new];
    if(argc==3&&!strcmp(argv[1],"--icon-set")){
        NSImage *logo=iconImage();
        for(int base:{16,32,128,256,512})for(int scale:{1,2})@autoreleasepool{
            int w=base*scale;
            auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:w bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w*4 bitsPerPixel:32];
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
            [[NSColor colorWithWhite:.045 alpha:1]setFill];
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(w*.055,w*.055,w*.89,w*.89) xRadius:w*.205 yRadius:w*.205]fill];
            [logo drawInRect:NSMakeRect(w*.13,w*.13,w*.74,w*.74)];
            [NSGraphicsContext restoreGraphicsState];
            NSString *name=[NSString stringWithFormat:@"icon_%dx%d%@.png",base,base,scale==2?@"@2x":@""];
            [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[@(argv[2]) stringByAppendingPathComponent:name] atomically:YES];
        }
        return 0;
    }
    if(argc==3&&(!strcmp(argv[1],"--preview-ui")||!strcmp(argv[1],"--preview-ui-en"))){
        video::english=!strcmp(argv[1],"--preview-ui-en");
        [s makeWindow];NSView *v=s.window.contentView;[v displayIfNeeded];
        NSBitmapImageRep* rep=[v bitmapImageRepForCachingDisplayInRect:v.bounds];
        [v cacheDisplayInRect:v.bounds toBitmapImageRep:rep];
        return [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:@(argv[2]) atomically:YES]?0:1;
    }
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];app.delegate=s;[app run];return 0;
}}
