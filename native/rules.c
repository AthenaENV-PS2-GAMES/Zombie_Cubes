#include "rules.h"
#include <stddef.h>
int zc_wave_rules(int round,ZCDifficulty difficulty,ZCWaveRules *out)
{
    if (!out || round<1 || difficulty<ZC_EASY || difficulty>ZC_HARD) return 0;
    float multiplier;
    int count;
    if (round==1) {
        const float initial[]={.1f,.15f,.2f};
        multiplier=initial[difficulty];
        count=(int)(24.f*multiplier)+2+(int)difficulty;
    } else {
        if (round==2) multiplier=.3f;
        else if (round==3) multiplier=.4f;
        else if (round==4) multiplier=.6f;
        else {
            const float increase[]={.08f,.12f,.2f};
            multiplier=increase[difficulty]*round;
        }
        count=(int)(24.f*multiplier)+3;
    }
    int added_hp=0;
    for (int i=1;i<=round;i++) {
        if (i>10) added_hp=(int)(added_hp*1.1f);
        else added_hp++;
    }
    const int time_step[]={12,8,4},time_base[]={70,40,30};
    float interval=(float)(round*time_step[difficulty]+time_base[difficulty])/count;
    if (interval>9.f) interval=9.f;
    *out=(ZCWaveRules){count,added_hp+5,interval};
    return 1;
}
float zc_enemy_initial_hp(int type,int base_hp)
{
    if (type==1) return .01f;
    if (type==4) return base_hp*.25f;
    if (type==5) return base_hp*2.f;
    if (type==6) return base_hp*.5f;
    return (float)base_hp;
}
float zc_enemy_speed(int type,float hp,float maximum,int round,int boss,
                     int random_five,float oil)
{
    if (maximum<=0) return 0;
    float percent=hp/maximum*100.f;
    int stage=percent>=80?0:percent>=60?1:percent>=30?2:3;
    const float ordinary[]={1.f,.75f,.5f,.25f};
    const float metal[]={.4f,.3f,.2f,.1f};
    const float fast[]={1.75f,1.5f,1.25f,1.f};
    const float golden[]={.6f,.4f,.2f,.1f};
    float speed=ordinary[stage]-oil;
    if (type==4) speed=1.f-random_five/10.f-oil;
    if (type==5) speed=metal[stage]-oil;
    if (type==6) speed=fast[stage]-oil;
    if (type==7) speed=golden[stage]-oil;
    if (!boss) {
        if (round==1) speed*=.6f;
        else if (round==2) speed*=.7f;
        else if (round==3) speed*=.8f;
    }
    return speed<=0?.05f:speed;
}
int zc_spawn_type(int round,int roll100,int roll7)
{
    return roll100>=85 || round%5==0 ? roll7 : 0;
}
