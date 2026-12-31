#include "core.h"
int main(int argc,char**argv){@autoreleasepool{
    if(argc>=3 && !strcmp(argv[argc-2],"--lang")){
        const char *language=argv[argc-1];
        if(strcmp(language,"zh") && strcmp(language,"en")){
            fprintf(stderr,"--lang expects zh or en\n");
            return 2;
        }
        video::english=!strcmp(language,"en");
        argc-=2;
    }
    if(argc<4 || argc>6 || ![@[@"check",@"preview",@"render",@"full"] containsObject:@(argv[3])]){
        fprintf(stderr,"Usage: Render ZIP OUTPUT_DIR check|preview|render|full [AUDIO_OR_EMPTY [YEAR]] [--lang zh|en]\n");
        return 2;
    }
    NSString *error=nil,*result=nil;
    NSString* selected=argc>4&&strlen(argv[4])?@(argv[4]):nil;
    int year=argc>5?atoi(argv[5]):0;
    if(argc>5 && (strlen(argv[5])!=4 || year<1900 || year>2200)){
        fprintf(stderr,"Invalid year\n");return 2;
    }
    bool ok=produce(@(argv[1]),selected,@(argv[2]),year,@(argv[3]),^(NSString* message,double p){
        printf("%.4f\t%s\n",p,message.UTF8String);fflush(stdout);
    },&result,&error);
    if(!ok){fprintf(stderr,"%s\n",error.UTF8String);return 1;}
    printf("OK\t%s\n",result.UTF8String);return 0;
}}
