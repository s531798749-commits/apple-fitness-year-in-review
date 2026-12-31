#pragma once
#include <array>
#include <vector>
#include <string>
namespace report {
struct Point {double d,v;};
struct Trend {
    int count=0,sm=0,sd=0,em=0,ed=0;
    double initial=0,final=0,delta=0;
    std::vector<Point> pts;
    int size=0;
};
inline int year=0,endMonth=12,endDay=31,peakMonth=1,peakDay=1,peakStart=0,peakKcal=0;
inline int moveKcal=0,totalDays=0,sessions=0,runMinutes=0,footKm=0,stepTotal=0;
inline double marathonCount=0;
inline Trend weight,fat;
inline bool textless=false;
inline bool hasBody=false,haveEnergy=false,haveSteps=false,haveDistance=false;
inline std::array<int,12> lengths={};
inline std::array<double,12> steps={},monthEnergy={};
inline std::vector<int> counts,minutes,days;
inline std::vector<double> energy;
inline int missing=0,excluded=0,ignored=0;
}
bool readZIP(NSString *path,int requestedYear,NSString **error);
NSString *overview();
