#import <AppKit/AppKit.h>
#include "language.h"
#include "report.h"
using Status=void (^)(NSString*,double);
bool produce(NSString *zip,NSString *music,NSString *dir,int year,NSString* mode,Status progress,NSString**result,NSString**error);
void drawScene(CGContextRef,double);
NSImage* iconImage();
