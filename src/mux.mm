#import <AVFoundation/AVFoundation.h>
#include "language.h"
#include <vector>
#include <cassert>
#include <cmath>
#include <cstdio>
static AVURLAsset* asset(NSString* s){return [AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:s] options:@{AVURLAssetPreferPreciseDurationAndTimingKey:@YES}];}
static AVAssetTrack* track(AVAsset* asset,AVMediaType type){return [asset tracksWithMediaType:type].firstObject;}
static std::vector<unsigned char> payload(AVAsset* src, AVMediaType typ,int &n){
    NSError* error=nil;
    AVAssetReader* reader=[[AVAssetReader alloc]initWithAsset:src error:&error];
    AVAssetReaderTrackOutput* out=[AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:track(src,typ) outputSettings:nil];
    [reader addOutput:out];assert([reader startReading]);
    std::vector<unsigned char> bytes;
    n=0;
    while(auto sample=[out copyNextSampleBuffer]){
        if(CMSampleBufferGetNumSamples(sample)>0){
            if(typ==AVMediaTypeVideo)assert(fabs(CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(sample))-n/60.)<.0001);
            ++n;
            auto buf=CMSampleBufferGetDataBuffer(sample);
            size_t length=CMBlockBufferGetDataLength(buf),start=bytes.size();
            bytes.resize(start+length);
            assert(CMBlockBufferCopyDataBytes(buf,0,length,bytes.data()+start)==noErr);
        }
        CFRelease(sample);
    }
    assert(reader.status==AVAssetReaderStatusCompleted);
    return bytes;
}
static bool finish(AVAssetExportSession* session,NSString **error){
    if(!session){*error=tr(@"当前系统无法创建导出任务", @"Cannot create export session.");return false;}
    dispatch_semaphore_t done=dispatch_semaphore_create(0);
    [session exportAsynchronouslyWithCompletionHandler:^{dispatch_semaphore_signal(done);}];
    dispatch_semaphore_wait(done,DISPATCH_TIME_FOREVER);
    if(session.status!=AVAssetExportSessionStatusCompleted){
        *error=session.error.localizedDescription?:tr(@"导出失败", @"Export failed.");return false;
    }
    return true;
}
// Use only the chosen local file. Truncate long sources and fade the end of the usable clip.
bool prepareMusic(NSString *input,NSString *output,NSString **error){
    AVAsset *src=asset(input);
    AVAssetTrack *song=track(src,AVMediaTypeAudio);
    if(!song||src.hasProtectedContent){*error=tr(@"这个文件没有可读取的音轨，请换一份本地音频或视频。", @"Select a local file with a readable audio track.");return false;}
    double length=fmin(39.2,CMTimeGetSeconds(song.timeRange.duration));
    if(length<=0||!std::isfinite(length)){*error=tr(@"音频时长无效", @"Invalid audio duration.");return false;}
    CMTimeRange span=CMTimeRangeMake(song.timeRange.start,CMTimeMakeWithSeconds(length,60000));
    AVMutableComposition *comp=[AVMutableComposition composition];
    auto layer=[comp addMutableTrackWithMediaType:AVMediaTypeAudio preferredTrackID:kCMPersistentTrackID_Invalid];
    NSError *err=nil;
    if(![layer insertTimeRange:span ofTrack:song atTime:kCMTimeZero error:&err]){*error=err.localizedDescription;return false;}
    AVMutableAudioMixInputParameters* param=[AVMutableAudioMixInputParameters audioMixInputParametersWithTrack:layer];
    double fade=fmin(4.,length*.5);
    [param setVolume:1 atTime:kCMTimeZero];
    for(int j=0;j<64;j++){
        double a=j/64.,b=(j+1)/64.;
        CMTime x=CMTimeMakeWithSeconds(length-fade*(1-a),60000),y=CMTimeMakeWithSeconds(length-fade*(1-b),60000);
        [param setVolumeRampFromStartVolume:.5+.5*cos(M_PI*a) toEndVolume:.5+.5*cos(M_PI*b) timeRange:CMTimeRangeFromTimeToTime(x,y)];
    }
    AVMutableAudioMix *mix=[AVMutableAudioMix audioMix];mix.inputParameters=@[param];
    AVAssetExportSession *exp=[[AVAssetExportSession alloc]initWithAsset:comp presetName:AVAssetExportPresetAppleM4A];
    exp.outputURL=[NSURL fileURLWithPath:output];exp.outputFileType=AVFileTypeAppleM4A;exp.audioMix=mix;
    return finish(exp,error);
}
bool combine(NSString* raw,NSString* song,NSString* result,NSString **error){
    AVAsset *v=asset(raw),*a=song?asset(song):nil;
    if(!track(v,AVMediaTypeVideo)||(a&&!track(a,AVMediaTypeAudio))){*error=tr(@"缺少视频或音乐轨道", @"Missing video or audio track.");return false;}
    if(song){
        AVMutableComposition* composition=[AVMutableComposition composition];
        for(AVAssetTrack *src in @[track(v,AVMediaTypeVideo),track(a,AVMediaTypeAudio)]){
            AVMutableCompositionTrack *dst=[composition addMutableTrackWithMediaType:src.mediaType preferredTrackID:kCMPersistentTrackID_Invalid];
            NSError *err=nil;
            CMTime duration=CMTimeMake(2352,60);
            duration=CMTimeMinimum(duration,src.timeRange.duration);
            if(![dst insertTimeRange:CMTimeRangeMake(kCMTimeZero,duration) ofTrack:src atTime:kCMTimeZero error:&err]){*error=err.localizedDescription;return false;}
        }
        AVAssetExportSession *exp=[[AVAssetExportSession alloc]initWithAsset:composition presetName:AVAssetExportPresetPassthrough];
        exp.outputURL=[NSURL fileURLWithPath:result];exp.outputFileType=AVFileTypeMPEG4;
        exp.shouldOptimizeForNetworkUse=YES;
        if(!finish(exp,error))return false;
    }else{
        NSError *err=nil;
        if(![NSFileManager.defaultManager copyItemAtPath:raw toPath:result error:&err]){*error=err.localizedDescription;return false;}
    }
    AVAsset *final=asset(result);
    if(fabs(CMTimeGetSeconds(final.duration)-39.2)>.002||final.tracks.count!=(song?2:1)){*error=tr(@"成片时长或轨道核对失败", @"Unexpected duration or track count.");return false;}
    int n=0,m=0;
    auto video=payload(final,AVMediaTypeVideo,n);
    if(n!=2352 || video!=payload(v,AVMediaTypeVideo,m)){*error=tr(@"视频帧完整性核对失败", @"Video frame check failed.");return false;}
    if(song){
        auto audio=payload(final,AVMediaTypeAudio,n);
        if(n<1||audio.empty()){*error=tr(@"音轨核对失败", @"Audio track check failed.");return false;}

    }
    return true;
}
