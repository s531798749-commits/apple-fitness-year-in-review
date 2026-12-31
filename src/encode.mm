#import <AVFoundation/AVFoundation.h>
#import <CoreGraphics/CoreGraphics.h>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

extern void drawScene(CGContextRef ctx, double seconds);

static constexpr int fps = 60;

static bool render(CVPixelBufferRef frame, CGColorSpaceRef rgb, int i) {
    if (CVPixelBufferLockBaseAddress(frame, 0) != kCVReturnSuccess) return false;
    size_t w = CVPixelBufferGetWidth(frame), h = CVPixelBufferGetHeight(frame);
    CGContextRef ctx = CGBitmapContextCreate(CVPixelBufferGetBaseAddress(frame), w, h, 8,
        CVPixelBufferGetBytesPerRow(frame), rgb,
        (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | (CGBitmapInfo)kCGBitmapByteOrder32Little);
    if (ctx) {
        CGContextSetRGBFillColor(ctx, 0, 0, 0, 1);
        CGContextFillRect(ctx, CGRectMake(0, 0, w, h));
        CGContextTranslateCTM(ctx, 0, h);
        CGContextScaleCTM(ctx, w / 1080.0, -double(h) / 1920.0);
        drawScene(ctx, i / double(fps));
        CGContextRelease(ctx);
    }
    return CVPixelBufferUnlockBaseAddress(frame, 0) == kCVReturnSuccess && ctx;
}

int encode(NSURL *url, int n, int w, void (^progress)(double), int bitrate) {
    int h = 2 * int(std::lround(w * 8.0 / 9.0)); // nearest even dimension for 4:2:0
    NSError *error = nil;
    AVAssetWriter *writer = [[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&error];
    if (!writer) {
        NSLog(@"Cannot create writer for %@ (%@)", url.path, error);
        return 1;
    }
    NSDictionary *settings = @{
        AVVideoCodecKey:(w==1080?AVVideoCodecTypeH264:AVVideoCodecTypeHEVC), AVVideoWidthKey:@(w), AVVideoHeightKey:@(h),
        AVVideoCompressionPropertiesKey:@{
            AVVideoAverageBitRateKey:@(bitrate?bitrate:(w==1080?11000000:24000000)),
            AVVideoProfileLevelKey:(w==1080?AVVideoProfileLevelH264HighAutoLevel:@"HEVC_Main_AutoLevel"),
            AVVideoExpectedSourceFrameRateKey:@(fps),
            AVVideoAllowFrameReorderingKey:@NO,
            AVVideoMaxKeyFrameIntervalKey:@(2 * fps)
        },
        AVVideoColorPropertiesKey:@{
            AVVideoColorPrimariesKey:AVVideoColorPrimaries_ITU_R_709_2,
            AVVideoTransferFunctionKey:AVVideoTransferFunction_ITU_R_709_2,
            AVVideoYCbCrMatrixKey:AVVideoYCbCrMatrix_ITU_R_709_2
        }
    };
    AVAssetWriterInput *input = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];
    input.expectsMediaDataInRealTime = NO;
    input.mediaTimeScale = 60000;
    writer.movieTimeScale = 60000;
    NSDictionary *attrs = @{
        (NSString *)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
        (NSString *)kCVPixelBufferWidthKey:@(w), (NSString *)kCVPixelBufferHeightKey:@(h),
        (NSString *)kCVPixelBufferCGBitmapContextCompatibilityKey:@YES,
        (NSString *)kCVPixelBufferIOSurfacePropertiesKey:@{}
    };
    AVAssetWriterInputPixelBufferAdaptor *adaptor =
        [AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input
                                                                      sourcePixelBufferAttributes:attrs];
    if (![writer canAddInput:input]) {
        NSLog(@"Unsupported video input");
        return 1;
    }
    [writer addInput:input];
    if (![writer startWriting]) {
        NSLog(@"Cannot start writer (%@)", writer.error);
        return 1;
    }
    [writer startSessionAtSourceTime:kCMTimeZero];
    CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    for (int i = 0; i < n; ++i) @autoreleasepool {
        int waits = 0;
        while (!input.readyForMoreMediaData && writer.status == AVAssetWriterStatusWriting && ++waits < 30000)
            usleep(2000);
        CVPixelBufferRef frame = nullptr;
        // AVFoundation can swap its pool once the encoder starts accepting frames.
        CVPixelBufferPoolRef pool = adaptor.pixelBufferPool;
        CVReturn status = input.readyForMoreMediaData && pool
            ? CVPixelBufferPoolCreatePixelBuffer(nullptr, pool, &frame) : kCVReturnError;
        bool ok = status == kCVReturnSuccess && render(frame, rgb, i)
            && [adaptor appendPixelBuffer:frame withPresentationTime:CMTimeMake(i, fps)];
        if (frame) CVPixelBufferRelease(frame);
        if (!ok) {
            NSLog(@"Frame %d failed (CVReturn %d, writer status %ld, %@)", i, status, (long)writer.status, writer.error);
            if (writer.status == AVAssetWriterStatusWriting) [writer cancelWriting];
            CGColorSpaceRelease(rgb);
            return 1;
        }
        if(i%24==0||i+1==n)progress((i+1)/double(n));
    }
    CGColorSpaceRelease(rgb);
    [writer endSessionAtSourceTime:CMTimeMake(n, fps)];
    [input markAsFinished];
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{ dispatch_semaphore_signal(done); }];
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
    if (writer.status != AVAssetWriterStatusCompleted) {
        NSLog(@"Cannot finalize video (%@)", writer.error);
        return 1;
    }
    return 0;
}
