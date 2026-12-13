// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// parked screen mirroring on the terminal page
#include "apps/android-auto-and-carplay/runtime/hmi-plugin/mirror.hpp"
#include "apps/android-auto-and-carplay/runtime/hmi-plugin/cds.hpp"
#include "apps/android-auto-and-carplay/runtime/hmi-plugin/ids.hpp"
#include "apps/android-auto-and-carplay/runtime/hmi-plugin/log.hpp"
#include "apps/android-auto-and-carplay/core/contract/mirror.h"
#include <string.h>

namespace hmi_plugin {
namespace {
struct Signal {
    const char* name;
    const char* value;
    long long at;
};
Signal signals[]={{"driving.gear","3",0},{"driving.speedActual","0",0},{"sensors.PDCStatus","2",0}};
unsigned request;
long long began,asked;
bool granted;
const char* reason;

bool matches(const char* text,const Signal& s)
{
    char compact[160],expected[64];
    unsigned n=0;
    for(;*text;++text)
        if(*text!=' '&&*text!='\r'&&*text!='\n'&&*text!='\t')compact[n++]=*text;
    compact[n]=0;
    snprintf(expected,sizeof(expected),"{\"%s\":%s",strchr(s.name,'.')+1,s.value);
    const size_t size=strlen(expected);
    if(strncmp(compact,expected,size))return false;
    const char* rest=compact+size;
    if(rest[0]=='.'&&rest[1]=='0'){
        ++rest;
        while(*rest=='0')++rest;
    }
    return !strcmp(rest,"}");
}

bool received(void* ref,const bmw::BasicString<unsigned short>& v)
{
    Signal* signal=static_cast<Signal*>(ref);
    mirrorValue((unsigned)(signal-signals),v);
    return true;
}

bool start(void*,const bmw::Parcel&)
{
    mirrorStop();
    if(access(MIRROR_KEY,R_OK))return true;
    if(access(MIRROR_BOARD,F_OK)){
        reason="Use full screen and connect the wireless Pi";
        return true;
    }
    unlink(MIRROR_STOP);
    unlink(MIRROR_PIN);
    began=now_ms();
    request=(unsigned)began|1u;
    asked=0;
    granted=false;
    for(int i=0;i<3;++i)signals[i].at=0;
    touch(MIRROR_INTENT);
    return true;
}

void cancel(const char* message)
{
    mirrorStop();
    reason=message;
}
}
void mirrorSetup(Entry* e)
{
    mirrorStop();
    if(access(MIRROR_KEY,R_OK))return;
    bmw::ActionDelegate action={e,&start};
    e->app->addHandler(1122,action);
}
void mirrorPage(Entry* e)
{
    if(access(MIRROR_KEY,R_OK))return;
    e->app->updateModel(1121,"AirPlay Screen Cloning");
    static bmw::Parcel* yes=new bmw::Parcel(true);
    e->app->setProperty(1124,kPropVisible,*yes);
}
void mirrorValue(unsigned i,const bmw::BasicString<unsigned short>& v)
{
    if(!request||i>=3)return;
    char text[160];
    cdsText(v,text,sizeof(text));
    if(matches(text,signals[i]))signals[i].at=now_ms();
    else cancel("AirPlay requires Park, 0 km/h and PDC off");
}

void mirrorStop()
{
    request=0;
    reason=0;
    unlink(MIRROR_LEASE);
    unlink(MIRROR_INTENT);
}

void mirrorTick(Entry* e)
{
    if(!request)return;
    const long long now=now_ms();
    if(!e->holdFocused()||!e->holdVisible()||g_pdcActive||!access(kHidden,F_OK)||!access(kLeave,F_OK)){
        if(granted||now-began>1500)mirrorStop();
        return;
    }
    if(!access(MIRROR_STOP,F_OK))return cancel("AirPlay stopped. Check the wireless Pi");
    if(access(MIRROR_HW,F_OK)||!access(MIRROR_FAILED,F_OK)||!access(MIRROR_REBOOT,F_OK))
        return cancel("AirPlay needs the hardware decoder");
    if(now-asked>=300){
        asked=now;
        for(int i=0;i<3&&request;++i){
            bmw::BasicString<char> name(signals[i].name);
            bmw::CdsDelegate cb={&signals[i],&received};
            e->app->cdsGetPropertyAsync(name,cb);
        }
    }
    if(!request)return;
    for(int i=0;i<3;++i){
        if(signals[i].at>=began&&now-signals[i].at<=850)continue;
        if(granted||now-began>2500)cancel("AirPlay stopped. Vehicle data unavailable");
        return;
    }
    if(access(MIRROR_PIN,F_OK)&&now-began>45000)return cancel("AirPlay: connect the Raspberry Pi");
    if(!granted&&now-began>3500)return cancel("AirPlay timed out");
    FILE* f=fopen(MIRROR_LEASE ".new","w");
    if(!f)return mirrorStop();
    int written=fprintf(f,"%u %lld\n",request,now);
    if(fclose(f)||written<0||rename(MIRROR_LEASE ".new",MIRROR_LEASE))return mirrorStop();
    granted=true;
}

bool mirrorStatus(char* line,size_t capacity)
{
    if(reason){snprintf(line,capacity,"%s",reason);return true;}
    if(!request)return false;
    unsigned id=0,pin=0;
    FILE* f=fopen(MIRROR_PIN,"r");
    if(f){if(fscanf(f,"%u %u",&id,&pin)!=2)id=0;fclose(f);}
    if(id==request)snprintf(line,capacity,"iPhone: BMW Mirror  Code %06u",pin);
    else snprintf(line,capacity,"AirPlay: waiting for the wireless Raspberry Pi");
    return true;
}
}
