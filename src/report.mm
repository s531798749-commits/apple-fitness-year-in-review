#import <Foundation/Foundation.h>
#include "language.h"
#include <expat.h>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstring>
#include <map>
#include <cstdio>
#include <string>
#include <vector>
#include "report.h"
using namespace std;
namespace {
struct Window {int start,stop;double value;};
using Samples=vector<pair<int,double>>;
using Sources=map<string,vector<Window>>;
struct Data {
    int requested,exportYear=0,exportM=0,exportD=0;
    bool root=false;
    string error;
    array<int,13> starts={};
    array<bool,366> has={};
    array<double,366> summary={};
    array<bool,366> hasFallback={};
    array<vector<Window>,5> training;
    Sources stride,dist,kcal;
    Samples mass,percentage;
    void calendar(){
        int y=report::year;bool leap=(y%4==0&&y%100!=0)||y%400==0;
        int m[]={31,leap?29:28,31,30,31,30,31,31,30,31,30,31};
        for(int i=0;i<12;i++)starts[i+1]=starts[i]+m[i];
    }
    int month(int day) const{return int(upper_bound(starts.begin(),starts.end(),day)-starts.begin())-1;}
    static int pairAt(const char* a){return (a[0]-'0')*10+(a[1]-'0');}
    int seconds(const char* text,bool next=false) const{
        if(!text||strlen(text)<10)return -1;
        int year=atoi(text);
        if(year!=report::year)return next&&year==report::year+1?starts[12]*86400:-1;
        int m=pairAt(text+5),d=pairAt(text+8);
        if(m<1||m>12||d<1||d>starts[m]-starts[m-1])return -1;
        int time=(starts[m-1]+d-1)*86400;
        if(strlen(text)>=19){
            int h=pairAt(text+11),mi=pairAt(text+14),s=pairAt(text+17);
            if(h<0||h>=24||mi<0||mi>=60||s<0||s>=60)return -1;
            time+=h*3600+mi*60+s;
        }
        return time;
    }
    static const char* attr(const char** a,const char* key){
        for(;*a;a+=2)if(!strcmp(*a,key))return a[1];
        return "";
    }
    static double parse(const char* num){
        char *end;double x=strtod(num,&end);
        return end!=num&&!*end&&isfinite(x)&&x>=0&&x<1e8?x:-1;
    }
    static double energyUnit(const char* u){
        if(!strcmp(u,"kcal")||!*u)return 1;
        if(!strcmp(u,"kJ"))return 1/4.184;
        return !strcmp(u,"cal")?.001:0;
    }
    static void XMLCALL onStart(void *p,const char* tag,const char** a){
        ((Data*)p)->visit(tag,a);
    }
    void visit(const char* tag,const char** a){
        if(!error.empty())return;
        if(!strcmp(tag,"HealthData")){root=true;return;}
        if(!strcmp(tag,"ExportDate")){
            const char* text=attr(a,"value");
            if(!root||strlen(text)<10||exportYear){error=video::english?"Invalid Health export.":"导出文件格式不正确";return;}
            exportYear=atoi(text);exportM=pairAt(text+5);exportD=pairAt(text+8);
            report::year=requested?requested:exportYear;
            if(exportYear<report::year||report::year<1900||exportYear>2200){error=video::english?"The export does not cover the requested year.":"导出时间不在所选年度内";return;}
            calendar();
            if(exportYear==report::year&&seconds(text)<0)error=video::english?"Invalid export date.":"无效的导出日期";
            return;
        }
        if(!exportYear)return;
        if(!strcmp(tag,"ActivitySummary")){
            int t=seconds(attr(a,"dateComponents"));if(t<0)return;
            double x=parse(attr(a,"activeEnergyBurned")),unit=energyUnit(attr(a,"activeEnergyBurnedUnit"));
            if(x>=0&&unit>0){summary[t/86400]=x*unit;has[t/86400]=true;}
            return;
        }
        bool workout=!strcmp(tag,"Workout");
        if(!workout&&strcmp(tag,"Record"))return;
        const char* kind=attr(a,workout?"workoutActivityType":"type");
        constexpr auto prefix="HKQuantityTypeIdentifier";
        if(!workout&&strncmp(kind,prefix,strlen(prefix)))return;
        if(!workout)kind+=strlen(prefix);
        bool weight=!strcmp(kind,"BodyMass"),fat=!strcmp(kind,"BodyFatPercentage");
        bool steps=!strcmp(kind,"StepCount"),distance=!strcmp(kind,"DistanceWalkingRunning");
        bool active=!strcmp(kind,"ActiveEnergyBurned");
        if(!workout&&!weight&&!fat&&!steps&&!distance&&!active)return;
        int s=seconds(attr(a,"startDate"));if(s<0)return;
        int e=seconds(attr(a,"endDate"),true);
        if(workout){
            int group=4;
            if(!strcmp(kind,"HKWorkoutActivityTypeTraditionalStrengthTraining"))group=0;
            if(!strcmp(kind,"HKWorkoutActivityTypeWalking")||!strcmp(kind,"HKWorkoutActivityTypeRunning"))group=1;
            if(!strcmp(kind,"HKWorkoutActivityTypeStairs")||!strcmp(kind,"HKWorkoutActivityTypeStairClimbing"))group=2;
            if(!strcmp(kind,"HKWorkoutActivityTypeCycling"))group=3;
            if(group==4&&!INCLUDE_OTHER_WORKOUTS){report::excluded++;return;}
            if(s>e){report::ignored++;return;}
            double m=parse(attr(a,"duration"));auto unit=attr(a,"durationUnit");
            if(m<0)m=(e-s)/60.;
            else if(!strcmp(unit,"s"))m/=60;
            else if(!strcmp(unit,"h")||!strcmp(unit,"hr"))m*=60;
            else if(*unit&&strcmp(unit,"min"))m=(e-s)/60.;
            training[group].push_back({s,e,m});return;
        }
        double v=parse(attr(a,"value"));auto unit=attr(a,"unit");
        if(v<0){report::ignored++;return;}
        if(weight||fat){
            if(weight){
                if(!strcmp(unit,"lb")||!strcmp(unit,"lbs"))v*=.45359237;
                else if(!strcmp(unit,"g"))v*=.001;
                else if(!strcmp(unit,"st"))v*=6.35029318;
                else if(strcmp(unit,"kg"))v=0;
            }else{
                if(*unit&&strcmp(unit,"%")&&strcmp(unit,"1")&&strcmp(unit,"percent"))v=0;
                if(v<=1)v*=100;
                if(v>=100)v=0;
            }
            if(v>0&&v<1000)(weight?mass:percentage).push_back({s,v});
            else report::ignored++;
            return;
        }
        auto name=attr(a,"sourceName");
        string key;
        for(auto type:{"Watch","iPhone","Keep","Sigma"})if(strstr(name,type)){
            key=!strcmp(type,"Watch")?"0":!strcmp(type,"iPhone")?"1":!strcmp(type,"Keep")?"2":"3";break;
        }
        if(key.empty())key=string("4")+name;
        if(e<s){report::ignored++;return;}
        if(steps){
            if(strcmp(unit,"count")){report::ignored++;return;}
            stride[key].push_back({s,e,v});
        }else if(distance){
            if(!strcmp(unit,"m"))v*=.001;
            else if(!strcmp(unit,"mi"))v*=1.609344;
            else if(strcmp(unit,"km")){report::ignored++;return;}
            dist[key].push_back({s,e,v});
        }else if(double factor=energyUnit(unit)){
            hasFallback[s/86400]=true;
            kcal[key].push_back({s,e,v*factor});
        }else report::ignored++;
    }
    // Use only uncovered portions of intervals from lower priority devices.
    double aggregate(Sources& db,int n,array<double,12>* months=nullptr,vector<double>* days=nullptr){
        vector<pair<int,int>> cover;
        double sum=0;
        for(auto& items:db){
            for(const auto& r:items.second){
                int s=r.start,e=r.stop;if(s/86400>=n)continue;
                auto p=lower_bound(cover.begin(),cover.end(),make_pair(s,-1));
                if(p!=cover.begin())--p;
                int overlaps=0;
                double v=r.value;
                if(e==s){
                    for(;p!=cover.end()&&p->first<=s;++p)if(p->second>s)v=0;
                }else{
                    for(;p!=cover.end()&&p->first<e;++p)overlaps+=max(0,min(e,p->second)-max(s,p->first));
                    v*=1.-double(overlaps)/(e-s);
                }
                if(months)(*months)[month(s/86400)]+=v;
                if(days)(*days)[s/86400]+=v;
                sum+=v;
            }
            for(auto& r:items.second)if(r.stop>r.start)cover.emplace_back(r.start,r.stop);
            sort(cover.begin(),cover.end());
            size_t nCombined=0;
            for(auto it:cover){
                if(nCombined&&cover[nCombined-1].second>=it.first)cover[nCombined-1].second=max(cover[nCombined-1].second,it.second);
                else cover[nCombined++]=it;
            }
            cover.resize(nCombined);
        }
        return sum;
    }
    static double median(vector<double> a){
        sort(a.begin(),a.end());return (a[(a.size()-1)/2]+a[a.size()/2])*.5;
    }
    void trend(Samples& series,report::Trend &z,int n){
        sort(series.begin(),series.end());
        series.erase(lower_bound(series.begin(),series.end(),make_pair(n*86400,-1.)),series.end());
        if(series.empty())return;
        map<int,double> daily;
        for(auto& r:series)daily.emplace(r.first/86400,r.second);
        int a=daily.begin()->first,b=daily.rbegin()->first;
        z.count=(int)daily.size();
        z.sm=month(a)+1;z.sd=a-starts[z.sm-1]+1;
        z.em=month(b)+1;z.ed=b-starts[z.em-1]+1;
        z.final=round(series.back().second*10)/10.;
        z.initial=a==b?z.final:round(series.front().second*10)/10.;
        z.delta=round((z.final-z.initial)*10)/10.;
        z.pts.push_back({0,series.front().second});
        map<int,pair<vector<double>,vector<double>>> weeks;
        for(auto r:daily)if(r.first>a&&r.first<b){
            auto& w=weeks[(r.first-a)/7];w.first.push_back(r.first-a);w.second.push_back(r.second);
        }
        for(auto& w:weeks)z.pts.push_back({median(w.second.first),median(w.second.second)});
        if(b!=a)z.pts.push_back({double(b-a),series.back().second});
        z.size=(int)z.pts.size();
    }
    bool calculate(){
        using namespace report;
        if(!exportYear||!root){error=video::english?"Missing Apple Health export date.":"未找到 Apple 健康导出日期";return false;}
        if(exportYear==year){endMonth=exportM;endDay=exportD;}
        int n=starts[endMonth-1]+endDay;
        for(int i=0;i<12;i++)lengths[i]=max(0,min(n,starts[i+1])-starts[i]);
        vector<double> fallback(n);
        aggregate(kcal,n,nullptr,&fallback);
        energy.resize(n);days.assign(n,0);
        for(int i=0;i<n;i++){
            if(!has[i])missing++;
            energy[i]=has[i]?summary[i]:fallback[i];
            monthEnergy[month(i)]+=energy[i];
        }
        int peak=0;
        for(int i=0;i<n;i++){
            if(!has[i]&&!hasFallback[i])continue;
            if(!haveEnergy||energy[i]>energy[peak])peak=i;
            haveEnergy=true;
        }
        peakMonth=month(peak)+1;peakStart=starts[peakMonth-1];peakDay=peak-peakStart+1;
        peakKcal=lround(energy[peak]);moveKcal=lround(accumulate(energy.begin(),energy.end(),0.));
        int groups=training[4].empty()?4:5;
        double raw=0;
        vector<pair<double,int>> residual;
        for(int i=0;i<groups;i++){
            auto& rows=training[i];
            sort(rows.begin(),rows.end(),[](Window a,Window b){return tie(a.start,a.stop,a.value)<tie(b.start,b.stop,b.value);});
            vector<Window> merged;
            for(auto row:rows){
                if(row.start/86400>=n)continue;
                if(!merged.empty()&&row.start<merged.back().stop){
                    Window &u=merged.back();u.stop=max(u.stop,row.stop);u.value=(u.stop-u.start)/60.;
                }else merged.push_back(row);
            }
            double m=0;
            for(auto r:merged){days[r.start/86400]++;m+=r.value;}
            counts.push_back((int)merged.size());minutes.push_back(floor(m));raw+=m;
            residual.emplace_back(floor(m)-m,i);
            sessions+=counts.back();
        }
        sort(residual.begin(),residual.end());runMinutes=lround(raw);
        int diff=runMinutes-accumulate(minutes.begin(),minutes.end(),0);
        for(int k=0;k<diff;k++)minutes[residual[k].second]++;
        totalDays=(int)count_if(days.begin(),days.end(),[](int v){return v>0;});
        auto recorded=[n](const Sources &sources){
            for(const auto &group:sources)
                for(const auto &row:group.second)if(row.start/86400<n)return true;
            return false;
        };
        stepTotal=lround(aggregate(stride,n,&steps));haveSteps=recorded(stride);
        double km=aggregate(dist,n);footKm=lround(km);haveDistance=recorded(dist);
        marathonCount=round(km/42.195*10)*.1;
        trend(mass,weight,n);trend(percentage,fat,n);hasBody=weight.count||fat.count;
        if(!hasBody&&!sessions&&!haveEnergy&&!haveSteps&&!haveDistance){error=video::english?"No usable health records for this year.":"本年度没有可用的健康记录";return false;}
        return true;
    }
};
}
bool readZIP(NSString* path,int requestedYear,NSString **error){
    Data data{};data.requested=requestedYear;
    if(!path.isAbsolutePath)path=[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:path];
    // Select exactly one Health XML. Concatenating every XML breaks exports with sidecars.
    NSTask *index=[NSTask new];
    index.executableURL=[NSURL fileURLWithPath:@"/usr/bin/unzip"];
    index.arguments=@[@"-Z1",path];
    NSPipe *names=[NSPipe pipe];index.standardOutput=names;
    index.standardError=NSFileHandle.fileHandleWithNullDevice;
    NSError *reason=nil;
    if(![index launchAndReturnError:&reason]){*error=reason.localizedDescription;return false;}
    NSData *listing=[names.fileHandleForReading readDataToEndOfFile];
    [index waitUntilExit];
    NSString *entries=[[NSString alloc]initWithData:listing encoding:NSUTF8StringEncoding];
    NSMutableArray *candidates=[NSMutableArray array],*preferred=[NSMutableArray array];
    for(NSString *name in [entries componentsSeparatedByCharactersInSet:NSCharacterSet.newlineCharacterSet]){
        NSString *base=name.lastPathComponent.lowercaseString;
        if(![base hasSuffix:@".xml"] || [base isEqual:@"export_cda.xml"] || [name containsString:@"__MACOSX/"])continue;
        [candidates addObject:name];
        if([base isEqual:@"export.xml"] || [base isEqual:@"导出.xml"])[preferred addObject:name];
    }
    if(preferred.count)candidates=preferred;
    if(index.terminationStatus!=0 || (entries && candidates.count!=1)){
        *error=tr(@"请使用含一份健康主记录的原始 ZIP。",@"Choose an original ZIP with one Health XML file.");return false;
    }
    NSString *member=candidates.firstObject;
    if([member hasPrefix:@"-"] || [member rangeOfCharacterFromSet:[NSCharacterSet characterSetWithCharactersInString:@"*?[]"]].location!=NSNotFound)member=nil;
    NSTask* unzip=[NSTask new];unzip.executableURL=[NSURL fileURLWithPath:@"/usr/bin/unzip"];
    unzip.arguments=member?@[@"-p",@"-qq",path,member]:@[@"-p",@"-qq",path,@"*.xml",@"-x",@"*export_cda.xml",@"*__MACOSX/*"];
    NSPipe *pipe=[NSPipe pipe];unzip.standardOutput=pipe;
    unzip.standardError=NSFileHandle.fileHandleWithNullDevice;
    NSError *err=nil;
    if(![unzip launchAndReturnError:&err]){*error=err.localizedDescription;return false;}
    XML_Parser xml=XML_ParserCreate(nullptr);
    if(!xml){
        [pipe.fileHandleForReading closeFile];
        if(unzip.running)[unzip terminate];
        [unzip waitUntilExit];
        *error=tr(@"无法初始化 XML 读取器", @"Cannot initialize the XML parser.");return false;
    }
    XML_SetUserData(xml,&data);
    XML_SetStartElementHandler(xml,Data::onStart);
    XML_SetParamEntityParsing(xml,XML_PARAM_ENTITY_PARSING_NEVER);
    XML_SetEntityDeclHandler(xml,[](void* d,const char*,int,const char*,int,const char*,const char*,const char*,const char*){
        ((Data*)d)->error=video::english?"Custom XML entities are not supported.":"不支持自定义 XML 实体";
    });
    while(true)@autoreleasepool{
        NSData *buf=[pipe.fileHandleForReading readDataOfLength:1024*1024];
        if(XML_Parse(xml,(const char*)buf.bytes,(int)buf.length,buf.length?0:1)==XML_STATUS_ERROR||!data.error.empty()){
            if(data.error.empty())data.error=video::english?"Select the original ZIP from Apple Health.":"请使用苹果健康直接导出的 ZIP 原文件";
            [pipe.fileHandleForReading closeFile];if(unzip.running)[unzip terminate];break;
        }
        if(!buf.length)break;
    }
    [unzip waitUntilExit];XML_ParserFree(xml);
    if(unzip.terminationStatus!=0&&unzip.terminationStatus!=1&&data.error.empty())data.error=video::english?"Cannot read the exported ZIP.":"无法解压健康导出文件";
    if(!data.error.empty()||!data.calculate()){
        *error=[NSString stringWithUTF8String:data.error.c_str()];return false;
    }
    return true;
}
NSString *overview(){
    using namespace report;
    if(video::english){
        NSMutableString *out=[NSMutableString stringWithFormat:@"Apple Fitness Year in Review · %d\nJan 1 — %@\n",year,fitnessDate(endMonth,endDay)];
        for(int i=0;i<2;i++){
            auto &t=i?fat:weight;
            NSString *name=i?@"Body fat":@"Weight";
            NSString *unit=i?@"%":@" kg";
            if(!t.count){[out appendFormat:@"%@ · No records\n",name];continue;}
            [out appendFormat:@"%@ · Days recorded: %d\n",name,t.count];
            if(t.count>1)[out appendFormat:@"%@  %.1f%@    ",fitnessDate(t.sm,t.sd),t.initial,unit];
            [out appendFormat:@"%@  %.1f%@\n",fitnessDate(t.em,t.ed),t.final,unit];
            if(t.count>1)[out appendFormat:@"Change %+.1f %@\n",t.delta,i?@"percentage points":@"kg"];
        }
        if(haveEnergy)[out appendFormat:@"Active calories · %d kcal · Peak on %@, %d kcal\n",moveKcal,fitnessDate(peakMonth,peakDay),peakKcal];
        [out appendFormat:@"Workouts: %d · %d hr %d min · Active days: %d\n",sessions,runMinutes/60,runMinutes%60,totalDays];
        for(int i=0;i<counts.size();i++)[out appendFormat:@"%@ · %d× · %d hr %d min\n",activityLabels()[i],counts[i],minutes[i]/60,minutes[i]%60];
        if(haveSteps)[out appendFormat:@"Estimated steps: %d\n",stepTotal];
        if(haveDistance)[out appendFormat:@"Walking and running: ~%d km · Marathon equivalents: %.1f\n",footKm,marathonCount];
        if(missing)[out appendFormat:@"Days without activity summaries: %d. Only available active energy samples counted.\n",missing];
        if(excluded)[out appendFormat:@"Workouts outside the four groups: %d (excluded)\n",excluded];
        if(ignored)[out appendFormat:@"Skipped records: %d\n",ignored];
        return out;
    }
    NSMutableString* text=[NSMutableString stringWithFormat:@"苹果健身年度报告 · V12\n%d.01.01 — %d.%02d.%02d\n",year,year,endMonth,endDay];
    for(int i=0;i<2;i++){
        auto &z=i?fat:weight;
        NSString *name=i?@"体脂率":@"体重",*unit=i?@"%":@" 公斤";
        if(!z.count){[text appendFormat:@"%@无记录\n",name];continue;}
        [text appendFormat:@"%@   %d 天有测量记录\n",name,z.count];
        if(z.count>1)[text appendFormat:@"%02d.%02d  %.1f%@    ",z.sm,z.sd,z.initial,unit];
        [text appendFormat:@"%02d.%02d  %.1f%@\n",z.em,z.ed,z.final,unit];
        if(z.count>1)[text appendFormat:@"变化 %+.1f %@\n",z.delta,i?@"个百分点":@"公斤"];
    }
    if(haveEnergy)[text appendFormat:@"活动 %d 千卡，最高日 %d 月 %d 日，%d 千卡\n",moveKcal,peakMonth,peakDay,peakKcal];
    [text appendFormat:@"合计 %d 次，%d 小时 %d 分钟，%d 天\n",sessions,runMinutes/60,runMinutes%60,totalDays];
    NSArray *labels=@[@"传统力量训练",@"爬坡",@"爬楼",@"骑行",@"其他训练"];
    for(int i=0;i<counts.size();i++)[text appendFormat:@"%@  %d 次，%d 小时 %d 分钟\n",labels[i],counts[i],minutes[i]/60,minutes[i]%60];
    if(haveSteps)[text appendFormat:@"估算步数 %d 步\n",stepTotal];
    if(haveDistance)[text appendFormat:@"约 %d 公里，折合 %.1f 个全马\n",footKm,marathonCount];
    if(missing)[text appendFormat:@"%d 天缺少活动摘要，按可用活动能量记录补充。\n",missing];
    if(excluded)[text appendFormat:@"按四类训练口径排除 %d 条组外训练记录。\n",excluded];
    if(ignored)[text appendFormat:@"有 %d 条不符合统计条件的记录未计入。\n",ignored];
    return text;
}
