#pragma once
#import <Foundation/Foundation.h>

// Each export runs in a separate process. The selected language never changes mid-render.
namespace video {
inline bool english = false;
}

static inline NSString *tr(NSString *zh, NSString *en) {
    return video::english ? en : zh;
}

static inline NSString *monthName(int month) {
    static NSArray *months = @[@"Jan", @"Feb", @"Mar", @"Apr", @"May", @"Jun",
                               @"Jul", @"Aug", @"Sep", @"Oct", @"Nov", @"Dec"];
    return months[month - 1];
}

static inline NSString *fitnessDate(int month, int day) {
    if (video::english) return [NSString stringWithFormat:@"%@ %d", monthName(month), day];
    return [NSString stringWithFormat:@"%d 月 %d 日", month, day];
}

static inline NSArray<NSString *> *activityLabels() {
    if (video::english) return @[@"Strength Training", @"Walks & Runs",
                                 @"Stair Climbing", @"Cycling", @"Other Workouts"];
    return @[@"传统力量训练", @"爬坡", @"爬楼", @"骑行", @"其他训练"];
}

static inline NSString *workouts(int count) {
    return count == 1 ? @"workout" : @"workouts";
}
