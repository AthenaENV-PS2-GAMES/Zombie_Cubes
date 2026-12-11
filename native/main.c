#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libpad.h>
#include <athena.h>
#include <athena/color.h>
#include <athena/draw.h>
#include <athena/gamepad.h>
#include <athena/graphics/view.h>
#include <athena/image.h>
#include <athena/loop.h>
#include <athena/screen.h>
#include <athena/sound.h>
#include "game.h"
#include "save.h"
#include "world.h"
#include "damage_numbers.h"
#include "player_visual.h"
#include "game_over.h"
#include "reload_hud.h"
#include "shot_effects.h"
#include "key_minigame.h"
#include "lock_minigame.h"
#include "bookshelf_minigame.h"
#include "profile.h"
#include "cutscene.h"
#include "map_runtime.h"
#include "font.h"
#include <unistd.h>
static void zc_view_reset(void){
    AthenaAffine2D m;athena_affine_identity(&m);
    athena_view_set(&m);
}
#define VIEW_W 640.0f
#define VIEW_H 448.0f
#define SCALE_X (640.0f/600.0f)
#define SCALE_Y (448.0f/360.0f)
#define SCALE SCALE_X
#define TOP 0.0f
static AthenaImage *pages[1],*entities,*font;
static float camera_x,camera_y;
static float vp_x=0.f,vp_y=0.f,vp_w=640.f,vp_h=448.f,vp_sx=SCALE_X,vp_sy=SCALE_Y;
static uint32_t opened_doors;
static AthenaImage *key_background,*minigame_atlas,*minigame_overlay,*lock_opened_background;
static AthenaImage *enemy_atlas,*death_atlas,*explosion_atlas,*slime_atlas,*house_atlas,*power_atlas,*warning_atlas,*player_pistol,*player_hands,*shot_impact;
static AthenaImage *game_over_pages[3],*game_over_overlay;
static AthenaImage *barrel_image,*trap_created;
static AthenaImage *material_boxes,*material_icons;
static AthenaImage *floor_trap_atlas;
static AthenaImage *mine_atlas;
static AthenaImage *generator_image,*upgrade_machine,*upgrade_text;
static AthenaImage *weapons_atlas,*player_biggun,*machines_atlas,*bookshelf_bg,*menu_logo,*menu_bg,*player_skins,*campaign_atlas;
static AthenaImage *ui_buttons,*ui_overlay_img,*ui_map_icons,*ui_crafting_text;
static AthenaImage *ui_slider_bg,*ui_slider_knob,*ui_new_record,*ui_achievements,*ui_box_arrows,*ui_cutscene,*ui_light_halo;
static AthenaImage *ui_level_bar,*ui_boosters;
static AthenaRenderTarget *lightmap_rt;
static AthenaImage *lightmap_img;
static AthenaImage *ui_menu_bgs[4];
static float ui_bg_scroll,ui_anim_time;
static int ach_toast_id=-1;
static float ach_toast_timer=0.f;
static int bookshelf_moved_render,bob_tile_hidden;
static Color white;
static float text_width(const char *s,float size){
    float k=size/36.f,w=0;
    for(;*s;s++){unsigned ch=(unsigned char)*s;if(ch<32||ch>126)ch='?';w+=glyphs[ch-32][6]*k;}
    return w;
}
static void text_color(float x,float y,const char *s,float size,Color c){
    float k=size/36.f;
    prim_tex_sprite batch[128];
    int n=0;
    for(;*s;s++){
        unsigned ch=(unsigned char)*s;if(ch<32||ch>126)ch='?';const short *g=glyphs[ch-32];
        if(g[2]>0&&g[3]>0){
            batch[n++]=(prim_tex_sprite){x+g[4]*k,y+g[5]*k,(float)g[0],(float)g[1],g[2]*k,g[3]*k,(float)(g[0]+g[2]),(float)(g[1]+g[3]),c};
            if(n==128){athena_image_draw_list(font,0.f,0.f,batch,n);n=0;}
        }
        x+=g[6]*k;
    }
    if(n>0)athena_image_draw_list(font,0.f,0.f,batch,n);
}
static void text(float x,float y,const char *s,float size){text_color(x,y,s,size,white);}
static void text_center(float cx,float y,const char *s,float size,Color c){
    text_color(cx-text_width(s,size)*.5f,y,s,size,c);
}
static void ui_nine_patch(float x,float y,float w,float h,int sx,int sy,float scale,Color c){
    if(!ui_buttons){draw_sprite(x,y,w,h,athena_color_new(30,30,35,110));return;}
    athena_image_draw_nine_patch(ui_buttons,x,y,w,h,(float)sx,(float)sy,(float)(sx+16),(float)(sy+16),3.f,3.f,3.f,3.f,scale,true,c);
}
static void ui_button(float x,float y,float w,float h,const char *label,float fsize,int selected){
    ui_nine_patch(x,y,w,h,selected?87:37,selected?19:3,2.f,white);
    if(label&&*label){
        Color tc=selected?athena_color_new(255,235,120,128):white;
        text_center(x+w*.5f,y+(h-fsize)*.5f-1.f,label,fsize,tc);
    }
}
static void ui_card(float x,float y,float w,float h,int selected){
    ui_nine_patch(x,y,w,h,selected?87:105,19,2.f,white);
}
static void ui_slot(float x,float y,float w,float h,int selected){
    ui_nine_patch(x,y,w,h,selected?69:105,selected?19:37,2.f,white);
}
static void ui_draw_overlay(void){
    if(ui_overlay_img)athena_image_draw(ui_overlay_img,-6,-12,652,472,0,0,512,256,0,white);
    else draw_sprite(0,0,640,448,athena_color_new(0,0,0,96));
}
static void ui_draw_scrolling_bg(float dt){
    ui_bg_scroll+=48.f*dt;
    if(ui_bg_scroll>=2560.f)ui_bg_scroll-=2560.f;
    int idx=((int)(ui_bg_scroll/640.f))&3;
    float off=fmodf(ui_bg_scroll,640.f);
    Color dim=athena_color_new(112,112,112,128);
    if(ui_menu_bgs[idx])athena_image_draw(ui_menu_bgs[idx],-off,0,640,448,0,0,512,256,0,dim);
    if(ui_menu_bgs[(idx+1)&3])athena_image_draw(ui_menu_bgs[(idx+1)&3],640.f-off,0,640,448,0,0,512,256,0,dim);
}
static void ui_draw_slider(float x,float y,float w,float h,int value,int selected){
    if(value<0)value=0;
    if(value>100)value=100;
    Color bc=selected?athena_color_new(255,255,255,128):athena_color_new(180,180,180,128);
    if(ui_slider_bg)athena_image_draw(ui_slider_bg,x,y,w,h,0,0,256,64,0,bc);
    float kw=h*(22.f/64.f);
    float kx=x+(w-kw)*(value/100.f);
    if(ui_slider_knob)athena_image_draw(ui_slider_knob,kx,y-2.f,kw,h+4.f,0,0,22,64,0,selected?athena_color_new(255,235,120,128):white);
}
static void ui_prompt_pill_at(const char *s,float cx,float py,float fsize){
    float tw=text_width(s,fsize),pw=tw+28.f;
    if(pw<120.f)pw=120.f;
    float px=cx-pw*.5f;
    if(px<4.f)px=4.f;
    if(px+pw>636.f)px=636.f-pw;
    ui_slot(px,py,pw,fsize+14.f,1);
    text_center(px+pw*.5f,py+6.f,s,fsize,athena_color_new(255,235,120,128));
}
static void ui_prompt_pill(const char *s){
    ui_prompt_pill_at(s,320.f,402.f,16.f);
}
static const char *build_player_prompt(const ZCWorld *w,const ZCGame *p1,const ZCGame *gp,
    const ZCGame *extra,int num_players,char *pbuf,size_t psz){
    if(!w||!p1||!gp||gp->hp<=0)return NULL;
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    /* Revive nearby downed partner */
    if(num_players>1){
        if(gp!=p1&&p1->hp<=0&&fabsf(gp->x-p1->x)<48.f&&fabsf(gp->y-p1->y)<48.f)return "X: Revive P1";
        for(int i=0;i<num_players-1&&i<3;i++){
            const ZCGame *o=&extra[i];
            if(o!=gp&&o->hp<=0&&fabsf(gp->x-o->x)<48.f&&fabsf(gp->y-o->y)<48.f){
                snprintf(pbuf,psz,"X: Revive P%d",i+2);return pbuf;
            }
        }
    }
    if(def->has_generator&&!w->upgrades.power&&zc_world_generator_in_range(gp))
        return w->crafting.materials[3]>0?"X: Start Generator":"Need Gas";
    if(w->map_id==ZC_MAP_LAB&&!w->upgrades.power&&gp->x<2346.f&&gp->x+32.f>2294.f&&gp->y<714.f&&gp->y+32.f>662.f){
        if(w->campaign.fuses_held>=3)return "X: Restore Power";
        snprintf(pbuf,psz,"Need 3 Fuses (%d/3)",w->campaign.fuses_held);return pbuf;
    }
    if(zc_world_upgrade_in_range(gp))return w->upgrades.power?"X: Up-A-Grade":"Needs Power";
    if(w->map_id==ZC_MAP_HOUSE&&w->upgrades.power&&!p1->bookshelf_moved&&gp->x<1366.f&&gp->x+32.f>1302.f&&gp->y<1462.f&&gp->y+32.f>1398.f)
        return "X: Inspect Bookshelf";
    if(gp->power.armor<2&&gp->x<def->suit_up.x+64.f&&gp->x+32.f>def->suit_up.x-32.f&&gp->y<def->suit_up.y+56.f&&gp->y+32.f>def->suit_up.y-8.f)
        return "X: Armor (2500 pts)";
    if(!(gp->boosters&1)&&gp->x<def->power_booster.x+48.f&&gp->x+32.f>def->power_booster.x-16.f&&gp->y<def->power_booster.y+56.f&&gp->y+32.f>def->power_booster.y-8.f)
        return "X: PowerUp Booster (5000)";
    if(!(gp->boosters&2)&&gp->x<def->trap_booster.x+48.f&&gp->x+32.f>def->trap_booster.x-16.f&&gp->y<def->trap_booster.y+56.f&&gp->y+32.f>def->trap_booster.y-8.f)
        return "X: Trap Booster (5000)";
    if(!(gp->boosters&4)&&gp->x<def->ammo_booster.x+48.f&&gp->x+32.f>def->ammo_booster.x-16.f&&gp->y<def->ammo_booster.y+56.f&&gp->y+32.f>def->ammo_booster.y-8.f)
        return "X: Ammo Booster (5000)";
    /* Doors: House vs Campaign maps */
    if(w->map_id==ZC_MAP_HOUSE){
        if(gp->floor==1){
            for(int id=1;id<=9;id++){
                if(p1->objects.open_doors&(1u<<(id-1)))continue;
                const ZCHouseDoor *d=&zc_house_doors[id-1];
                if(gp->x<d->x+44&&gp->x+32>d->x-12&&gp->y<d->y+44&&gp->y+32>d->y-12){
                    if(d->key)return (p1->objects.keys&d->key)?"X: Unlock Door":"Need Key";
                    if(d->lock)return "X: Enter Padlock Code";
                    snprintf(pbuf,psz,"X: Open Door (%d Points)",d->cost);return pbuf;
                }
            }
        }
    }else{
        for(int i=0;i<def->door_count;i++){
            if(w->campaign.open_doors&(1u<<i))continue;
            const ZCMapDoor *d=&def->doors[i];
            if(gp->x<d->x+44.f&&gp->x+32.f>d->x-12.f&&gp->y<d->y+44.f&&gp->y+32.f>d->y-12.f){
                if(d->key_bit)return (w->campaign.keys_held&(uint32_t)d->key_bit)?"X: Unlock Door":"Need Key";
                snprintf(pbuf,psz,"X: Open Door (%d Points)",d->cost);return pbuf;
            }
        }
        if(w->map_id==ZC_MAP_LAB&&!w->campaign.blackboard_solved&&gp->x<3508.f&&gp->x+32.f>3436.f&&gp->y<756.f&&gp->y+32.f>684.f)
            return "X: Inspect Blackboard";
        if(w->map_id==ZC_MAP_PLANE){
            if(gp->x<1952.f&&gp->x+32.f>1904.f&&gp->y<2624.f&&gp->y+32.f>2576.f)return "X: Read Note";
            if(!w->campaign.flappy_beat&&gp->x<2016.f&&gp->x+32.f>1968.f&&gp->y<2656.f&&gp->y+32.f>2608.f)return "X: Play Flappy Circle";
            if(w->campaign.plane_going_down&&!w->campaign.autopilot_done&&gp->x<640.f&&gp->x+32.f>592.f&&gp->y<2592.f&&gp->y+32.f>2544.f)return "X: Engage AutoPilot";
        }
        if(w->map_id==ZC_MAP_CASINO){
            static const float elev[6][2]={{640,992},{1856,992},{3072,992},{608,2240},{2016,2240},{768,3488}};
            for(int i=0;i<6;i++)
                if(gp->x<elev[i][0]+32.f&&gp->x+32.f>elev[i][0]-16.f&&gp->y<elev[i][1]+32.f&&gp->y+32.f>elev[i][1]-16.f)
                    return "X: Use Elevator";
        }
    }
    /* Material boxes */
    for(int i=0;i<def->box_count&&i<8;i++){
        float bx=def->boxes[i].x,by=def->boxes[i].y;
        if(!(w->crafting.opened&(1u<<i))&&gp->x<bx+48.f&&gp->x+32.f>bx-16.f&&gp->y<by+48.f&&gp->y+32.f>by-16.f)
            return "X: Open Material Box";
    }
    /* Weapon crates */
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        const ZCWeaponCrate *c=&w->crates[i];
        if(zc_weapon_crate_in_range(c,gp->x,gp->y)){
            if(c->random_box){snprintf(pbuf,psz,"X: Random Box (1250 pts)");return pbuf;}
            const ZCWeaponSpec *ws=zc_weapon_spec(c->weapon_id);
            int owned=0;
            owned=(gp->weapons.count>0&&gp->weapons.slots[gp->weapons.active].id==c->weapon_id); /* WeaponCrate.java: ammo only for the weapon in hand */
            if(owned){snprintf(pbuf,psz,"X: %s Ammo (%d pts)",ws->name,ws->ammo_cost);return pbuf;}
            snprintf(pbuf,psz,"X: Buy %s (%d pts)",ws->name,ws->crate_cost);return pbuf;
        }
    }
    return NULL;
}
static void draw_achievement_toast(float dt){
    if(ach_toast_timer<=0.f||ach_toast_id<0||ach_toast_id>=ZC_ACHIEVEMENT_COUNT)return;
    ach_toast_timer-=dt;
    float slide=ach_toast_timer>3.0f?(3.5f-ach_toast_timer)*2.f:(ach_toast_timer<0.5f?ach_toast_timer*2.f:1.f);
    if(slide<0.f)slide=0.f;
    if(slide>1.f)slide=1.f;
    float y=-50.f+slide*62.f;
    if(ui_achievements){
        athena_image_draw(ui_achievements,172.f,y,296.f,42.f,0,0,256,32,0,white);
        const ZCAchievementDef *ad=&zc_achievements[ach_toast_id];
        athena_image_draw(ui_achievements,182.f,y+5.f,32.f,32.f,(float)ad->u,(float)ad->v,(float)(ad->u+32),(float)(ad->v+32),0,white);
        text_color(222.f,y+5.f,"Achievement Unlocked!",11.f,athena_color_new(255,235,90,128));
        text_color(222.f,y+20.f,ad->name,13.f,white);
    }
}
static void draw_cutscene_overlay(const ZCCutsceneState *cs,float px,float py){
    if(!cs)return;
    int mh=zc_map_height();
    /* Ambient hint bubble above player */
    if(!cs->active&&cs->hint_timer>0.f&&cs->hint_line1){
        float bw=184.f,bh=74.f;
        float sx=vp_x+(px+16.f-camera_x)*vp_sx,sy=vp_y+(mh*32-(py+36.f)-camera_y)*vp_sy-bh;
        if(sx<8.f)sx=8.f;
        if(sx>vp_x+vp_w-bw-8.f)sx=vp_x+vp_w-bw-8.f;
        if(sy<8.f)sy=8.f;
        if(ui_cutscene)athena_image_draw(ui_cutscene,sx,sy,bw,bh,0,0,64,32,0,white);
        float f1=text_width(cs->hint_line1,11.f)>bw-24.f?9.5f:11.f;
        text_center(sx+bw*.5f,sy+13.f,cs->hint_line1,f1,athena_color_new(20,20,20,128));
        if(cs->hint_line2&&*cs->hint_line2){
            float f2=text_width(cs->hint_line2,11.f)>bw-24.f?9.5f:11.f;
            text_center(sx+bw*.5f,sy+30.f,cs->hint_line2,f2,athena_color_new(20,20,20,128));
        }
    }
    if(!cs->active)return;
    /* World-space speech bubble / exclamation / animated bubble.
     * In CutsceneObject.java, (beat->x, beat->y) is the bottom-left tail anchor of the 192x96 bubble. */
    const ZCCutsceneBeat *beat=zc_cutscene_current_beat(cs);
    if(beat&&ui_cutscene){
        float bw=192.f,bh=84.f;
        float sx=vp_x+(beat->x-camera_x)*vp_sx;
        float sy=vp_y+(mh*32-beat->y-camera_y)*vp_sy-bh;
        if(beat->bubble_type==3){
            sx=vp_x+(beat->x-camera_x)*vp_sx;
            sy=vp_y+(mh*32-beat->y-32.f-camera_y)*vp_sy;
            if(sx<16.f)sx=16.f;
            if(sx>588.f)sx=588.f;
            if(sy<64.f)sy=64.f;
            if(sy>340.f)sy=340.f;
            athena_image_draw(ui_cutscene,sx,sy,36.f,36.f,128,0,160,32,0,white);
        }else if(beat->bubble_type==2){
            int f=((int)(cs->time/1.2f))&3;
            if(sx<16.f)sx=16.f;
            if(sx>480.f)sx=480.f;
            if(sy<64.f)sy=64.f;
            if(sy>300.f)sy=300.f;
            athena_image_draw(ui_cutscene,sx,sy+12.f,128.f,64.f,(float)(f*64),32.f,(float)(f*64+64),64.f,0,white);
        }else{
            if(sx<12.f)sx=12.f;
            if(sx>640.f-bw-12.f)sx=640.f-bw-12.f;
            if(sy<78.f)sy=78.f;
            if(sy>300.f)sy=300.f;
            float su=beat->bubble_type==1?64.f:0.f;
            athena_image_draw(ui_cutscene,sx,sy,bw,bh,su,0,su+64.f,32.f,0,white);
            /* Speaker tag pill above bubble so attribution is unmistakable */
            const char *spk=beat->speaker==ZC_CS_SPEAKER_BOB?"Bob":beat->speaker==ZC_CS_SPEAKER_ROBOT?"Zombie Ass Kicker 3000":"You";
            Color sc=beat->speaker==ZC_CS_SPEAKER_BOB?athena_color_new(110,245,120,128):beat->speaker==ZC_CS_SPEAKER_ROBOT?athena_color_new(255,90,90,128):athena_color_new(140,210,255,128);
            float sw=text_width(spk,10.f)+14.f;
            draw_sprite(sx+6.f,sy-15.f,sw,15.f,athena_color_new(0,0,0,104));
            text_color(sx+13.f,sy-13.f,spk,10.f,sc);
            Color tc=beat->bubble_type==1?athena_color_new(255,40,40,128):athena_color_new(20,20,20,128);
            float max_tw=bw-26.f;
            if(beat->line2&&*beat->line2){
                float f1=12.f;while(f1>8.5f&&text_width(beat->line1,f1)>max_tw)f1-=0.5f;
                float f2=12.f;while(f2>8.5f&&text_width(beat->line2,f2)>max_tw)f2-=0.5f;
                text_center(sx+bw*.5f,sy+14.f,beat->line1,f1,tc);
                text_center(sx+bw*.5f,sy+33.f,beat->line2,f2,tc);
            }else{
                float f1=14.f;while(f1>9.f&&text_width(beat->line1,f1)>max_tw)f1-=0.5f;
                text_center(sx+bw*.5f,sy+24.f,beat->line1,f1,tc);
            }
        }
    }
    /* Cinematic top/bottom black bars matching Cutscenes.java */
    float bh_bar=58.f*cs->bar_progress;
    draw_sprite(0,0,640,bh_bar,athena_color_new(0,0,0,128));
    draw_sprite(0,448.f-bh_bar,640,bh_bar,athena_color_new(0,0,0,128));
    if(cs->bar_progress>0.7f)text_color(470,448.f-bh_bar+20.f,"START / O: Skip",13,athena_color_new(200,200,200,128));
}
static AthenaImage *image(const char *path){
    AthenaImage *im=athena_image_create(path,false);
    if(!im||!athena_image_is_loaded(im)){printf("ZC_ASSET_FAIL %s\n",path);return NULL;}return im;
}
static void reload_rect(float x,float y,float width,float height,int shade){
    int mh=zc_map_height();
    draw_sprite(vp_x+(x-camera_x)*vp_sx,vp_y+(mh*32-y-height-camera_y)*vp_sy,
        width*vp_sx,height*vp_sy,athena_color_new(shade,shade,shade,128));
}
static void draw_reload_hud(const ZCGame *game){
    ZCReloadHud h=zc_reload_hud(game);if(!h.visible)return;
    int mh=zc_map_height();
    /* APK SpriteBatch.end disables GL_BLEND before ShapeRenderer draws the
     * alpha-zero rim, so it is opaque. Athena explicitly selects that alpha. */
    if(game->weapons.bow_drawing){
        draw_sprite(vp_x+(h.x-camera_x)*vp_sx,vp_y+(mh*32-h.y-14-camera_y)*vp_sy,64*vp_sx,14*vp_sy,athena_color_new(128,51,51,128));
        reload_rect(h.x+2,h.y+2,60,10,128);
        draw_sprite(vp_x+(h.x+2-camera_x)*vp_sx,vp_y+(mh*32-(h.y+2)-10-camera_y)*vp_sy,h.fill*vp_sx,10*vp_sy,athena_color_new(255,25,25,128));
        return;
    }
    reload_rect(h.x,h.y,64,14,51);
    reload_rect(h.x+2,h.y+2,60,10,128);
    reload_rect(h.x+2,h.y+2,h.fill,10,64);
}
static void draw_game_over(const ZCGameOver *state){
    float alpha=zc_game_over_banner_alpha(state);
    if(alpha>0)for(int i=0;i<3;i++){
        int width=i==2?85:512;
        athena_image_draw(game_over_pages[i],(130+i*512*(540.f/1109))*.8f,
            34*.93f,width*(540.f/1109)*.8f,96*.93f,0,0,width,177,0,
            athena_color_new(255,255,255,(int)lroundf(alpha*128)));
    }
    alpha=zc_game_over_overlay_alpha(state);
    if(alpha>0)athena_image_draw(game_over_overlay,0,0,640,448,0,0,32,32,0,
        athena_color_new(255,255,255,(int)lroundf(alpha*128)));
}
static prim_tex_sprite tile_batch[1024];
static void layers(int lo,int hi){
    int mw=zc_map_width(),mh=zc_map_height(),mid=zc_map_id();
    int x0=(int)floorf(camera_x/32),y0=(int)floorf(camera_y/32);
    int tx_max=(int)ceilf(vp_w/(32.f*vp_sx))+1,ty_max=(int)ceilf(vp_h/(32.f*vp_sy))+1;
    float tw=32.f*vp_sx+0.5f,th=32.f*vp_sy+0.5f;
    int count=0;
    for(int l=lo;l<hi;l++){
        if(!zc_map_layer_visible(l))continue;
        Color tint=athena_color_new(128,128,128,(int)(128*zc_map_layer_opacity(l)));
        for(int y=y0;y<=y0+ty_max;y++){
            if(y<0||y>=mh)continue;
            float dy=vp_y+(y*32-camera_y)*vp_sy;
            for(int x=x0;x<=x0+tx_max;x++){
                if(x<0||x>=mw)continue;
                unsigned n=zc_map_tile_render(l,x,y);
                if(mid==ZC_MAP_HOUSE){
                    if(l==2){
                        zc_house_changed_tile(opened_doors,x,mh-1-y,&n,NULL);
                        if(bob_tile_hidden&&x==75&&mh-1-y==41)n=zc_map_tile_render(2,0,mh-2);
                    }
                    if(l==3&&bookshelf_moved_render&&(x==41||x==42)&&mh-1-y==45)n=0;
                }
                if(!n)continue;
                n--;
                int u=(n%16)*32,v=((n%256)/16)*32;
                tile_batch[count++]=(prim_tex_sprite){vp_x+(x*32-camera_x)*vp_sx,dy,(float)u,(float)v,tw,th,(float)(u+32),(float)(v+32),tint};
                if(count==1024){athena_image_draw_list(pages[0],0.f,0.f,tile_batch,count);count=0;}
            }
        }
    }
    if(count>0)athena_image_draw_list(pages[0],0.f,0.f,tile_batch,count);
}
/* LibGDX draw(originX,originY) to Athena's center rotation, preserving
 * the exact sprite, dimensions and pivot. Y-up angles become clockwise. */
static void image_sprite(AthenaImage *im,int u,int v,float x,float y,float ox,float oy,float degrees){
    int mh=zc_map_height();
    float a=degrees*(3.14159265358979323846f/180),c=cosf(a),s=sinf(a);
    float center_x=x+ox+(16-ox)*c-(16-oy)*s;
    float center_y=y+oy+(16-ox)*s+(16-oy)*c;
    athena_image_draw(im,vp_x+(center_x-16-camera_x)*vp_sx,
        vp_y+(mh*32-center_y-16-camera_y)*vp_sy,32*vp_sx,32*vp_sy,u,v,u+32,v+32,-a,white);
}
static void sprite(int u,int v,float x,float y,float ox,float oy,float angle){image_sprite(entities,u,v,x,y,ox,oy,angle);}
static void world_image(AthenaImage *im,int u,int v,int sw,int sh,float x,float y,float width,float height,float angle){
    int mh=zc_map_height();
    float sx=vp_x+(x-camera_x)*vp_sx,sy=vp_y+(mh*32-y-height-camera_y)*vp_sy;
    if(sx+width*vp_sx<vp_x||sx>vp_x+vp_w||sy+height*vp_sy<vp_y||sy>vp_y+vp_h)return;
    athena_image_draw(im,sx,sy,width*vp_sx,height*vp_sy,u,v,u+sw,v+sh,angle,white);
}
static void draw_objects(const ZCWorld *world,const ZCGame *game){
    if(world->map_id==ZC_MAP_HOUSE){
        for(int id=1;id<=9;id++){
            if(game->objects.open_doors&(1u<<(id-1)))continue;
            const ZCHouseDoor *door=&zc_house_doors[id-1];
            int tile=door->sideways?1:door->key?2:0;
            world_image(house_atlas,tile*32,0,32,32,door->x,door->y,32,32,0);
            if(door->lock)world_image(house_atlas,96,0,32,32,door->x,door->y,32,32,0);
        }
        world_image(house_atlas,32,96,32,32,1120,992,32,32,0);
        world_image(house_atlas,64,96,32,32,224,2816,32,32,0);
        if(game->objects.code_ready){
            const float hint_x[4]={1542.5f,1551.5f,1574,1583},hint_y[4]={459,459,1515.5f,1515.5f};
            for(int i=0;i<4;i++)world_image(house_atlas,game->objects.code[i]*3,96,3,5,hint_x[i],hint_y[i],7.5f,12.5f,0);
        }
        const int keys[2][2]={{992,896},{608,928}},frames[4]={0,1,2,1};
        for(int i=0;i<2;i++)if(!(game->objects.picked_keys&(1u<<i)))
            world_image(house_atlas,frames[(int)(game->time/.2f)%4]*32,32,32,64,keys[i][0],keys[i][1]-16,24,48,0);
        return;
    }
    const ZCMapDef *def=zc_campaign_map_def(world->map_id);
    const int frames[4]={0,1,2,1};
    for(int i=0;i<def->door_count;i++){
        if(world->campaign.open_doors&(1u<<i))continue;
        const ZCMapDoor *d=&def->doors[i];
        int tile=d->sideways?1:d->key_bit?2:0;
        world_image(house_atlas,tile*32,0,32,32,d->x,d->y,32,32,0);
    }
    for(int i=0;i<def->stair_count;i++){
        const ZCMapStair *st=&def->stairs[i];
        world_image(house_atlas,st->to_floor>st->from_floor?32:64,96,32,32,st->x,st->y,32,32,0);
    }
    for(int i=0;i<def->key_count;i++){
        if(!(world->campaign.picked_keys&(1u<<i)))
            world_image(house_atlas,frames[(int)(game->time/.2f)%4]*32,32,32,64,def->keys[i].x,def->keys[i].y-16,24,48,0);
    }
    if(world->map_id==ZC_MAP_LAB){
        static const float fuses[3][2]={{480,512},{864,1952},{2256,1504}};
        for(int i=0;i<3;i++)if(!(world->campaign.picked_fuses&(1u<<i)))
            world_image(campaign_atlas,224,0,32,32,fuses[i][0],fuses[i][1],28,28,0);
        world_image(campaign_atlas,192,0,32,32,2304,672,32,32,0);
        static const float tps[4][2]={{416,384},{2176,1664},{800,1952},{2224,464}};
        for(int i=0;i<4;i++)world_image(campaign_atlas,0,64,64,64,tps[i][0],tps[i][1],64,64,0);
    }
}
static void draw_slimes(const ZCWorld *world,const ZCGame *game){
    for(ZCSlime *s=world->slimes;s;s=s->next){int frame=(int)((game->time-s->time)*10)%6;
        world_image(slime_atlas,(frame%4)*64,(frame/4)*64,64,64,s->x+16-s->size/2,s->y+16-s->size/2,s->size+16,s->size+16,0);
    }
}
static void draw_enemies(const ZCWorld *world,const ZCGame *game){
    for(ZCWorldEnemy *n=world->enemies;n;n=n->next){
        const ZCEnemyState *e=&n->enemy.state;
        if(e->dead){float elapsed=game->time-n->death_time;
            if(e->type==1){int frame=(int)(elapsed/.075f);if(frame>10)frame=10;
                world_image(explosion_atlas,(frame%8)*64,(frame/8)*64,64,64,e->x-46,e->y-16,128,128,0);
            }else if(n->is_boss){int frame=(int)(elapsed/.035f);if(frame>9)frame=9;
                world_image(death_atlas,(frame%8)*32,(frame/8)*32,32,32,e->x-48,e->y-48,160,160,0);
            }else{int frame=(int)(elapsed/.035f);if(frame>9)frame=9;
                world_image(death_atlas,(frame%8)*32,(frame/8)*32,32,32,e->x-16,e->y-16,64,64,0);
            }
            continue;
        }
        int index=zc_enemy_sprite_index(e);
        float size=n->is_boss?96:(e->type==4?16:32);
        world_image(enemy_atlas,(index%8)*32,(index/8)*32,32,32,e->x,e->y,size,size,(e->type==4||n->is_boss)?0:-e->rotation*1.57079632679f);
        if(n->oil>0)world_image(entities,160,128,32,32,e->x,e->y,size,size,(e->type==4||n->is_boss)?0:-e->rotation*1.57079632679f);
        if(n->name[0]){
            int mh=zc_map_height();
            float nx=vp_x+(e->x+16.f-camera_x)*vp_sx;
            float ny=vp_y+(mh*32-(e->y+44.f)-camera_y)*vp_sy;
            if(nx>=vp_x&&nx<=vp_x+vp_w&&ny>=vp_y&&ny<=vp_y+vp_h)
                text_center(nx,ny,n->name,12.f,athena_color_new(40,255,40,120));
        }
    }
}
static void draw_cutscene_actors(const ZCCutsceneState *cs){
    if(!cs||!cs->active)return;
    if(cs->bob_transforming&&ui_level_bar){
        int f=((int)(cs->time/0.1f))&1;
        world_image(ui_level_bar,32+f*32,32,32,32,2400.f,1312.f,32.f,32.f,0);
    }
    if(cs->show_small_zombie){
        world_image(enemy_atlas,0,0,32,32,cs->small_zombie_x,cs->small_zombie_y,16.f,16.f,0);
    }
    if(cs->show_big_boss_actor){
        world_image(enemy_atlas,0,0,32,32,cs->big_boss_x,cs->big_boss_y,96.f,96.f,0);
    }
    if(cs->show_robot_actor&&campaign_atlas){
        world_image(campaign_atlas,cs->robot_actor_on?0:32,0,32,32,cs->robot_actor_x,cs->robot_actor_y,32.f,32.f,0);
    }
}
static void draw_machines(const ZCWorld *w,const ZCGame *g){
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    int frame=((int)g->time)%2;
    /* SuitUpMachine */
    world_image(machines_atlas,frame*32,0,32,46,def->suit_up.x,def->suit_up.y,64,48*1.361f,0);
    world_image(machines_atlas,128,0,23,23,def->suit_up.x+12,def->suit_up.y+15,23,23,0);
    /* PowerUpBooster */
    world_image(machines_atlas,64+frame*32,0,32,46,def->power_booster.x,def->power_booster.y,64,48*1.361f,0);
    world_image(power_atlas,0,0,32,32,def->power_booster.x+5,def->power_booster.y+23,18,18,0);
    world_image(power_atlas,0,32,32,32,def->power_booster.x+16,def->power_booster.y+23,18,18,0);
    /* TrapBooster */
    world_image(machines_atlas,64+frame*32,0,32,46,def->trap_booster.x,def->trap_booster.y,64,48*1.361f,0);
    world_image(material_icons,0,0,32,32,def->trap_booster.x+5,def->trap_booster.y+20,18,18,0);
    world_image(material_icons,32,0,32,32,def->trap_booster.x+16,def->trap_booster.y+23,18,18,0);
    /* AmmoBooster */
    world_image(machines_atlas,64+frame*32,0,32,46,def->ammo_booster.x,def->ammo_booster.y,64,48*1.361f,0);
    world_image(machines_atlas,160,0,23,23,def->ammo_booster.x+5,def->ammo_booster.y+7,40,40,0);
}
static void draw_generator(ZCWorld *w,const ZCGame *g){
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    if(!def->has_generator)return;
    float offset=0;if(w->upgrades.power){if(g->time-.05f>w->upgrades.generator_timer){offset=-1;w->upgrades.generator_timer=g->time;}else offset=1;}
    world_image(generator_image,0,32,64,32,def->generator.x,def->generator.y,64,32,0);
    world_image(generator_image,0,0,64,32,def->generator.x+offset,def->generator.y,66,32,0);
}
static void draw_upgrade_machine(ZCWorld *w,float dt){
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    float ux=def->up_a_grade.x,uy=def->up_a_grade.y;
    w->upgrades.machine_time=fmodf(w->upgrades.machine_time+dt,11.2f);
    world_image(upgrade_machine,0,0,32,48,ux,uy,64,48*1.361f,0);
    if(w->upgrades.power){int arrow=(int)(w->upgrades.machine_time/.175f)%4;if(arrow==3)arrow=1;
        world_image(upgrade_machine,32+arrow*32,0,20,31,ux+4.6f,uy+5,40,46.5f,0);
        int frame=(int)(w->upgrades.machine_time/.2f)%56;world_image(upgrade_text,(frame%8)*32,(frame/8)*8,20,7,ux+5,uy+37,40,10.5f,0);
    }
}
static void draw_robot_boss(const ZCWorld *w){
    const ZCRobotBoss *r=&w->robot;
    if(!r->active)return;
    if(r->dead){
        int frame=(int)(r->dead_timer/.1f);if(frame>10)frame=10;
        world_image(explosion_atlas,(frame%8)*64,(frame/8)*64,64,64,r->x-46,r->y-16,128,128,0);
        return;
    }
    image_sprite(campaign_atlas,0,0,r->x,r->y,16,16,r->rotation);
    if(r->hit_timer>0){
        int hf=(int)(r->hit_timer/.06f)%3;
        world_image(campaign_atlas,96+hf*32,0,32,32,r->x,r->y,32,32,0);
    }
    if(r->state==2&&r->laser_len>0){
        for(int i=1;i<=r->laser_len;i++){
            float lx=r->x,ly=r->y;
            if(r->dir==3)lx+=i*32;else if(r->dir==7)lx-=i*32;else if(r->dir==1)ly+=i*32;else ly-=i*32;
            image_sprite(campaign_atlas,64,0,lx,ly,16,16,r->rotation);
        }
    }
}
static void draw_trap_upgrade_menu(const ZCWorld *w,const ZCGame *g,int tab,int cursor){
    char label[96];
    ui_draw_overlay();
    /* Original yellow "Up-A-Grade" flanked by animated BoxArrow1..3 (0.175s ping-pong) */
    int af=(int)(ui_anim_time/0.175f)%4;if(af==3)af=1;
    if(ui_box_arrows){
        athena_image_draw(ui_box_arrows,180,TOP+14,24,36,af*20,0,af*20+20,31,0,white);
        athena_image_draw(ui_box_arrows,436,TOP+14,24,36,af*20,0,af*20+20,31,0,white);
    }
    text_center(320,TOP+18,"Up-A-Grade",24,athena_color_new(255,235,60,128));
    /* Original tab switcher + points display */
    ui_button(64,TOP+62,150,32,"Traps",16,tab==0);
    ui_button(224,TOP+62,150,32,"Weapons",16,tab==1);
    ui_slot(406,TOP+62,170,32,0);
    snprintf(label,sizeof label,"Pts: %d",g->points);
    text_center(491,TOP+69,label,16,athena_color_new(255,235,120,128));
    if(tab==0){
        const char *names[]={"Trap duration","Nail trap damage","Oil effect","Explosive barrel"};
        for(int id=0;id<4;id++){
            unsigned required=id==1?1:id==2?2:id==3?4:0;
            int locked=(required&&!(w->crafting.discovered&required));
            float ry=TOP+108.f+id*52.f;
            int sel=(cursor==id);
            ui_card(64,ry,512,46,sel);
            text_color(84,ry+13,locked?"????":names[id],17,sel?athena_color_new(255,235,120,128):white);
            /* 5 level pips matching UpgradeMenu.java */
            for(int p=0;p<5;p++){
                int lit=(p<(int)w->upgrades.level[id]);
                draw_sprite(320+p*22,ry+17,16,12,lit?athena_color_new(100,245,110,128):athena_color_new(60,60,65,110));
            }
            if(locked)text_color(486,ry+13,"?",17,athena_color_new(170,170,170,128));
            else if(w->upgrades.level[id]==5)text_color(468,ry+14,"MAX",16,athena_color_new(110,245,120,128));
            else{snprintf(label,sizeof label,"%d pts",zc_trap_upgrade_cost(w,id));text_color(450,ry+14,label,15,athena_color_new(255,235,120,128));}
        }
    }else{
        /* Original NewUpgradeWeapon.java side-by-side weapon cards */
        for(int s=0;s<g->weapons.count&&s<2;s++){
            const ZCWeaponSlot *sl=&g->weapons.slots[s];
            const ZCWeaponSpec *sp=zc_weapon_spec(sl->id);
            float cx=64.f+s*266.f,cy=TOP+116.f;
            int sel=(cursor==s);
            ui_card(cx,cy,246,192,sel);
            int u=(sl->id%4)*64,v=(sl->id/4)*32,iw=sp->wide_icon?64:32;
            float dw=iw*1.6f,dh=32*1.6f;
            athena_image_draw(weapons_atlas,cx+(246.f-dw)*.5f,cy+22.f,dw,dh,u,v,u+iw,v+32,0,white);
            text_center(cx+123.f,cy+86.f,sp->name,18,sel?athena_color_new(255,235,120,128):white);
            text_center(cx+123.f,cy+114.f,sl->upgraded?"Refill Ammo":"Upgrade Weapon",15,athena_color_new(190,235,255,128));
            snprintf(label,sizeof label,"for %d points",zc_weapon_upgrade_cost(sl->id));
            text_center(cx+123.f,cy+146.f,label,16,athena_color_new(255,235,120,128));
        }
    }
    ui_slot(96,TOP+334,448,30,0);
    text_center(320,TOP+341,"X: Buy   L1/R1: Switch Tab   O: Back",14,white);
}
static void draw_weapon_icon_world(int id,float x,float y,float scale,float ox,float oy){
    const ZCWeaponSpec *sp=zc_weapon_spec(id);
    int u=(id%4)*64,v=(id/4)*32,iw=sp->wide_icon?64:32;
    float adj=(1.f-scale)*16.f;
    world_image(weapons_atlas,u,v,iw,32,x+16.f+ox+adj,y+oy+adj,iw*scale,32.f*scale,0);
}
static void draw_weapon_crates_base(const ZCWorld *w){
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        const ZCWeaponCrate *c=&w->crates[i];
        world_image(weapons_atlas,0,128,64,32,c->x,c->y,64,32,0);
        if(c->random_box){
            world_image(weapons_atlas,64,96,32,32,c->x+20,c->y+1,24,24,0);
        }else{
            const ZCWeaponSpec *sp=zc_weapon_spec(c->weapon_id);
            draw_weapon_icon_world(c->weapon_id,c->x,c->y+3.f,sp->icon_scale,sp->icon_ox,sp->icon_oy);
        }
    }
}
static void draw_weapon_crates_top(const ZCWorld *w,const ZCGame *g){
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        const ZCWeaponCrate *c=&w->crates[i];
        int opened=(g->time-c->just_bought_timer<3.f);
        if(opened){
            world_image(weapons_atlas,128,128,64,13,c->x,c->y+25.f,64,13,0);
            int wid=c->random_box?c->rolled_weapon_id:c->weapon_id;
            const ZCWeaponSpec *sp=zc_weapon_spec(wid);
            float ox=sp->wide_icon?-16.f:0.f;
            draw_weapon_icon_world(wid,c->x,c->y+25.f+c->icon_y,sp->icon_scale,ox,sp->icon_oy);
        }else{
            world_image(weapons_atlas,64,128,64,6,c->x,c->y+32.f,64,6,0);
        }
    }
}
static void draw_weapon_crates_text(const ZCWorld *w,const ZCGame *g){
    int mh=zc_map_height();
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++){
        const ZCWeaponCrate *c=&w->crates[i];
        int opened=(g->time-c->just_bought_timer<3.f);
        if(c->in_range&&!opened){
            const ZCWeaponSpec *sp=zc_weapon_spec(c->weapon_id);
            int same=(!c->random_box&&c->weapon_id==g->weapons.slots[g->weapons.active].id);
            int cost=c->random_box?1250:(same?sp->ammo_cost:sp->crate_cost);
            char lbl[48];snprintf(lbl,sizeof lbl,"%s %d",same?"Ammo":(c->random_box?"Random":sp->name),cost);
            float sx=vp_x+(c->x+32.f-camera_x)*vp_sx-48.f,sy=vp_y+(mh*32-(c->y+44.f+c->floating_y)-camera_y)*vp_sy;
            if(sx>vp_x-120&&sx<vp_x+vp_w&&sy>vp_y&&sy<vp_y+vp_h){
                Color old=white;
                if(c->point_failed)white=athena_color_new(255,40,40,128);
                text(sx,sy,lbl,14);
                white=old;
            }
        }
    }
}
static void draw_crafting(const ZCCrafting *c,int cursor,unsigned selected,int placement_kind){
    ui_draw_overlay();
    /* Original craftingText.png header (176x36 region) */
    if(ui_crafting_text)athena_image_draw(ui_crafting_text,214,TOP+12,212,42,0,0,176,36,0,white);
    else text_center(320,TOP+16,"Crafting",24,white);
    const char *names[]={"Plank","Oil","Metal","Gas","Parts"};
    char label[80];
    /* 5 material slots in a row matching TrapMenu.java */
    for(int i=0;i<5;i++){
        float sx=40.f+i*114.f,sy=TOP+66.f;
        int picked=(selected&(1u<<i))!=0;
        int focused=(cursor==i);
        ui_slot(sx,sy,104.f,102.f,picked||focused);
        if(focused)draw_sprite(sx+4,sy+4,96,3,athena_color_new(255,235,90,128));
        athena_image_draw(material_icons,sx+28.f,sy+14.f,48.f,48.f,i*32,0,i*32+32,32,0,c->materials[i]>0?white:athena_color_new(90,90,90,100));
        text_center(sx+52.f,sy+66.f,names[i],13,focused?athena_color_new(255,235,120,128):white);
        snprintf(label,sizeof label,"x%d%s",(int)c->materials[i],picked?" *":"");
        text_center(sx+52.f,sy+82.f,label,14,picked?athena_color_new(110,245,120,128):white);
    }
    /* Craft button (cursor == 5) */
    ui_button(210,TOP+186,220,40,"Craft Trap",19,cursor==5);
    /* Place trap selector (cursor == 6) */
    const char *places[]={"Nail Trap","Oil Spill","Explosive Barrel","Mine"};
    ui_card(120,TOP+240,400,44,cursor==6);
    if(ui_buttons){
        athena_image_draw(ui_buttons,132,TOP+248,28,28,1,3,17,19,0,white);
        athena_image_draw(ui_buttons,480,TOP+248,28,28,19,3,35,19,0,white);
    }
    snprintf(label,sizeof label,"Place: %s (%d)",places[placement_kind],(int)c->traps[placement_kind]);
    text_center(320,TOP+253,label,17,cursor==6?athena_color_new(255,235,120,128):white);
    /* Inventory counts bar */
    ui_slot(76,TOP+296,488,28,0);
    snprintf(label,sizeof label,"Nails: %d   Oil: %d   Barrels: %d   Mines: %d",(int)c->traps[0],(int)c->traps[1],(int)c->traps[2],(int)c->traps[3]);
    text_center(320,TOP+303,label,14,white);
    text_center(320,TOP+338,"D-Pad: Select   X: Toggle / Craft / Place   O: Back",13,athena_color_new(220,220,220,128));
}
static void draw_material_boxes(ZCWorld *w,const ZCGame *g){
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    /* ZCCrafting only keeps icon state for boxes 0..3 (its layout is part of saved snapshots), but the Plane has 7 boxes
     * and the Casino more: boxes 4..7 get their rising icon from local, non-serialised state. */
    static int xitem[8];static float xrise[8],xtime[8];static uint32_t prev_opened;static int32_t prev_mat[5];static int synced;
    if(!synced||((w->crafting.opened&~prev_opened)==0&&w->crafting.opened!=prev_opened)){for(int i=0;i<8;i++)xitem[i]=0;memcpy(prev_mat,w->crafting.materials,sizeof prev_mat);prev_opened=w->crafting.opened;synced=1;}
    uint32_t fresh=w->crafting.opened&~prev_opened;
    for(int i=4;i<8;i++)if(fresh&(1u<<i)){
        for(int m=0;m<5;m++)if(w->crafting.materials[m]>prev_mat[m]){xitem[i]=m+1;xrise[i]=0;xtime[i]=g->time;break;}
    }
    if(fresh||w->crafting.opened!=prev_opened){memcpy(prev_mat,w->crafting.materials,sizeof prev_mat);prev_opened=w->crafting.opened;}
    for(int i=0;i<def->box_count&&i<8;i++){
        float x=def->boxes[i].x,y=def->boxes[i].y;int opened=(w->crafting.opened>>i)&1;
        world_image(material_boxes,opened*64,0,64,64,x-16,y-16,64,64,0);
        int *item=i<4?&w->crafting.item[i]:&xitem[i];
        float *rise=i<4?&w->crafting.rise[i]:&xrise[i],*timer=i<4?&w->crafting.timer[i]:&xtime[i];
        if(*item){
            world_image(material_icons,(*item-1)*32,0,32,32,x,y+10+*rise,32,32,0);
            if(*rise<30){(*rise)++;*timer=g->time;}
            else if(g->time-*timer>2){*item=0;*rise=0;}
        }
    }
}
static void draw_mine(void *context,const ZCMineState *m,int kind,int frame){
    (void)context;
    if(kind==1)world_image(mine_atlas,frame*32,0,32,32,m->x,m->y,32,32,0);
    else if(kind==2)world_image(explosion_atlas,(frame%8)*64,(frame/8)*64,64,64,m->x-46,m->y-16,128,128,0);
    else world_image(trap_created,(frame%8)*32,(frame/8)*32,32,32,m->x-8,m->y-8,48,48,0);
}
static void draw_floor_trap(void *context,const ZCFloorTrap *t,int layer,int frame){
    (void)context;
    if(layer==0)world_image(floor_trap_atlas,(frame%8)*32,(frame/8)*32,32,32,t->x,t->y,64,64,0);
    else{float offset=layer==2?5:10,size=layer==2?80:86.4f;world_image(trap_created,(frame%8)*32,(frame/8)*32,32,32,t->x-offset,t->y-offset,size,size,0);}
}
static void draw_barrel(void *context,const ZCBarrel *b,int kind,int frame){
    (void)context;
    if(kind==1)world_image(barrel_image,0,0,32,64,b->x,b->y,32,64,0);
    else if(kind==2)world_image(explosion_atlas,(frame%8)*64,(frame/8)*64,64,64,b->x-46,b->y-16,128,128,0);
    else world_image(trap_created,(frame%8)*32,(frame/8)*32,32,32,b->x-26,b->y,86.4f,86.4f,0);
}
typedef struct {AthenaSfx *bite,*explosion,*hit,*beep,*power,*buy,*buzz,*robot_boot,*robot_laser,*teleport,*door;int trace;} CombatAudio;
static void combat_sound(void *context,int effect,float volume){
 CombatAudio *audio=context;
 AthenaSfx *sample=effect==ZC_SOUND_BITE?audio->bite:effect==ZC_SOUND_EXPLOSION?audio->explosion:effect==ZC_SOUND_MINE_BEEP?audio->beep:effect==ZC_SOUND_POWER_ON?audio->power:effect==ZC_SOUND_BUY?audio->buy:effect==ZC_SOUND_BUZZ?audio->buzz:effect==ZC_SOUND_ROBOT_BOOT?audio->robot_boot:effect==ZC_SOUND_ROBOT_LASER?audio->robot_laser:effect==ZC_SOUND_TELEPORT?audio->teleport:effect==ZC_SOUND_DOOR?audio->door:audio->hit;
 int percent=(int)lroundf(volume*100),channel=-1;
 if(sample)channel=athena_sfx_play_ex(sample,-1,volume,0.f);
 if(audio->trace||channel<0){printf("ZC_SOUND effect=%d volume=%d channel=%d\n",effect,percent,channel);fflush(stdout);}
}
static void push_light(prim_tex_sprite *list,int *n,int max_n,float wx,float wy,float rad,float sx_k,float sy_k,float ox,float oy,Color col){
    if(*n>=max_n)return;
    int mh=zc_map_height();
    float cx=ox+(wx-camera_x)*sx_k,cy=oy+(mh*32-wy-camera_y)*sy_k;
    float rw=rad*2.f*sx_k,rh=rad*2.f*sy_k;
    if(cx+rw*.5f<ox||cx-rw*.5f>ox+640.f||cy+rh*.5f<oy||cy-rh*.5f>oy+448.f)return;
    list[(*n)++]=(prim_tex_sprite){cx-rw*.5f,cy-rh*.5f,0.f,0.f,rw,rh,64.f,64.f,col};
}
static void draw_world_lighting(const ZCWorld *w,const ZCGame *p1,const ZCGame *extras,int nplayers,int rx,int ry,int rw,int rh){
    if(!lightmap_rt||!lightmap_img||!ui_light_halo)return;
    prim_tex_sprite lm[96],glow[48];
    int lmn=0,gn=0;
    float lmx=vp_sx*(256.f/(float)rw),lmy=vp_sy*(256.f/(float)rh);
    const ZCMapDef *def=zc_campaign_map_def(w->map_id);
    Color c_plr=athena_color_new(128,128,128,112);
    Color c_bul=athena_color_new(120,115,90,85);
    Color c_exp=athena_color_new(128,110,80,128);
    Color c_drp=athena_color_new(105,105,105,78);
    Color c_mch=athena_color_new(112,108,95,88);
    if(p1->hp>0)push_light(lm,&lmn,96,p1->x+16.f,p1->y+16.f,200.f,lmx,lmy,0.f,0.f,c_plr);
    for(int pi=0;pi<nplayers-1&&pi<3;pi++)if(extras[pi].hp>0)
        push_light(lm,&lmn,96,extras[pi].x+16.f,extras[pi].y+16.f,200.f,lmx,lmy,0.f,0.f,c_plr);
    for(int i=0;i<ZC_BULLETS;i++){
        const ZCBullet *b=&p1->bullets[i];
        if(b->active){
            push_light(lm,&lmn,96,b->x,b->y,52.f,lmx,lmy,0.f,0.f,c_bul);
            if(b->bullet_type==ZC_BULLET_BLUE_LASER)push_light(glow,&gn,48,b->x,b->y,42.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(25,75,128,55));
            else if(b->bullet_type==ZC_BULLET_LASER)push_light(glow,&gn,48,b->x,b->y,42.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(128,30,25,55));
        }else if(b->exploding){
            push_light(lm,&lmn,96,b->x,b->y,150.f,lmx,lmy,0.f,0.f,c_exp);
            push_light(glow,&gn,48,b->x,b->y,110.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(128,64,16,64));
        }
    }
    for(const ZCDrop *d=w->drops;d;d=d->next)push_light(lm,&lmn,96,d->x+16.f,d->y+16.f,96.f,lmx,lmy,0.f,0.f,c_drp);
    for(const ZCBarrel *b=w->barrels;b;b=b->next)if(b->exploding){
        push_light(lm,&lmn,96,b->x+16.f,b->y+16.f,160.f,lmx,lmy,0.f,0.f,c_exp);
        push_light(glow,&gn,48,b->x+16.f,b->y+16.f,120.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(128,60,15,68));
    }
    for(const ZCMine *m=w->mines;m;m=m->next)if(m->state.exploding){
        push_light(lm,&lmn,96,m->state.x+16.f,m->state.y+16.f,160.f,lmx,lmy,0.f,0.f,c_exp);
        push_light(glow,&gn,48,m->state.x+16.f,m->state.y+16.f,120.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(128,60,15,68));
    }
    if(w->upgrades.power){
        push_light(lm,&lmn,96,def->up_a_grade.x+32.f,def->up_a_grade.y+20.f,150.f,lmx,lmy,0.f,0.f,c_mch);
        push_light(glow,&gn,48,def->up_a_grade.x+32.f,def->up_a_grade.y+20.f,100.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(115,105,15,36));
    }
    push_light(lm,&lmn,96,def->suit_up.x+32.f,def->suit_up.y+20.f,140.f,lmx,lmy,0.f,0.f,c_mch);
    push_light(lm,&lmn,96,def->power_booster.x+32.f,def->power_booster.y+20.f,130.f,lmx,lmy,0.f,0.f,c_mch);
    push_light(lm,&lmn,96,def->trap_booster.x+32.f,def->trap_booster.y+20.f,130.f,lmx,lmy,0.f,0.f,c_mch);
    push_light(lm,&lmn,96,def->ammo_booster.x+32.f,def->ammo_booster.y+20.f,130.f,lmx,lmy,0.f,0.f,c_mch);
    for(int i=0;i<w->crate_count&&i<ZC_MAX_CRATES;i++)if(w->crates[i].random_box){
        push_light(lm,&lmn,96,w->crates[i].x+32.f,w->crates[i].y+20.f,140.f,lmx,lmy,0.f,0.f,c_mch);
        push_light(glow,&gn,48,w->crates[i].x+32.f,w->crates[i].y+20.f,96.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(20,55,128,40));
    }
    for(const ZCWorldEnemy *en=w->enemies;en;en=en->next)if(!en->enemy.state.dead&&(en->is_boss||en->enemy.state.type==1)){
        float r=en->is_boss?130.f:84.f;
        push_light(lm,&lmn,96,en->enemy.state.x+16.f,en->enemy.state.y+16.f,r,lmx,lmy,0.f,0.f,c_mch);
        if(en->is_boss)push_light(glow,&gn,48,en->enemy.state.x+48.f,en->enemy.state.y+48.f,110.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(18,118,24,45));
    }
    if(w->robot.active&&!w->robot.dead){
        push_light(lm,&lmn,96,w->robot.x+16.f,w->robot.y+16.f,130.f,lmx,lmy,0.f,0.f,c_mch);
        push_light(glow,&gn,48,w->robot.x+16.f,w->robot.y+16.f,96.f,vp_sx,vp_sy,(float)rx,(float)ry,athena_color_new(128,25,25,45));
    }
    /* 1. Build 256x256 offscreen lightmap in VRAM */
    int amb=w->upgrades.power?94:74;
    {AthenaAffine2D id;athena_affine_identity(&id);athena_view_set(&id);}
    athena_graphics_set_render_target(lightmap_rt);
    athena_graphics_clear_target(athena_color_new(amb,amb,amb,128));
    athena_graphics_set_blend_mode(ATHENA_BLEND_ADDITIVE);
    if(lmn>0)athena_image_draw_list(ui_light_halo,0.f,0.f,lm,lmn);
    athena_graphics_set_render_target(NULL);
    zc_view_reset();
    athena_render_target_bake_alpha(lightmap_rt);
    /* 2. Composite lightmap over viewport with hardware GS MULTIPLY */
    athena_view_set_clip(rx,ry,rw,rh);
    athena_graphics_set_blend_mode(ATHENA_BLEND_MULTIPLY);
    athena_image_draw(lightmap_img,(float)rx,(float)ry,(float)rw,(float)rh,0,0,256,256,0,white);
    /* 3. Additive colored halos for explosions, lasers, machines & bosses */
    if(gn>0){
        athena_graphics_set_blend_mode(ATHENA_BLEND_ADDITIVE);
        athena_image_draw_list(ui_light_halo,0.f,0.f,glow,gn);
    }
    athena_graphics_set_blend_mode(ATHENA_BLEND_ALPHA);
}
static void draw_shot_impact(void *context,int frame,float x,float y){
    (void)context;world_image(shot_impact,(frame%8)*32,(frame/8)*32,32,32,x,y,64,64,0);
}
static void draw_enemy_warnings(const ZCWorld *world,const ZCGame *game){
 for(ZCWorldEnemy *n=world->enemies;n;n=n->next){
  ZCEnemyWarning w;if(!zc_enemy_warning(&n->enemy.state,game->y,&w))continue;
  int index=zc_enemy_sprite_index(&n->enemy.state);
  world_image(warning_atlas,0,0,64,64,w.marker_x,w.marker_y,64,64,w.below?-3.14159265358979323846f:0);
  world_image(enemy_atlas,(index%8)*32,(index/8)*32,32,32,w.icon_x,w.icon_y,32,32,0);
 }
}
static void draw_drops(ZCWorld *world,const ZCGame *g,float dt){
    for(ZCDrop *d=world->drops;d;d=d->next){
        d->animation+=dt;float age=g->time-d->born;int kind=d->id,phase=(int)(d->animation/.2f)%4;
        if(age>19.800001f){
            d->blink+=dt;if(age>27.48f&&age<30)d->blink+=dt;
            if((int)(d->blink/.2f)%2)continue;
            kind=kind==6?3:kind;phase=0;
        }else if((double)age>=19.8)continue;
        int index=(kind-1)*4+phase;
        world_image(power_atlas,(index%8)*32,(index/8)*32,32,32,d->x,d->y,32,32,0);
    }
}
static void draw_damage_numbers(const ZCDamageNumbers *numbers){
 int mh=zc_map_height();
 for(const ZCDamageNumber *n=numbers->head;n;n=n->next){
  char label[32];zc_damage_number_text(n->damage,label,sizeof label);
  float pen=n->x+n->offset_x,baseline=n->y+32+n->offset_y;
  float alpha=n->alpha;if(alpha<0)alpha=0;if(alpha>1)alpha=1;
  Color tint=athena_color_new(128,128,0,(int)(128*alpha));
  for(const char *c=label;*c;c++){
   const short *g=glyphs[(unsigned char)*c-32];
   float x=floorf(pen+g[4]*.5f+.5f),y=floorf(baseline+(font_ascent-g[3]-g[5])*.5f+.5f);
   float width=floorf(g[2]*.5f+.5f),height=floorf(g[3]*.5f+.5f);
   athena_image_draw(font,vp_x+(x-camera_x)*vp_sx,vp_y+(mh*32-y-height-camera_y)*vp_sy,width*vp_sx,height*vp_sy,g[0],g[1],g[0]+g[2],g[1]+g[3],0,tint);
   pen+=g[6]*.5f;
  }
 }
}
static void ui_image(AthenaImage *im,int u,int v,int sw,int sh,float x,float y,float w,float h){
    athena_image_draw(im,x*.8f,(480-y-h)*(448.f/480.f),w*.8f,h*(448.f/480.f),u,v,u+sw,v+sh,0,white);
}
static void draw_key_minigame(const ZCKeyMinigame *g,float px,float py){
    draw_sprite(0,TOP,640,384,athena_color_new(0,0,0,90));
    ui_image(minigame_overlay,0,0,512,256,82,67,630,400);
    ui_image(key_background,0,0,512,512,97,-124,601,577);
    ui_image(minigame_atlas,g->state==2?64:0,0,64,96,367,g->y,64,128);
    if(g->state==0)ui_image(minigame_atlas,128,32,32,64,381,180,32,64);
    ui_image(minigame_atlas,0,96,96,96,354,318,96,96);
    if(g->state!=2)text(290,360,"Back",20);
    draw_sprite(px*.8f-3,TOP+(480-py)*.8f-1,6,2,white);
    draw_sprite(px*.8f-1,TOP+(480-py)*.8f-3,2,6,white);
}
static void draw_lock_minigame(const ZCLockMinigame *g,float px,float py){
    draw_sprite(0,TOP,640,384,athena_color_new(0,0,0,90));
    ui_image(minigame_overlay,0,0,512,256,82,67,630,400);
    ui_image(g->solved?lock_opened_background:key_background,0,0,512,512,97,-124,601,577);
    const int positions[4]={301,352,399,444},u[10]={165,0,13,33,51,70,89,108,128,146},width[10]={19,13,20,18,19,19,19,20,18,19};
    for(int i=0;i<4;i++){
        int digit=g->digits[i];ui_image(minigame_atlas,u[digit],224,width[digit],32,positions[i]+5,170,20,32);
        ui_image(minigame_atlas,224,g->pressed_column==i&&g->pressed_direction==1?32:0,32,32,positions[i],220,32,32);
        ui_image(minigame_atlas,224,g->pressed_column==i&&g->pressed_direction==-1?64:96,32,32,positions[i],120,32,32);
    }
    if(!g->solved)text(290,360,"Back",20);
    draw_sprite(px*.8f-3,TOP+(480-py)*.8f-1,6,2,white);draw_sprite(px*.8f-1,TOP+(480-py)*.8f-3,2,6,white);
}
static void draw_bookshelf_minigame(const ZCBookshelfMinigame *m,float px,float py){
    draw_sprite(0,TOP,640,384,athena_color_new(0,0,0,90));
    ui_image(minigame_overlay,0,0,512,256,82,67,630,400);
    ui_image(bookshelf_bg,0,0,512,512,97,-124,601,577);
    ui_image(machines_atlas,192,0,32,64,581,m->y,32,64);
    if(m->state==0)text(290,360,"Back",20);
    draw_sprite(px*.8f-3,TOP+(480-py)*.8f-1,6,2,white);draw_sprite(px*.8f-1,TOP+(480-py)*.8f-3,2,6,white);
}
static void draw_player_entity(const ZCGame *g,const ZCPlayerVisual *pv,int body,int hand,int shooting,int skin){
    float angle=atan2f(g->aim_y,g->aim_x)*180/3.14159265358979323846f;
    if(g->hp>0&&!shooting){
        image_sprite(player_hands,(hand%4)*32,(hand/4)*32,g->x-17,g->y,33,16,270+angle);
        image_sprite(player_hands,(hand%4)*32,(hand/4)*32,g->x-16,g->y,32.75f,16,angle-270);
    }
    if(body>=0){
        if(skin>0&&body<3)
            image_sprite(player_skins,(skin%8)*32,(skin/8)*32,g->x,g->y,16,16,90+angle);
        else sprite(body==4?128:body*32,body==4?128:0,g->x,g->y,16,16,90+angle);
    }
    if(g->power.armor>0)image_sprite(power_atlas,128,96,g->x,g->y,16,16,270+angle);
    if(g->hp>0&&shooting){
        const ZCWeaponSpec *wsp=zc_weapon_spec(g->weapons.slots[g->weapons.active].id);
        int gframe=pv->gun_frame;
        if(g->weapons.slots[g->weapons.active].id==ZC_WEP_BOW)gframe=(gframe/2)*2;
        if(wsp->pistol_hand_sprite)image_sprite(player_pistol,gframe*32,0,g->x,g->y+16,16,0,270+angle);
        else image_sprite(player_biggun,gframe*32,0,g->x+13,g->y+8,4,8,270+angle);
    }
}
static void draw_bullets_for(ZCGame *g,float dt,int freeze_smoke){
    for(int i=0;i<ZC_BULLETS;i++){
        ZCBullet *b=&g->bullets[i];
        if(b->active){
            if(b->bullet_type==ZC_BULLET_LASER)image_sprite(weapons_atlas,32,160,b->x-16,b->y-16,16,16,270+b->aim_angle);
            else if(b->bullet_type==ZC_BULLET_BLUE_LASER)image_sprite(weapons_atlas,64,160,b->x-16,b->y-16,16,16,270+b->aim_angle);
            else if(b->bullet_type==ZC_BULLET_ARROW)image_sprite(weapons_atlas,96,160,b->x-16,b->y-16,16,16,270+b->aim_angle);
            else if(b->bullet_type==ZC_BULLET_ROCKET)image_sprite(weapons_atlas,128,160,b->x-16,b->y-16,16,16,270+b->aim_angle);
            else world_image(entities,128,32,32,32,b->x-16,b->y-16,32,32,0);
        }else if(b->exploding){
            b->explode_time+=dt;int frame=(int)(b->explode_time/.075f);if(frame>10)frame=10;
            world_image(explosion_atlas,(frame%8)*64,(frame/8)*64,64,64,b->x-16-46,b->y-16-16,128,128,0);
            if((int)(b->explode_time/.075f)>=11){b->exploding=0;b->explode_time=0;}
        }else if(b->smoke){int frame=zc_game_bullet_smoke_frame(b,freeze_smoke?0:dt);world_image(entities,128+frame*32,96,32,32,b->x-16,b->y-16,32,32,0);}
    }
}
static ZCPlayerVisual *zc_extra_vis;
static void extra_player_hit_cb(void *context,int index){(void)context;zc_player_visual_hit(&zc_extra_vis[index]);}
static void extra_player_death_cb(void *context,int index,int explosive){(void)context;zc_player_visual_death(&zc_extra_vis[index],explosive);}
static int run_game(int fixture){
    graphics_service_init();
    athena_gamepad_core_set_drivers((AthenaGamepadDrivers){.multitap=true,.usb=true,.bluetooth=false});
    athena_gamepad_core_init();
    white=athena_color_new(128,128,128,128);
    zc_map_select(ZC_MAP_HOUSE);
    if(!(pages[0]=image(zc_map_atlas_path(ZC_MAP_HOUSE))))return 1;
    if(!(entities=image("assets/entities.png"))||!(font=image("assets/font.png")))return 1;
    enemy_atlas=image("assets/enemies.png");death_atlas=image("assets/enemy-death.png");
    explosion_atlas=image("assets/explosion.png");slime_atlas=image("assets/slime.png");
    shot_impact=image("assets/shot-impact.png");
    player_pistol=image("assets/player-pistol.png");
    player_hands=image("assets/player-hands.png");
    warning_atlas=image("assets/enemy-warning.png");
    house_atlas=image("assets/house-objects.png");power_atlas=image("assets/powerups.png");
    if(!player_hands||!shot_impact||!player_pistol||!warning_atlas||!enemy_atlas||!death_atlas||!explosion_atlas||!slime_atlas||!house_atlas||!power_atlas)return 1;
    AthenaLoopClock seed_clock;athena_loop_clock_reset(&seed_clock,.25f);athena_loop_clock_tick(&seed_clock);
    ZCWorld world;if(!zc_world_init(&world,ZC_NORMAL,(uint32_t)seed_clock.last))return 1;
    ZCDamageNumbers numbers;zc_damage_numbers_init(&numbers,(uint32_t)seed_clock.last^0xd3a64b19u);
    world.damage=zc_damage_numbers_add;world.damage_context=&numbers;
    ZCShotEffects shot_effects;zc_shot_effects_init(&shot_effects,(uint32_t)seed_clock.last^0x91e65cb3u);
    world.bullet_hit=zc_shot_effects_add;world.bullet_hit_context=&shot_effects;
    int audio_rc=0;
    AthenaSfx *wep_sfx[ZC_WSND_COUNT]={
        athena_sfx_load("assets/audio/gunShot.adp",&audio_rc),
        athena_sfx_load("assets/audio/rifleShot.adp",&audio_rc),
        athena_sfx_load("assets/audio/machineGunShot.adp",&audio_rc),
        athena_sfx_load("assets/audio/shotgunShot.adp",&audio_rc),
        athena_sfx_load("assets/audio/bazookaShoot.adp",&audio_rc),
        athena_sfx_load("assets/audio/bowShoot.adp",&audio_rc),
        athena_sfx_load("assets/audio/50cal.adp",&audio_rc),
        athena_sfx_load("assets/audio/laserGun.adp",&audio_rc)
    };
    AthenaSfx *dry_sfx=athena_sfx_load("assets/audio/dryGun.adp",&audio_rc);
    AthenaSfx *shot=wep_sfx[0];
    AthenaSfx *reload=athena_sfx_load("assets/audio/reloading.adp",&audio_rc);
    AthenaSfx *pickup_sound=athena_sfx_load("assets/audio/powerUp.adp",&audio_rc);
    AthenaSfx *lock_sound=athena_sfx_load("assets/audio/lockTurn.adp",&audio_rc);
    AthenaSfx *key_sound=athena_sfx_load("assets/audio/keyOpen.adp",&audio_rc);
    AthenaSfx *door_sound=athena_sfx_load("assets/audio/doorOpen.adp",&audio_rc);
    AthenaSfx *place_sound=athena_sfx_load("assets/audio/placeDown.adp",&audio_rc);
    AthenaSfx *flappy_sfx=athena_sfx_load("assets/audio/flappyJump.adp",&audio_rc);
    AthenaSfx *craft_click=athena_sfx_load("assets/audio/click.adp",&audio_rc),*craft_buzz=athena_sfx_load("assets/audio/buzz.adp",&audio_rc);
    AthenaSoundStream *music_menu=NULL,*music_map=NULL,*music_boss=NULL;
    int music_state=0,music_map_id=-1; /* 0=none, 1=map, 2=boss, 3=menu */
    ZCProfile profile;zc_profile_defaults(&profile);
    if(fixture==0){
        zc_profile_load(&profile);
        athena_sound_set_volume(profile.music_volume);
        music_menu=athena_sound_stream_open("assets/music/mainTheme.ogg",&audio_rc);
        if(music_menu){athena_sound_stream_set_loop(music_menu,true);athena_sound_stream_play(music_menu,200);music_state=3;}
        music_boss=athena_sound_stream_open("assets/music/bossTheme.ogg",&audio_rc);
        if(music_boss)athena_sound_stream_set_loop(music_boss,true);
    }
    CombatAudio combat_audio={athena_sfx_load("assets/audio/bite.adp",&audio_rc),athena_sfx_load("assets/audio/barrelExploding.adp",&audio_rc),athena_sfx_load("assets/audio/zombieCubeHitSound.adp",&audio_rc),athena_sfx_load("assets/audio/beep.adp",&audio_rc),athena_sfx_load("assets/audio/powerOn.adp",&audio_rc),athena_sfx_load("assets/audio/buySound.adp",&audio_rc),craft_buzz,athena_sfx_load("assets/audio/robotBoot.adp",&audio_rc),athena_sfx_load("assets/audio/robotLaser.adp",&audio_rc),athena_sfx_load("assets/audio/teleporter.adp",&audio_rc),door_sound,fixture==7||fixture==14||fixture==17||fixture==20||fixture==21};
    if(!combat_audio.bite||!combat_audio.explosion||!combat_audio.hit||!combat_audio.beep||!combat_audio.power||!combat_audio.buy||!craft_click||!craft_buzz){printf("ZC_COMBAT_AUDIO_FAIL %d\n",audio_rc);return 1;}
    world.sound=combat_sound;world.sound_context=&combat_audio;
    for(int i=0;i<ZC_WSND_COUNT;i++)if(wep_sfx[i])athena_sfx_set_volume(wep_sfx[i],25);
    if(dry_sfx)athena_sfx_set_volume(dry_sfx,50);
    if(pickup_sound)athena_sfx_set_volume(pickup_sound,25);
    if(reload)athena_sfx_set_volume(reload,50);
    if(!shot||!reload)printf("ZC_AUDIO_FAIL %d\n",audio_rc);
    for(int i=0;i<3;i++){char name[64];snprintf(name,sizeof name,"assets/game-over-%d.png",i);game_over_pages[i]=image(name);if(!game_over_pages[i])return 1;}
    generator_image=image("assets/generator.png");upgrade_machine=image("assets/upgrade-machine.png");upgrade_text=image("assets/upgrade-text.png");if(!generator_image||!upgrade_machine||!upgrade_text)return 1;
    weapons_atlas=image("assets/weapons.png");player_biggun=image("assets/player-biggun.png");machines_atlas=image("assets/machines.png");if(!weapons_atlas||!player_biggun||!machines_atlas)return 1;
    player_skins=image("assets/player-skins.png");campaign_atlas=image("assets/campaign-objects.png");if(!player_skins||!campaign_atlas)return 1;
    menu_logo=image("assets/logo.png");menu_bg=image("assets/menu-bg.png");
    ui_buttons=image("assets/ui/buttons.png");ui_overlay_img=image("assets/ui/menu-overlay.png");
    ui_map_icons=image("assets/ui/map-icons.png");ui_crafting_text=image("assets/ui/crafting-text.png");
    ui_slider_bg=image("assets/ui/slider-bg.png");ui_slider_knob=image("assets/ui/slider-knob.png");
    ui_new_record=image("assets/ui/new-record.png");ui_achievements=image("assets/ui/achievements.png");
    ui_box_arrows=image("assets/ui/box-arrows.png");ui_cutscene=image("assets/ui/cutscene-ui.png");
    ui_light_halo=image("assets/ui/light-halo.png");
    ui_level_bar=image("assets/ui/level-bar.png");
    ui_boosters=image("assets/ui/boosters.png");
    lightmap_rt=athena_render_target_create(256,256,GS_PSM_CT32);
    if(lightmap_rt){
        athena_render_target_set_filter(lightmap_rt,GS_FILTER_LINEAR);
        lightmap_img=athena_image_from_render_target(lightmap_rt);
    }
    for(int i=0;i<4;i++){char bpath[64];snprintf(bpath,sizeof bpath,"assets/ui/menu-bg-%d.png",i);ui_menu_bgs[i]=image(bpath);}
    mine_atlas=image("assets/mines.png");if(!mine_atlas)return 1;
    floor_trap_atlas=image("assets/floor-traps.png");if(!floor_trap_atlas)return 1;
    material_boxes=image("assets/material-boxes.png");material_icons=image("assets/materials.png");if(!material_boxes||!material_icons)return 1;
    barrel_image=image("assets/barrel.png");trap_created=image("assets/trap-created.png");if(!barrel_image||!trap_created)return 1;
    game_over_overlay=image("assets/game-over-overlay.png");if(!game_over_overlay)return 1;
    athena_sfx_set_volume(craft_click,50);athena_sfx_set_volume(craft_buzz,30);
    ZCGameOver game_over={0};
    ZCGame game;zc_game_reset(&game);
    if(fixture==1){game.x=960;game.y=768;game.objects.keys=ZC_KEY_BEDROOM;game.objects.picked_keys=ZC_KEY_BEDROOM;game.objects.pending_door=4;}
    if(fixture==2){game.x=2464;game.y=1248;game.objects.pending_door=7;game.objects.code_ready=1;for(int i=0;i<4;i++)game.objects.code[i]=i+1;}
    if(fixture==3){game.x=1120;game.y=960;}
    if(fixture==4){game.reserve=2;for(int id=1;id<=7;id++)zc_world_add_drop(&world,id,game.x-120+(id-1)*40,game.y-60,game.time);zc_world_add_drop(&world,5,game.x+48,game.y,game.time);}
    if(fixture==5){game.x=1376;game.y=1376;zc_game_collect_power(&game,7);zc_world_add(&world,1,6,1344,1472);}
    if(fixture==6){world.left=0;zc_game_collect_power(&game,7);for(int type=0;type<8;type++){zc_world_add(&world,type,12,game.x-168+(type%4)*112,game.y+(type<4?250:-250));}printf("ZC_WARNINGS above=4 below=4\n");fflush(stdout);}
    if(fixture==7){world.left=0;zc_game_collect_power(&game,7);zc_game_collect_power(&game,4);zc_world_add(&world,0,12,game.x,game.y);zc_world_add(&world,1,6,game.x+100,game.y);zc_world_add(&world,1,6,game.x+1600,game.y);}
    if(fixture==8){game.x=1056;game.y=672;game.points=300;world.spawn_timer=3600;zc_game_collect_power(&game,7);}
    if(fixture==9){world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add(&world,0,64,game.x-96,game.y);zc_world_add(&world,5,64,game.x,game.y+64);zc_world_add(&world,4,64,game.x+96,game.y);}
    if(fixture==10){world.spawn_timer=3600;game.time=2;}
    if(fixture==11)world.spawn_timer=3600;
    if(fixture==12){game.x=1728;game.y=1184;world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add(&world,1,6,1728,1152);}
    if(fixture==13){game.x=1056;game.y=672;world.spawn_timer=3600;}
    if(fixture==14){world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add(&world,0,6,1100,608);zc_world_add(&world,5,6,1100,608);}
    if(fixture==15){int checkpoint=zc_save(&game);printf("ZC_DEATH_CHECKPOINT result=%d\n",checkpoint);int rc=zc_save_session(&game,&world);printf("ZC_DEATH_SAVE result=%d\n",rc);world.spawn_timer=3600;game.time=2;game.hp=1;zc_game_collect_power(&game,7);}
    if(fixture==16){world.spawn_timer=3600;game.magazine=0;game.reloading=1;}
    if(fixture==17){world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add_barrel(&world,1100,608,1);zc_world_add_barrel(&world,1160,608,1);zc_world_add(&world,5,20,1120,670);}
    if(fixture==18){game.x=1440;game.y=560;world.spawn_timer=3600;world.rng=123;for(int i=0;i<5;i++)world.crafting.materials[i]=1;}
    uint32_t seen_boxes=0;int craft_menu=0,craft_cursor=0,craft_owner=0,pause_owner=0,upgrade_owner=0,mini_owner=0,placement_kind=2,upgrade_menu=0,upgrade_tab=0,upgrade_cursor=0;float trap_x=0,trap_y=0;unsigned craft_selected=0;
    if(fixture==19){game.time=2;world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add_floor_trap(&world,0,game.x-100,game.y+64,1);zc_world_add_floor_trap(&world,1,game.x+100,game.y+64,1);zc_world_add(&world,0,100,game.x-100,game.y+64);zc_world_add(&world,0,100,game.x+100,game.y+64);world.crafting.traps[0]=1;world.crafting.traps[1]=1;}
    if(fixture==20){game.time=2;world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_world_add_mine(&world,&game,game.x+48,game.y,1,1);zc_world_add(&world,0,30,game.x+112,game.y);world.crafting.traps[3]=1;}
    if(fixture==21){game.x=2528;game.y=1312;game.time=2;game.points=5000;world.spawn_timer=3600;world.crafting.discovered=15;zc_world_add_floor_trap(&world,0,432,2752,1);zc_world_add_floor_trap(&world,1,560,2752,1);world.floor_traps[0]->duration=70;world.floor_traps[1]->duration=0;world.floor_traps[1]->destroyed=1;world.floor_traps[1]->timer=game.time;}
    int mine_stage=0;
    int floor_stage=0;
    int barrel_stage=0;
    int reload_hud_stage=0;
    int death_stage=0;
    int gore_stage=0,smoke_stage=0,projectile_stage=0;
    unsigned pistol_seen=0;
    ZCPlayerVisual player_visual,extra_visuals[3];zc_extra_vis=extra_visuals;zc_player_visual_reset(&player_visual,&game);
    ZCGame extra_players[3];
    float extra_cam_x[3]={0},extra_cam_y[3]={0},extra_stairs_fade[3]={0};
    int extra_act_latch[3]={0},extra_sw_latch[3]={0},p1_act_latch=0,p1_sw_latch=0; /* one-frame presses survive frames that run no simulation step */
    int extra_reload[3]={0},player_joined[4]={1,0,0,0},player_skins_sel[4]={0,0,0,0},active_pads[4]={0,1,2,3};
    int num_players=1,boss_scaled=0;
    int go_display_rank=1,go_display_xp=0,go_xp_remaining=0,go_zc_pts=0,go_leveled_count=0;
    float go_flash=0.f,go_levelup_banner=0.f;
    int live_xp_base_rank=1,live_levelup_rank=1;
    float live_levelup_timer=0.f;
    for(int pi=0;pi<3;pi++){zc_game_reset(&extra_players[pi]);zc_player_visual_reset(&extra_visuals[pi],&extra_players[pi]);}
    /* Fixtures 22..27: two real pads (P1 keyboard, P2 numpad in the private PCSX2 profile) in a scripted co-op scene.
     * 22 barrel shot by P2, 23 mutual revive, 24 shared weapon crate, 25/26 time bonus held by P1/P2, 27 individual power-ups. */
    int coop_stage=0;
    if(fixture>=22&&fixture<=28){
        num_players=2;player_joined[1]=1;active_pads[0]=0;active_pads[1]=1;
        world.spawn_timer=3600;world.left=1000; /* no spawns (timer) and no new round, which would auto-revive */
        game.points=5000;extra_players[0].points=5000;
        extra_players[0].x=game.x+40.f;
        if(fixture==22){extra_players[0].x=game.x-96.f;zc_world_add_barrel(&world,game.x+104.f,game.y,1);}
        if(fixture==23){game.hp=0;zc_player_visual_death(&player_visual,0);}
        if(fixture==24){
            ZCWeaponCrate *c=&world.crates[0];game.time=200.f;
            game.x=c->x+16.f;game.y=c->y;extra_players[0].x=c->x+16.f;extra_players[0].y=c->y;
        }
        if(fixture==25||fixture==26){
            extra_players[0].x=game.x-40.f;
            zc_world_add(&world,0,400,900,256);
            zc_world_add_drop(&world,7,fixture==25?game.x+120.f:extra_players[0].x-80.f,game.y,game.time);
        }
        if(fixture==28){game.hp=2;extra_players[0].hp=2;zc_world_add_drop(&world,6,extra_players[0].x+90.f,extra_players[0].y,game.time);}
        if(fixture==27){
            zc_world_add_drop(&world,6,game.x,game.y,game.time);
            for(int id=2;id<=4;id++)zc_world_add_drop(&world,id,extra_players[0].x,extra_players[0].y,game.time);
        }
        camera_x=game.x+16-150.f;camera_y=zc_map_height()*32-game.y-16-180.f;
        for(int pi=0;pi<3;pi++){extra_cam_x[pi]=extra_players[pi].x+16-150.f;extra_cam_y[pi]=zc_map_height()*32-extra_players[pi].y-16-180.f;}
        zc_player_visual_reset(&extra_visuals[0],&extra_players[0]);
        if(fixture!=23)zc_player_visual_reset(&player_visual,&game);
        printf("ZC_COOP_READY scenario=%d p1=(%.0f,%.0f) p2=(%.0f,%.0f)\n",fixture,game.x,game.y,extra_players[0].x,extra_players[0].y);fflush(stdout);
    }
    ZCCutsceneState cutscene;zc_cutscene_reset(&cutscene,ZC_MAP_HOUSE);
    int last_player_body=-2,char_tab=0,char_cursor=0,skin_cursor=0,ach_page=0,show_fps=0;
    camera_x=game.x+16-300;camera_y=zc_map_height()*32-game.y-16-180;
    AthenaLoopClock clock;athena_loop_clock_reset(&clock,.25f);
    ZCKeyMinigame key_game={0};ZCLockMinigame lock_game={0};ZCBookshelfMinigame book_game={0};int mini_type=0;float pointer_x=399,pointer_y=82;
    int screen_mode=(fixture==0)?1:0; /* 0=play, 1=main menu, 2=difficulty, 3=stats, 4=settings, 5=help, 6=map select, 7=character, 8=achievements, 9=select players */
    int menu_cursor=0,map_cursor=0,diff_cursor=1,settings_cursor=0,menu_err=0,menu_frames=0,match_recorded=0,new_record=0;
    ZCDifficulty active_diff=ZC_NORMAL;
    int damage_stage=0,fixture_freeze=fixture==16||fixture==19||fixture==20,traversal_stage=0,audio_stage=0,paused=0,cursor=0,message=0,frames=0,reload_pending=0,last_round=1;float message_time=0,stairs_fade=0,last_stairs_timer=0,wave_banner_timer=0;
    for(;;){
        float dt=athena_loop_clock_tick(&clock);athena_gamepad_core_update();int was_paused=paused,restarted=0;
        ui_anim_time+=dt;
        if(screen_mode!=0){
            athena_view_set_clip(0,0,640,448);
            if(music_menu&&music_state!=3){athena_sound_stream_play(music_menu,200);music_state=3;}
            clearScreen(athena_color_new(0,0,0,128));
            ui_draw_scrolling_bg(dt);
            if(screen_mode==1){
                const char *opts[]={"Play","Continue","Character","Achievements","Statistics","Settings","Controls"};
                /* Spatial 2D menu navigation matching on-screen button layout:
                 *       [0: Play]
                 *     [1: Continue]
                 * [2: Char] [3: Ach] [4: Stats]
                 *    [5: Settings] [6: Controls] */
                static const int nav_up[7]   ={5,0,1,1,1,2,4};
                static const int nav_down[7] ={1,3,5,5,6,0,0};
                static const int nav_left[7] ={0,1,4,2,3,6,5};
                static const int nav_right[7]={0,1,3,4,2,6,5};
                if(athena_gamepad_core_just_pressed(0,PAD_UP)){menu_cursor=nav_up[menu_cursor];athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_DOWN)){menu_cursor=nav_down[menu_cursor];athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_LEFT)){int nxt=nav_left[menu_cursor];if(nxt!=menu_cursor){menu_cursor=nxt;athena_sfx_play(craft_click,-1);}}
                if(athena_gamepad_core_just_pressed(0,PAD_RIGHT)){int nxt=nav_right[menu_cursor];if(nxt!=menu_cursor){menu_cursor=nxt;athena_sfx_play(craft_click,-1);}}
                if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                    athena_sfx_play(craft_click,-1);menu_err=0;
                    if(menu_cursor==0){screen_mode=6;map_cursor=0;}
                    else if(menu_cursor==1){
                        num_players=1;player_joined[0]=1;player_joined[1]=player_joined[2]=player_joined[3]=0;
                        zc_map_select(ZC_MAP_HOUSE);
                        if(pages[0])athena_image_destroy(pages[0]);
                        pages[0]=image(zc_map_atlas_path(ZC_MAP_HOUSE));
                        int rc=zc_load_session(&game,&world);
                        if(rc>=0){
                            if(world.map_id!=ZC_MAP_HOUSE){
                                zc_map_select(world.map_id);
                                if(pages[0])athena_image_destroy(pages[0]);
                                pages[0]=image(zc_map_atlas_path(world.map_id));
                            }
                            zc_damage_numbers_clear(&numbers);zc_shot_effects_clear(&shot_effects);zc_player_visual_reset(&player_visual,&game);zc_game_over_reset(&game_over);
                            zc_cutscene_reset(&cutscene,world.map_id);
                    bob_tile_hidden=0;
                    live_xp_base_rank=profile.rank>0?(int)profile.rank:1;
                    live_levelup_timer=0.f;
                            camera_x=game.x+16-300;camera_y=zc_map_height()*32-game.y-16-180;active_diff=world.difficulty;last_round=world.round;match_recorded=0;screen_mode=0;frames=0;
                        }else{menu_err=1;athena_sfx_play(craft_buzz,-1);}
                    }
                    else if(menu_cursor==2){screen_mode=7;char_tab=0;char_cursor=0;skin_cursor=profile.selected_skin;}
                    else if(menu_cursor==3){screen_mode=8;ach_page=0;}
                    else if(menu_cursor==4)screen_mode=3;
                    else if(menu_cursor==5){screen_mode=4;settings_cursor=0;}
                    else if(menu_cursor==6)screen_mode=5;
                }
                if(menu_logo)athena_image_draw(menu_logo,70,28,500,66,0,0,512,64,0,white);
                ui_button(185,120,270,48,opts[0],23,menu_cursor==0);
                ui_button(185,180,270,42,opts[1],19,menu_cursor==1);
                ui_button(50,240,172,42,opts[2],16,menu_cursor==2);
                ui_button(234,240,172,42,opts[3],15,menu_cursor==3);
                ui_button(418,240,172,42,opts[4],16,menu_cursor==4);
                ui_button(134,300,176,44,"",16,menu_cursor==5);
                if(ui_buttons)athena_image_draw(ui_buttons,148,310,24,24,menu_cursor==5?35:1,21,menu_cursor==5?67:33,53,0,white);
                text_color(184,313,opts[5],18,menu_cursor==5?athena_color_new(255,235,120,128):white);
                ui_button(330,300,176,44,opts[6],18,menu_cursor==6);
                if(menu_err)text_center(320,362,"No valid saved game found",15,athena_color_new(255,90,90,128));
                ui_slot(140,394,360,30,0);
                text_center(320,402,"D-Pad: Navigate     X: Select",14,athena_color_new(225,225,225,128));
            }else if(screen_mode==6){
                const char *mnames[]={"House","Laboratory","Plane","Casino"};
                const char *msubs[]={"Classic survival","Secret research","Mid-air crisis","High stakes"};
                const int mrect[4][4]={{0,0,179,80},{179,0,165,77},{344,0,164,77},{0,80,179,80}};
                if(athena_gamepad_core_just_pressed(0,PAD_UP)||athena_gamepad_core_just_pressed(0,PAD_DOWN)){map_cursor^=2;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_LEFT)||athena_gamepad_core_just_pressed(0,PAD_RIGHT)){map_cursor^=1;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)){screen_mode=1;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                    player_skins_sel[0]=profile.selected_skin;
                    player_joined[0]=1;
                    for(int p=1;p<4;p++)player_joined[p]=0;
                    num_players=1;
                    screen_mode=9;athena_sfx_play(craft_click,-1);
                }
                ui_draw_overlay();
                text_center(320,24,"Select Map",26,athena_color_new(255,235,120,128));
                for(int i=0;i<4;i++){
                    int col=i&1,row=i>>1;
                    float cx=38.f+col*294.f,cy=74.f+row*148.f;
                    int sel=(map_cursor==i);
                    ui_card(cx,cy,270.f,132.f,sel);
                    if(ui_map_icons){
                        int u=mrect[i][0],v=mrect[i][1],w=mrect[i][2],h=mrect[i][3];
                        athena_image_draw(ui_map_icons,cx+12.f,cy+28.f,124.f,58.f,u,v,u+w,v+h,0,white);
                    }
                    Color tc=sel?athena_color_new(255,235,120,128):white;
                    text_color(cx+144.f,cy+28.f,mnames[i],18,tc);
                    text_color(cx+144.f,cy+56.f,msubs[i],12,athena_color_new(200,200,200,128));
                    if(profile.boss_defeated_maps&(1u<<i))text_color(cx+144.f,cy+84.f,"Cleared!",13,athena_color_new(110,245,120,128));
                }
                ui_button(38,384,120,36,"O: Back",14,0);
                ui_button(410,384,192,36,"X: Select Players",14,1);
            }else if(screen_mode==9){
                /* Select Players (1P..4P strictly based on physically connected controllers / Multitap) */
                int connected_cnt=0;
                for(int p=0;p<4;p++){
                    int conn=athena_gamepad_core_connected(p);
                    if(conn)connected_cnt++;
                    else if(p>0)player_joined[p]=0;
                }
                int has_mtap=athena_gamepad_core_multitap(0)||athena_gamepad_core_multitap(1);
                /* Per-controller skin cycle & join/leave */
                for(int p=0;p<4;p++){
                    if(!athena_gamepad_core_connected(p))continue;
                    if(p>0&&athena_gamepad_core_just_pressed(p,PAD_CROSS)){
                        player_joined[p]=!player_joined[p];
                        athena_sfx_play(craft_click,-1);
                    }
                    if(p>0&&athena_gamepad_core_just_pressed(p,PAD_CIRCLE)&&player_joined[p]){
                        player_joined[p]=0;athena_sfx_play(craft_click,-1);
                    }
                    if(athena_gamepad_core_just_pressed(p,PAD_LEFT)){
                        int sk=player_skins_sel[p];
                        for(int t=0;t<ZC_SKIN_COUNT;t++){sk=(sk+ZC_SKIN_COUNT-1)%ZC_SKIN_COUNT;if(profile.unlocked_skins&(1u<<sk))break;}
                        player_skins_sel[p]=sk;athena_sfx_play(craft_click,-1);
                    }
                    if(athena_gamepad_core_just_pressed(p,PAD_RIGHT)){
                        int sk=player_skins_sel[p];
                        for(int t=0;t<ZC_SKIN_COUNT;t++){sk=(sk+1)%ZC_SKIN_COUNT;if(profile.unlocked_skins&(1u<<sk))break;}
                        player_skins_sel[p]=sk;athena_sfx_play(craft_click,-1);
                    }
                }
                /* Count active connected players and build pad mapping */
                int active_cnt=0;
                active_pads[active_cnt++]=0;
                for(int p=1;p<4;p++)if(player_joined[p]&&athena_gamepad_core_connected(p))active_pads[active_cnt++]=p;
                num_players=active_cnt;
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)){screen_mode=6;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CROSS)||athena_gamepad_core_just_pressed(0,PAD_START)){
                    profile.selected_skin=player_skins_sel[0];
                    profile.selected_skin_p2=player_skins_sel[1];
                    screen_mode=2;diff_cursor=1;athena_sfx_play(craft_click,-1);
                }
                ui_draw_overlay();
                char hdr[80];snprintf(hdr,sizeof hdr,"Select Players  (%dP)%s",num_players,has_mtap?"  [Multitap]":"");
                text_center(320,18,hdr,24,athena_color_new(255,235,120,128));
                char sub[80];snprintf(sub,sizeof sub,"Controllers Connected: %d   |   P2-P4: X to Join   Left/Right: Skin",connected_cnt);
                text_center(320,50,sub,12,athena_color_new(205,205,205,128));
                for(int p=0;p<4;p++){
                    int col=p&1,row=p>>1;
                    float cx=38.f+col*294.f,cy=76.f+row*148.f;
                    int conn=athena_gamepad_core_connected(p);
                    int active=(p==0||(conn&&player_joined[p]));
                    ui_card(cx,cy,270.f,134.f,active);
                    char pl[48];
                    int port=athena_gamepad_core_port(p),slot=athena_gamepad_core_slot(p);
                    if(conn&&port>=0)snprintf(pl,sizeof pl,"P%d  (Port %d-%d)",p+1,port+1,slot+1);
                    else if(conn)snprintf(pl,sizeof pl,"P%d  (USB/BT)",p+1);
                    else snprintf(pl,sizeof pl,"P%d  (No Pad)",p+1);
                    text_color(cx+14.f,cy+12.f,pl,15,active?athena_color_new(255,235,120,128):athena_color_new(150,150,150,128));
                    int sk=player_skins_sel[p];
                    if(sk==0)athena_image_draw(entities,cx+26.f,cy+44.f,52.f,52.f,0,0,32,32,0,active?white:athena_color_new(80,80,80,100));
                    else athena_image_draw(player_skins,cx+26.f,cy+44.f,52.f,52.f,(sk%8)*32,(sk/8)*32,(sk%8)*32+32,(sk/8)*32+32,0,active?white:athena_color_new(80,80,80,100));
                    text_color(cx+92.f,cy+46.f,zc_skin_name(sk),15,active?white:athena_color_new(130,130,130,128));
                    if(active)text_color(cx+92.f,cy+74.f,"READY!",16,athena_color_new(110,245,120,128));
                    else if(conn)text_color(cx+92.f,cy+74.f,"Press X to Join",13,athena_color_new(255,235,120,128));
                    else text_color(cx+92.f,cy+74.f,"Connect Pad",13,athena_color_new(140,140,140,128));
                }
                ui_button(38,384,120,36,"O: Back",14,0);
                char nb[48];snprintf(nb,sizeof nb,"X: Continue (%dP)",num_players);
                ui_button(402,384,200,36,nb,14,1);
            }else if(screen_mode==2){
                const char *diffs[]={"Easy","Normal","Hard"};
                const char *dsub[]={"More HP","Original","Brutal"};
                const int bests[3]={(int)profile.best_wave_easy,(int)profile.best_wave_normal,(int)profile.best_wave_hard};
                if(athena_gamepad_core_just_pressed(0,PAD_LEFT)){diff_cursor=(diff_cursor+2)%3;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_RIGHT)){diff_cursor=(diff_cursor+1)%3;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)){screen_mode=9;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                    athena_sfx_play(craft_click,-1);
                    active_diff=diff_cursor==0?ZC_EASY:diff_cursor==2?ZC_HARD:ZC_NORMAL;
                    if(!zc_map_select(map_cursor))zc_map_select(ZC_MAP_HOUSE);
                    if(pages[0])athena_image_destroy(pages[0]);
                    pages[0]=image(zc_map_atlas_path(zc_map_id()));if(!pages[0])return 1;
                    zc_damage_numbers_clear(&numbers);zc_shot_effects_clear(&shot_effects);
                    zc_game_reset(&game);zc_player_visual_reset(&player_visual,&game);zc_game_over_reset(&game_over);
                    const float sp_off[3][2]={{36.f,0.f},{-36.f,0.f},{0.f,36.f}};
                    for(int pi=0;pi<3;pi++){
                        zc_game_reset(&extra_players[pi]);
                        extra_players[pi].x+=sp_off[pi][0];extra_players[pi].y+=sp_off[pi][1];
                        zc_player_visual_reset(&extra_visuals[pi],&extra_players[pi]);
                        extra_reload[pi]=0;
                    }
                    zc_world_destroy(&world);if(!zc_world_init(&world,active_diff,(uint32_t)clock.last))return 1;
                    world.crafting.discovered|=profile.discovered_traps;
                    /* Apply permanent menu upgrades at match start */
                    int start_arm=profile.perm_health>=4?2:(profile.perm_health>=2?1:0);
                    int start_spd=profile.skill_speed>=5?1:0;
                    game.power.armor=start_arm;game.power.speed_level=start_spd;
                    for(int pi=0;pi<3;pi++){extra_players[pi].power.armor=start_arm;extra_players[pi].power.speed_level=start_spd;}
                    if(num_players>1){
                        world.left=(world.left*(num_players+1))/2;
                        if(zc_profile_unlock_achievement(&profile,42)){ach_toast_id=42;ach_toast_timer=3.5f;zc_profile_save(&profile);}
                    }
                    boss_scaled=0;
                    zc_cutscene_reset(&cutscene,world.map_id);
                    bob_tile_hidden=0;
                    live_xp_base_rank=profile.rank>0?(int)profile.rank:1;
                    live_levelup_timer=0.f;
                    float cx_off=num_players==1?300.f:(num_players==2?150.f:210.f);
                    float cy_off=num_players<=2?180.f:130.f;
                    camera_x=game.x+16-cx_off;camera_y=zc_map_height()*32-game.y-16-cy_off;
                    for(int pi=0;pi<3;pi++){
                        extra_cam_x[pi]=extra_players[pi].x+16-cx_off;
                        extra_cam_y[pi]=zc_map_height()*32-extra_players[pi].y-16-cy_off;
                    }
                    last_round=1;match_recorded=0;new_record=0;screen_mode=0;frames=0;
                }
                ui_draw_overlay();
                text_center(320,28,"Select Difficulty",26,athena_color_new(255,235,120,128));
                char mlbl[64];snprintf(mlbl,sizeof mlbl,"Map: %s   (%dP %s)",zc_map_name(map_cursor),num_players,num_players>1?"Split-Screen":"Solo");
                text_center(320,66,mlbl,16,athena_color_new(210,210,210,128));
                for(int i=0;i<3;i++){
                    float cx=44.f+i*190.f,cy=112.f;
                    int sel=(diff_cursor==i);
                    ui_card(cx,cy,174.f,220.f,sel);
                    Color tc=sel?athena_color_new(255,235,120,128):white;
                    text_center(cx+87.f,cy+36.f,diffs[i],24,tc);
                    text_center(cx+87.f,cy+88.f,dsub[i],16,athena_color_new(200,200,200,128));
                    char bw[32];snprintf(bw,sizeof bw,"Best: Wave %d",bests[i]);
                    text_center(cx+87.f,cy+154.f,bw,15,athena_color_new(170,220,255,128));
                }
                ui_button(44,382,120,36,"O: Back",15,0);
                char sl[48];snprintf(sl,sizeof sl,"X: Start %s",zc_map_name(map_cursor));
                ui_button(416,382,180,36,sl,15,1);
            }else if(screen_mode==7){
                int held_l=athena_gamepad_core_pressed(0,PAD_LEFT),held_r=athena_gamepad_core_pressed(0,PAD_RIGHT);
                if(athena_gamepad_core_just_pressed(0,PAD_L1)){char_tab=(char_tab+2)%3;char_cursor=0;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_R1)){char_tab=(char_tab+1)%3;char_cursor=0;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)){zc_profile_save(&profile);screen_mode=1;athena_sfx_play(craft_click,-1);}
                if(char_tab==0){
                    if(athena_gamepad_core_just_pressed(0,PAD_LEFT)){skin_cursor=(skin_cursor+ZC_SKIN_COUNT-1)%ZC_SKIN_COUNT;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_RIGHT)){skin_cursor=(skin_cursor+1)%ZC_SKIN_COUNT;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                        if(zc_profile_buy_skin(&profile,skin_cursor)){zc_profile_save(&profile);athena_sfx_play(craft_click,-1);}
                        else athena_sfx_play(craft_buzz,-1);
                    }
                }else if(char_tab==1){
                    if(athena_gamepad_core_just_pressed(0,PAD_UP)){char_cursor=(char_cursor+3)%4;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_DOWN)){char_cursor=(char_cursor+1)%4;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                        if(zc_profile_spend_skill(&profile,char_cursor)){zc_profile_save(&profile);athena_sfx_play(craft_click,-1);}
                        else athena_sfx_play(craft_buzz,-1);
                    }
                }else{
                    if(athena_gamepad_core_just_pressed(0,PAD_UP)){char_cursor=(char_cursor+2)%3;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_DOWN)){char_cursor=(char_cursor+1)%3;athena_sfx_play(craft_click,-1);}
                    if(athena_gamepad_core_just_pressed(0,PAD_CROSS)){
                        if(zc_profile_buy_perm_upgrade(&profile,char_cursor)){zc_profile_save(&profile);athena_sfx_play(craft_click,-1);}
                        else athena_sfx_play(craft_buzz,-1);
                    }
                }
                ui_draw_overlay();
                text_center(320,20,"Character & Upgrades",24,athena_color_new(255,235,120,128));
                ui_button(50,58,150,34,"Skins",15,char_tab==0);
                ui_button(210,58,150,34,"Skill Points",15,char_tab==1);
                ui_button(370,58,150,34,"Upgrades",15,char_tab==2);
                char zcp[32];snprintf(zcp,sizeof zcp,"%d Pts",(int)profile.zc_points);
                ui_slot(528,58,82,34,0);text_center(569,66,zcp,13,athena_color_new(255,235,120,128));
                if(char_tab==0){
                    int sk=skin_cursor,owned=(profile.unlocked_skins&(1u<<sk))!=0,eq=(profile.selected_skin==sk);
                    ui_card(228,112,184,174,eq);
                    if(sk==0)athena_image_draw(entities,280,148,80,80,0,0,32,32,0,white);
                    else athena_image_draw(player_skins,280,148,80,80,(sk%8)*32,(sk/8)*32,(sk%8)*32+32,(sk/8)*32+32,0,owned?white:athena_color_new(70,70,70,115));
                    if(ui_buttons){
                        athena_image_draw(ui_buttons,158,176,48,48,held_l?69:1,held_l?37:3,held_l?85:17,held_l?53:19,0,white);
                        athena_image_draw(ui_buttons,434,176,48,48,held_r?87:19,held_r?37:3,held_r?103:35,held_r?53:19,0,white);
                    }
                    char skb[64];snprintf(skb,sizeof skb,"%s  (%d / 28)",zc_skin_name(sk),sk+1);
                    text_center(320,248,skb,15,white);
                    ui_slot(160,302,320,38,eq||owned);
                    if(eq)text_center(320,312,"Equipped",17,athena_color_new(110,245,120,128));
                    else if(owned)text_center(320,312,"Owned  -  X: Equip",16,athena_color_new(255,235,120,128));
                    else{snprintf(skb,sizeof skb,"Locked  -  X: Unlock (%d Pts)",zc_skin_cost(sk));text_center(320,312,skb,15,athena_color_new(255,150,120,128));}
                }else if(char_tab==1){
                    char spb[64];snprintf(spb,sizeof spb,"Available Skill Points: %d   (Rank %d)",(int)profile.skill_points,(int)profile.rank);
                    text_center(320,108,spb,16,athena_color_new(170,220,255,128));
                    const char *snames[4]={"Damage","Point Gain","Speed","Luck"};
                    const int svals[4]={(int)profile.skill_damage,(int)profile.skill_point_gain,(int)profile.skill_speed,(int)profile.skill_luck};
                    for(int i=0;i<4;i++){
                        float ry=142.f+i*56.f;
                        int sel=(char_cursor==i);
                        ui_card(74,ry,492,48,sel);
                        text_color(94,ry+14,snames[i],17,sel?athena_color_new(255,235,120,128):white);
                        for(int p=0;p<ZC_SKILL_MAX;p++){
                            draw_sprite(248+p*22,ry+18,16,12,p<svals[i]?athena_color_new(110,245,120,128):athena_color_new(60,60,65,110));
                        }
                        char vb[16];snprintf(vb,sizeof vb,"%d / 10",svals[i]);
                        text_color(486,ry+15,vb,15,white);
                    }
                }else{
                    const char *unames[3]={"Weapon Upgrade","Luck Upgrade","Health Kit"};
                    const char *udesc[3]={"+Damage bonus per level","+Power-up drop chance","Start match with Armor"};
                    const int uvals[3]={(int)profile.perm_weapon,(int)profile.perm_luck,(int)profile.perm_health};
                    for(int i=0;i<3;i++){
                        float ry=118.f+i*82.f;
                        int sel=(char_cursor==i);
                        ui_card(66,ry,508,70,sel);
                        text_color(86,ry+12,unames[i],18,sel?athena_color_new(255,235,120,128):white);
                        text_color(86,ry+38,udesc[i],13,athena_color_new(200,200,200,128));
                        for(int p=0;p<ZC_PERM_UPGRADE_MAX;p++){
                            draw_sprite(320+p*24,ry+26,18,14,p<uvals[i]?athena_color_new(110,245,120,128):athena_color_new(60,60,65,110));
                        }
                        if(uvals[i]>=ZC_PERM_UPGRADE_MAX)text_color(474,ry+24,"MAX",17,athena_color_new(110,245,120,128));
                        else{char cb[24];snprintf(cb,sizeof cb,"%d Pts",zc_profile_perm_upgrade_cost(uvals[i]));text_color(462,ry+24,cb,16,athena_color_new(255,235,120,128));}
                    }
                }
                ui_slot(50,384,540,36,0);
                text_center(320,394,"L1/R1: Switch Tab   X: Buy / Equip   O: Save & Back",13,white);
            }else if(screen_mode==8){
                if(athena_gamepad_core_just_pressed(0,PAD_LEFT)||athena_gamepad_core_just_pressed(0,PAD_L1)){ach_page=(ach_page+3)%4;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_RIGHT)||athena_gamepad_core_just_pressed(0,PAD_R1)){ach_page=(ach_page+1)%4;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)||athena_gamepad_core_just_pressed(0,PAD_CROSS)){screen_mode=1;athena_sfx_play(craft_click,-1);}
                ui_draw_overlay();
                int unlocked=zc_profile_achievement_count(&profile);
                char ah[64];snprintf(ah,sizeof ah,"Achievements  (%d / %d)   Page %d/4",unlocked,ZC_ACHIEVEMENT_COUNT,ach_page+1);
                text_center(320,20,ah,21,athena_color_new(255,235,120,128));
                int base=ach_page*14;
                for(int slot=0;slot<14;slot++){
                    int idx=base+slot;
                    if(idx>=ZC_ACHIEVEMENT_COUNT)break;
                    int col=slot>=7?1:0,row=slot%7;
                    float sx=34.f+col*292.f,sy=58.f+row*44.f;
                    int got=(profile.achievements&(1ull<<idx))!=0;
                    const ZCAchievementDef *ad=&zc_achievements[idx];
                    ui_slot(sx,sy,280.f,38.f,got);
                    if(ui_achievements){
                        Color ic=got?white:athena_color_new(55,55,55,95);
                        athena_image_draw(ui_achievements,sx+6.f,sy+5.f,28.f,28.f,(float)ad->u,(float)ad->v,(float)(ad->u+32),(float)(ad->v+32),0,ic);
                    }
                    text_color(sx+40.f,sy+5.f,ad->name,12,got?athena_color_new(255,235,120,128):athena_color_new(170,170,170,128));
                    text_color(sx+40.f,sy+21.f,ad->desc,10,athena_color_new(190,190,190,128));
                }
                if(ui_buttons){
                    athena_image_draw(ui_buttons,166,384,32,32,1,3,17,19,0,white);
                    athena_image_draw(ui_buttons,442,384,32,32,19,3,35,19,0,white);
                }
                ui_button(230,382,180,36,"O: Back",15,1);
            }else if(screen_mode==3){
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)||athena_gamepad_core_just_pressed(0,PAD_CROSS)){screen_mode=1;athena_sfx_play(craft_click,-1);}
                ui_draw_overlay();
                text_center(320,24,"Statistics",26,athena_color_new(255,235,120,128));
                ui_card(66,74,508,286,0);
                char sb[96];
                snprintf(sb,sizeof sb,"Rank %d    XP %d    ZC Points: %d",(int)profile.rank,(int)profile.xp,(int)profile.zc_points);
                text_center(320,98,sb,18,athena_color_new(255,235,120,128));
                snprintf(sb,sizeof sb,"Best Wave   Easy: %d   Normal: %d   Hard: %d",(int)profile.best_wave_easy,(int)profile.best_wave_normal,(int)profile.best_wave_hard);
                text_center(320,142,sb,16,white);
                snprintf(sb,sizeof sb,"Total Kills: %d     Games Played: %d",(int)profile.total_kills,(int)profile.total_games);
                text_center(320,180,sb,16,white);
                snprintf(sb,sizeof sb,"Achievements: %d / %d     Skins: %d / 28",zc_profile_achievement_count(&profile),ZC_ACHIEVEMENT_COUNT,__builtin_popcount(profile.unlocked_skins));
                text_center(320,218,sb,15,athena_color_new(170,220,255,128));
                text_center(320,258,"Campaign Maps Cleared",16,athena_color_new(200,200,200,128));
                const char *mn[4]={"House","Lab","Plane","Casino"};
                for(int i=0;i<4;i++){
                    int cl=(profile.boss_defeated_maps&(1u<<i))!=0;
                    ui_slot(96.f+i*114.f,290.f,104.f,40.f,cl);
                    text_center(148.f+i*114.f,302.f,mn[i],15,cl?athena_color_new(110,245,120,128):athena_color_new(140,140,140,128));
                }
                ui_button(240,382,160,36,"O: Back",15,1);
            }else if(screen_mode==4){
                if(athena_gamepad_core_just_pressed(0,PAD_UP)||athena_gamepad_core_just_pressed(0,PAD_DOWN)){settings_cursor=(settings_cursor+1)%2;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(0,PAD_LEFT)){
                    if(settings_cursor==0){profile.music_volume-=10;if(profile.music_volume<0)profile.music_volume=0;athena_sound_set_volume(profile.music_volume);}
                    else{profile.sfx_volume-=10;if(profile.sfx_volume<0)profile.sfx_volume=0;}
                    athena_sfx_play(craft_click,-1);
                }
                if(athena_gamepad_core_just_pressed(0,PAD_RIGHT)){
                    if(settings_cursor==0){profile.music_volume+=10;if(profile.music_volume>100)profile.music_volume=100;athena_sound_set_volume(profile.music_volume);}
                    else{profile.sfx_volume+=10;if(profile.sfx_volume>100)profile.sfx_volume=100;}
                    athena_sfx_play(craft_click,-1);
                }
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)||athena_gamepad_core_just_pressed(0,PAD_CROSS)){zc_profile_save(&profile);screen_mode=1;athena_sfx_play(craft_click,-1);}
                ui_draw_overlay();
                text_center(320,26,"Settings",26,athena_color_new(255,235,120,128));
                const char *slabels[2]={"Music Volume","SFX Volume"};
                const int svals[2]={(int)profile.music_volume,(int)profile.sfx_volume};
                for(int i=0;i<2;i++){
                    float ry=78.f+i*92.f;
                    int sel=(settings_cursor==i);
                    ui_card(72,ry,496,86,sel);
                    if(ui_buttons){
                        int muted=(svals[i]==0);
                        athena_image_draw(ui_buttons,92,ry+27,40,40,muted?73:55,1,muted?89:71,17,0,white);
                    }
                    text_color(148,ry+14,slabels[i],18,sel?athena_color_new(255,235,120,128):white);
                    ui_draw_slider(148,ry+46,316,32,svals[i],sel);
                    char vb[16];snprintf(vb,sizeof vb,"%d%%",svals[i]);
                    text_color(480,ry+52,vb,18,white);
                }
                ui_slot(72,268,496,28,0);
                text_center(320,275,"Left / Right: Adjust",14,athena_color_new(210,210,210,128));
                ui_button(220,382,200,36,"X / O: Save & Back",15,1);
            }else if(screen_mode==5){
                if(athena_gamepad_core_just_pressed(0,PAD_CIRCLE)||athena_gamepad_core_just_pressed(0,PAD_CROSS)){screen_mode=1;athena_sfx_play(craft_click,-1);}
                ui_draw_overlay();
                text_center(320,24,"PS2 Controls",26,athena_color_new(255,235,120,128));
                ui_card(60,72,520,290,0);
                const char *btns[8]={"Left Stick / D-Pad","Right Stick / R1","Square","L1 / Triangle","Cross (X)","SELECT","START","Controller 2"};
                const char *acts[8]={"Move & Face Direction","360 Aim & Auto-Shoot","Reload","Switch Weapon","Interact / Buy / Revive","Crafting & Place Traps","Pause & Save / Load","Player 2 (2P Split-Screen)"};
                for(int i=0;i<8;i++){
                    float ry=88.f+i*33.f;
                    text_color(84,ry,btns[i],15,athena_color_new(255,235,120,128));
                    text_color(304,ry,acts[i],15,white);
                }
                ui_button(240,382,160,36,"O: Back",15,1);
            }
            flipScreen();
            if(++menu_frames==30){printf("ZC_MENU_READY\n");fflush(stdout);}
            continue;
        }
        int any_go_circle=0,any_go_cross=0;
        if(!paused&&game_over.active&&game_over.time>=5.25f){
            for(int p=0;p<num_players;p++){
                if(athena_gamepad_core_just_pressed(active_pads[p],PAD_CIRCLE))any_go_circle=1;
                if(athena_gamepad_core_just_pressed(active_pads[p],PAD_CROSS))any_go_cross=1;
            }
        }
        if(any_go_circle&&fixture==0){
            screen_mode=1;menu_cursor=0;menu_frames=0;continue;
        }
        if(any_go_cross){
            zc_damage_numbers_clear(&numbers);zc_shot_effects_clear(&shot_effects);
            zc_game_reset(&game);zc_player_visual_reset(&player_visual,&game);zc_game_over_reset(&game_over);
            const float sp_off[3][2]={{36.f,0.f},{-36.f,0.f},{0.f,36.f}};
            int start_arm=profile.perm_health>=4?2:(profile.perm_health>=2?1:0);
            int start_spd=profile.skill_speed>=5?1:0;
            game.power.armor=start_arm;game.power.speed_level=start_spd;
            float cx_off_r=num_players==1?300.f:(num_players==2?150.f:210.f);
            float cy_off_r=num_players<=2?180.f:130.f;
            for(int pi=0;pi<3;pi++){
                zc_game_reset(&extra_players[pi]);
                extra_players[pi].x+=sp_off[pi][0];extra_players[pi].y+=sp_off[pi][1];
                extra_players[pi].power.armor=start_arm;extra_players[pi].power.speed_level=start_spd;
                zc_player_visual_reset(&extra_visuals[pi],&extra_players[pi]);
                extra_cam_x[pi]=extra_players[pi].x+16-cx_off_r;
                extra_cam_y[pi]=zc_map_height()*32-extra_players[pi].y-16-cy_off_r;
                extra_reload[pi]=0;
            }
            zc_world_destroy(&world);if(!zc_world_init(&world,active_diff,(uint32_t)clock.last))return 1;
            world.crafting.discovered|=profile.discovered_traps;
            if(num_players>1)world.left=(world.left*(num_players+1))/2;
            boss_scaled=0;zc_cutscene_reset(&cutscene,world.map_id);bob_tile_hidden=0;
            camera_x=game.x+16-cx_off_r;camera_y=zc_map_height()*32-game.y-16-cy_off_r;reload_pending=0;message_time=0;restarted=1;last_round=1;match_recorded=0;new_record=0;
            printf("ZC_TRY_AGAIN hp=%d round=%d points=%d\n",game.hp,world.round,game.points);fflush(stdout);
        }
        if(!upgrade_menu&&!craft_menu&&!key_game.active){
            if(!paused){
                for(int p=0;p<num_players;p++){
                    if(athena_gamepad_core_just_pressed(active_pads[p],PAD_START)){
                        paused=1;pause_owner=p;cursor=0;athena_sfx_play(craft_click,-1);break;
                    }
                }
            }else if(athena_gamepad_core_just_pressed(active_pads[pause_owner],PAD_START)){
                paused=0;athena_sfx_play(craft_click,-1);
            }
        }
        if(paused){
            int ppad=active_pads[pause_owner];
            int pitems=fixture==0?5:4;
            if(athena_gamepad_core_just_pressed(ppad,PAD_UP)){cursor=(cursor+pitems-1)%pitems;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(ppad,PAD_DOWN)){cursor=(cursor+1)%pitems;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(ppad,PAD_CIRCLE))paused=0;
            if(athena_gamepad_core_just_pressed(ppad,PAD_CROSS)){
                if(cursor==0)paused=0;
                if(cursor==1||cursor==2){int rc=cursor==1?zc_save_session(&game,&world):zc_load_session(&game,&world);if(cursor==2&&rc>=0){zc_damage_numbers_clear(&numbers);zc_shot_effects_clear(&shot_effects);zc_player_visual_reset(&player_visual,&game);}if(fixture==21&&cursor==2&&rc>=0){printf("ZC_UPGRADE restored levels=%d%d%d%d power=%d gas=%d points=%d nail=%.0f oil=%.0f wreck=%d\n",(int)world.upgrades.level[0],(int)world.upgrades.level[1],(int)world.upgrades.level[2],(int)world.upgrades.level[3],(int)world.upgrades.power,(int)world.crafting.materials[3],game.points,world.floor_traps[0]->duration,world.floor_traps[1]->duration,world.floor_traps[1]->destroyed);}
                if(fixture==20&&cursor==2&&rc>=0){printf("ZC_MINE restored phase=%d exploding=%d hp=%d\n",(int)world.mines->state.phase,(int)world.mines->state.exploding,game.hp);}
                if(fixture==19&&cursor==2&&rc>=0){printf("ZC_FLOOR restored nail=%.0f oil=%.0f oiled=%.1f\n",world.floor_traps[0]->duration,world.floor_traps[1]->duration,world.enemies->next->oil);}
                if(fixture==18&&cursor==2&&rc>=0){printf("ZC_CRAFT restored barrels=%d opened=%u\n",(int)world.crafting.traps[2],(unsigned)world.crafting.opened);}
                if(fixture==17&&cursor==2&&rc>=0){int count=0;for(ZCBarrel *b=world.barrels;b;b=b->next)count++;printf("ZC_BARREL restored count=%d hp=%d points=%d\n",count,game.hp,game.points);}
                if(fixture==16&&cursor==2&&rc>=0){ZCReloadHud h=zc_reload_hud(&game);printf("ZC_RELOAD_HUD restored fill=%.2f visible=%d\n",h.fill,h.visible);}
                message=rc<0?rc:cursor;message_time=4;printf("ZC_CARD action=%d result=%d\n",cursor,rc);fflush(stdout);}
                if(cursor==3){
                    zc_damage_numbers_clear(&numbers);zc_shot_effects_clear(&shot_effects);
                    zc_game_reset(&game);zc_player_visual_reset(&player_visual,&game);zc_game_over_reset(&game_over);
                    const float sp_off[3][2]={{36.f,0.f},{-36.f,0.f},{0.f,36.f}};
                    int start_arm=profile.perm_health>=4?2:(profile.perm_health>=2?1:0);
                    int start_spd=profile.skill_speed>=5?1:0;
                    game.power.armor=start_arm;game.power.speed_level=start_spd;
                    float cx_off_r=num_players==1?300.f:(num_players==2?150.f:210.f);
                    float cy_off_r=num_players<=2?180.f:130.f;
                    for(int pi=0;pi<3;pi++){
                        zc_game_reset(&extra_players[pi]);
                        extra_players[pi].x+=sp_off[pi][0];extra_players[pi].y+=sp_off[pi][1];
                        extra_players[pi].power.armor=start_arm;extra_players[pi].power.speed_level=start_spd;
                        zc_player_visual_reset(&extra_visuals[pi],&extra_players[pi]);
                        extra_cam_x[pi]=extra_players[pi].x+16-cx_off_r;
                        extra_cam_y[pi]=zc_map_height()*32-extra_players[pi].y-16-cy_off_r;
                        extra_reload[pi]=0;
                    }
                    zc_world_destroy(&world);if(!zc_world_init(&world,active_diff,(uint32_t)clock.last))return 1;
                    world.crafting.discovered|=profile.discovered_traps;
                    if(num_players>1)world.left=(world.left*(num_players+1))/2;
                    boss_scaled=0;zc_cutscene_reset(&cutscene,world.map_id);bob_tile_hidden=0;
                    camera_x=game.x+16-cx_off_r;camera_y=zc_map_height()*32-game.y-16-cy_off_r;
                    last_round=1;match_recorded=0;paused=0;
                }
                if(cursor==4&&fixture==0){paused=0;screen_mode=1;menu_cursor=0;menu_frames=0;continue;}
            }
        }
        if(!upgrade_menu&&!paused&&!key_game.active){
            if(!craft_menu){
                for(int p=0;p<num_players;p++){
                    ZCGame *cg=(p==0)?&game:&extra_players[p-1];
                    if(cg->hp>0&&athena_gamepad_core_just_pressed(active_pads[p],PAD_SELECT)){
                        craft_menu=1;craft_owner=p;craft_cursor=0;craft_selected=0;athena_sfx_play(craft_click,-1);break;
                    }
                }
            }else if(athena_gamepad_core_just_pressed(active_pads[craft_owner],PAD_SELECT)){
                craft_menu=0;craft_selected=0;athena_sfx_play(craft_click,-1);
            }
        }
        int craft_frame=craft_menu;
        if(craft_menu==1){
            int cpad=active_pads[craft_owner];
            ZCGame *cg=(craft_owner==0)?&game:&extra_players[craft_owner-1];
            if(athena_gamepad_core_just_pressed(cpad,PAD_CIRCLE)){craft_menu=0;craft_selected=0;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(cpad,PAD_UP)){
                craft_cursor=(craft_cursor<5)?6:(craft_cursor==5?2:5);
                athena_sfx_play(craft_click,-1);
            }
            if(athena_gamepad_core_just_pressed(cpad,PAD_DOWN)){
                craft_cursor=(craft_cursor<5)?5:(craft_cursor==5?6:0);
                athena_sfx_play(craft_click,-1);
            }
            if(craft_cursor<5){
                if(athena_gamepad_core_just_pressed(cpad,PAD_LEFT)){craft_cursor=(craft_cursor+4)%5;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(cpad,PAD_RIGHT)){craft_cursor=(craft_cursor+1)%5;athena_sfx_play(craft_click,-1);}
            }
            if(craft_cursor==6){
                if(athena_gamepad_core_just_pressed(cpad,PAD_LEFT)){placement_kind=(placement_kind+3)%4;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(cpad,PAD_RIGHT)){placement_kind=(placement_kind+1)%4;athena_sfx_play(craft_click,-1);}
            }
            if(athena_gamepad_core_just_pressed(cpad,PAD_CROSS)){
                if(craft_cursor<5){if(world.crafting.materials[craft_cursor]>0)craft_selected^=1u<<craft_cursor;}
                else if(craft_cursor==6){if(world.crafting.traps[placement_kind]>0){craft_menu=2;trap_x=cg->x;trap_y=cg->y;}}
                else{int result=zc_crafting_make(&world.crafting,craft_selected);athena_sfx_play(craft_click,-1);if(!result)athena_sfx_play(craft_buzz,-1);craft_selected=0;printf("ZC_CRAFT result=%d barrels=%d\n",result,(int)world.crafting.traps[2]);fflush(stdout);}
            }
        }
        AthenaGamepadStick move=athena_gamepad_core_stick(0,false),aim=athena_gamepad_core_stick(0,true);
        AthenaGamepadDpad dpad=athena_gamepad_core_dpad(0);
        if(dpad.x)move.x=dpad.x;
        if(dpad.y)move.y=dpad.y;
        if(athena_gamepad_core_just_pressed(0,PAD_SQUARE))reload_pending=1;
        ZCInput in={move.x,-move.y,aim.x,-aim.y,athena_gamepad_core_pressed(0,PAD_R1)||fabsf(aim.x)>.3f||fabsf(aim.y)>.3f,0,!upgrade_menu&&!craft_frame&&!restarted&&!was_paused&&!paused&&athena_gamepad_core_just_pressed(0,PAD_CROSS),!upgrade_menu&&!craft_frame&&!paused&&!key_game.active&&(athena_gamepad_core_just_pressed(0,PAD_L1)||(fixture!=21&&athena_gamepad_core_just_pressed(0,PAD_TRIANGLE)))};
        if(fixture==21&&!paused&&athena_gamepad_core_just_pressed(0,PAD_TRIANGLE)){
            if(!world.upgrades.power){world.crafting.materials[3]=1;printf("ZC_GENERATOR supplied=1\n");}
            else if(game.floor!=2){game.x=480;game.y=2784;game.floor=2;camera_x=game.x+16-300;camera_y=zc_map_height()*32-game.y-16-180;printf("ZC_UPGRADE arrived floor=2\n");}
            else{game.points=0;printf("ZC_UPGRADE bankrupt=1\n");}fflush(stdout);
        }
        int upgrade_frame=upgrade_menu;
        if(!paused&&!craft_frame&&!key_game.active&&!upgrade_menu&&world.upgrades.power){
            if(in.action&&game.hp>0&&zc_world_upgrade_in_range(&game)){
                upgrade_menu=1;upgrade_owner=0;upgrade_tab=(fixture==21)?0:1;upgrade_cursor=0;game.objects.boss_door_locked=1;in.action=0;printf("ZC_UPGRADE open=1 boss_locked=%d\n",game.objects.boss_door_locked);fflush(stdout);
            }else if(num_players>1){
                for(int pi=0;pi<num_players-1&&pi<3;pi++){
                    if(extra_players[pi].hp>0&&athena_gamepad_core_just_pressed(active_pads[pi+1],PAD_CROSS)&&zc_world_upgrade_in_range(&extra_players[pi])){
                        upgrade_menu=1;upgrade_owner=pi+1;upgrade_tab=1;upgrade_cursor=0;game.objects.boss_door_locked=1;break;
                    }
                }
            }
        }
        if(upgrade_menu){
            int upad=active_pads[upgrade_owner];
            ZCGame *ug=(upgrade_owner==0)?&game:&extra_players[upgrade_owner-1];
            if(athena_gamepad_core_just_pressed(upad,PAD_L1)||athena_gamepad_core_just_pressed(upad,PAD_R1)){upgrade_tab=1-upgrade_tab;upgrade_cursor=0;athena_sfx_play(craft_click,-1);}
            int limit=upgrade_tab==0?4:ug->weapons.count;if(limit<1)limit=1;
            if(upgrade_tab==0){
                if(athena_gamepad_core_just_pressed(upad,PAD_UP)){upgrade_cursor=(upgrade_cursor+limit-1)%limit;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(upad,PAD_DOWN)){upgrade_cursor=(upgrade_cursor+1)%limit;athena_sfx_play(craft_click,-1);}
            }else{
                if(athena_gamepad_core_just_pressed(upad,PAD_LEFT)){upgrade_cursor=(upgrade_cursor+limit-1)%limit;athena_sfx_play(craft_click,-1);}
                if(athena_gamepad_core_just_pressed(upad,PAD_RIGHT)){upgrade_cursor=(upgrade_cursor+1)%limit;athena_sfx_play(craft_click,-1);}
            }
            if(athena_gamepad_core_just_pressed(upad,PAD_CIRCLE)){upgrade_menu=0;athena_sfx_play(craft_click,-1);}
            if(upgrade_frame&&athena_gamepad_core_just_pressed(upad,PAD_CROSS)){
                if(upgrade_tab==0){int bought=zc_world_buy_trap_upgrade(&world,ug,upgrade_cursor);if(!bought)athena_sfx_play(craft_buzz,-1);printf("ZC_UPGRADE buy=%d id=%d level=%d points=%d\n",bought,upgrade_cursor,(int)world.upgrades.level[upgrade_cursor],ug->points);fflush(stdout);}
                else{int bought=zc_world_buy_weapon_upgrade(&world,ug,upgrade_cursor);printf("ZC_WEP_UPGRADE buy=%d slot=%d id=%d points=%d\n",bought,upgrade_cursor,(int)ug->weapons.slots[upgrade_cursor].id,ug->points);fflush(stdout);}
            }
            upgrade_frame=1;
        }
        if(craft_menu==2){
            int cpad=active_pads[craft_owner];
            ZCGame *cg=(craft_owner==0)?&game:&extra_players[craft_owner-1];
            AthenaGamepadStick cmove=athena_gamepad_core_stick(cpad,false);
            AthenaGamepadDpad cdpad=athena_gamepad_core_dpad(cpad);
            if(cdpad.x)cmove.x=cdpad.x;
            if(cdpad.y)cmove.y=cdpad.y;
            float ccx=(craft_owner==0)?camera_x:extra_cam_x[craft_owner-1];
            float ccy=(craft_owner==0)?camera_y:extra_cam_y[craft_owner-1];
            trap_x+=cmove.x*160*dt;trap_y-=cmove.y*160*dt;
            if(trap_x<ccx)trap_x=ccx;if(trap_x>ccx+568)trap_x=ccx+568;
            float bottom=zc_map_height()*32-ccy-360;if(trap_y<bottom)trap_y=bottom;if(trap_y>bottom+328)trap_y=bottom+328;
            if(athena_gamepad_core_just_pressed(cpad,PAD_CIRCLE)){craft_menu=1;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(cpad,PAD_CROSS)&&!athena_gamepad_core_just_pressed(cpad,PAD_DOWN)){
                /* Do not confirm placement on the X that selected the barrel. */
                if(craft_frame==2){int placed=placement_kind==3?zc_world_place_mine(&world,cg,trap_x,trap_y):placement_kind==2?zc_world_place_barrel(&world,cg,trap_x,trap_y):zc_world_place_floor_trap(&world,cg,placement_kind,trap_x,trap_y);if(placed&&place_sound)athena_sfx_play(place_sound,-1);else if(placed)athena_sfx_play(craft_click,-1);if(placed){craft_menu=0;printf("ZC_TRAP_PLACED kind=%d remaining=%d\n",placement_kind,(int)world.crafting.traps[placement_kind]);}printf("ZC_CRAFT placed=%d barrels=%d\n",placed,(int)world.crafting.traps[2]);fflush(stdout);}
            }
        }
        if(fixture==20&&in.action&&mine_stage<4){
            ZCMineState *m=&world.mines->state;
            if(mine_stage==0){game.time=m->born+2.5f;zc_world_tick_mines(&world,&game);mine_stage=1;}
            else if(mine_stage==1){game.time=m->born+14;zc_world_tick_mines(&world,&game);mine_stage=2;}
            else if(mine_stage==2){game.time=m->born+15;zc_world_tick_mines(&world,&game);m->animation=.45f;mine_stage=3;}
            else mine_stage=4;
            printf("ZC_MINE stage=%d phase=%d exploding=%d hp=%d enemyhp=%.0f\n",mine_stage,m->phase,m->exploding,game.hp,world.enemies->enemy.state.hp);fflush(stdout);
        }
        if(fixture==19&&in.action){
            if(floor_stage==0){fixture_freeze=0;floor_stage=1;}
            else if(floor_stage==2){game.time=world.enemies->nail_until;fixture_freeze=0;floor_stage=3;}
            else if(floor_stage==4){
                for(int use=0;use<8;use++){game.time=world.enemies->nail_until+.1f;zc_game_collect_power(&game,7);zc_world_step(&world,&game,(ZCInput){0});}
                for(int use=0;use<9;use++)zc_world_add(&world,0,100,game.x+100,game.y+64);
                zc_world_step(&world,&game,(ZCInput){0});floor_stage=5;printf("ZC_FLOOR broken nail=%.0f oil=%.0f\n",world.floor_traps[0]->duration,world.floor_traps[1]->duration);fflush(stdout);
            }else if(floor_stage==5){game.time+=10.1f;floor_stage=6;}
        }
        if(fixture==17&&in.action){
            if(barrel_stage==0){in.fire=1;in.aim_x=1;in.aim_y=0;barrel_stage=1;}
            else if(barrel_stage==2){fixture_freeze=0;barrel_stage=3;}
        }
        if(fixture==16&&in.action){
            if(reload_hud_stage==0){game.reload_timer=.375f;reload_hud_stage=1;}
            else if(reload_hud_stage==1){game.power.speed_level=2;zc_game_collect_power(&game,3);game.reload_timer=.1875f;reload_hud_stage=2;}
            else{fixture_freeze=0;reload_hud_stage=3;}
            ZCReloadHud h=zc_reload_hud(&game);printf("ZC_RELOAD_HUD stage=%d fill=%.2f visible=%d\n",reload_hud_stage,h.fill,h.visible);fflush(stdout);
        }
        if(!upgrade_frame&&!craft_frame&&!paused&&!key_game.active&&game.objects.pending_door&&(zc_house_doors[game.objects.pending_door-1].key||zc_house_doors[game.objects.pending_door-1].lock)){
            mini_type=zc_house_doors[game.objects.pending_door-1].lock;
            key_background=image(mini_type?"assets/lock-background.png":"assets/key-background.png");
            if(mini_type)lock_opened_background=image("assets/lock-opened.png");
            minigame_atlas=image("assets/minigame.png");minigame_overlay=image("assets/minigame-overlay.png");
            if(key_background&&minigame_atlas&&minigame_overlay&&(!mini_type||lock_opened_background)){zc_key_minigame_start(&key_game);pointer_x=mini_type?317:399;pointer_y=mini_type?236:82;if(mini_type)zc_lock_minigame_start(&lock_game,game.objects.code);printf("ZC_%s_BEGIN\n",mini_type?"LOCK":"KEY");fflush(stdout);}
            else {if(key_background)athena_image_destroy(key_background);if(minigame_atlas)athena_image_destroy(minigame_atlas);if(minigame_overlay)athena_image_destroy(minigame_overlay);if(lock_opened_background)athena_image_destroy(lock_opened_background);lock_opened_background=NULL;key_background=minigame_atlas=minigame_overlay=NULL;game.objects.pending_door=0;printf("ZC_MINIGAME_ASSET_FAIL\n");}
        }
        if(!upgrade_frame&&!craft_frame&&!paused&&!key_game.active&&!book_game.active&&world.bookshelf_pending){
            world.bookshelf_pending=0;
            bookshelf_bg=image("assets/bookshelf-bg.png");minigame_overlay=image("assets/minigame-overlay.png");
            if(bookshelf_bg&&minigame_overlay){zc_bookshelf_minigame_start(&book_game);pointer_x=597;pointer_y=198;}
            else{if(bookshelf_bg)athena_image_destroy(bookshelf_bg);if(minigame_overlay)athena_image_destroy(minigame_overlay);bookshelf_bg=minigame_overlay=NULL;}
        }
        int mini_frame=key_game.active||book_game.active||world.campaign.elevator_open||world.campaign.flappy_active||world.campaign.note_open;
        if(!mini_frame)mini_owner=0;
        int mpad=active_pads[(mini_owner>=0&&mini_owner<num_players)?mini_owner:0];
        ZCGame *mg=(mini_owner>0&&mini_owner<num_players)?&extra_players[mini_owner-1]:&game;
        AthenaGamepadStick mmove=athena_gamepad_core_stick(mpad,false);
        AthenaGamepadDpad mdpad=athena_gamepad_core_dpad(mpad);
        if(mdpad.x)mmove.x=mdpad.x;
        if(mdpad.y)mmove.y=mdpad.y;
        if(world.campaign.note_open&&(athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE)||athena_gamepad_core_just_pressed(mpad,PAD_CROSS))){world.campaign.note_open=0;athena_sfx_play(craft_click,-1);}
        if(world.campaign.elevator_open){
            int ecount=world.upgrades.power?6:5;
            if(athena_gamepad_core_just_pressed(mpad,PAD_UP)){world.campaign.elevator_cursor=(world.campaign.elevator_cursor+ecount-1)%ecount;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(mpad,PAD_DOWN)){world.campaign.elevator_cursor=(world.campaign.elevator_cursor+1)%ecount;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE)){world.campaign.elevator_open=0;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(mpad,PAD_CROSS)){
                static const float epos[6][3]={{640,960,1},{1856,960,2},{3072,960,3},{608,2208,4},{2016,2208,5},{768,3456,6}};
                int c=world.campaign.elevator_cursor;
                mg->x=epos[c][0];mg->y=epos[c][1];mg->floor=(int)epos[c][2];
                world.campaign.elevator_open=0;athena_sfx_play(craft_click,-1);
            }
        }
        if(world.campaign.flappy_active){
            if(athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE)){world.campaign.flappy_active=0;athena_sfx_play(craft_click,-1);}
            if(athena_gamepad_core_just_pressed(mpad,PAD_CROSS)){world.campaign.flappy_vy=220.f;if(flappy_sfx)athena_sfx_play(flappy_sfx,-1);}
            world.campaign.flappy_vy-=520.f*dt;world.campaign.flappy_y+=world.campaign.flappy_vy*dt;
            world.campaign.flappy_wall_x-=150.f*dt;
            if(world.campaign.flappy_wall_x<120){
                world.campaign.flappy_score++;world.campaign.flappy_wall_x=520;world.campaign.flappy_gap_y=150+((world.campaign.flappy_score*53)%130);
                if(world.campaign.flappy_score>=3){world.campaign.flappy_active=0;world.campaign.flappy_beat=1;world.campaign.plane_going_down=1;world.campaign.plane_timer=300.f;athena_sfx_play(craft_click,-1);}
            }
            if(world.campaign.flappy_y<80||world.campaign.flappy_y>380||(fabsf(world.campaign.flappy_wall_x-225)<24&&fabsf(world.campaign.flappy_y-world.campaign.flappy_gap_y)>52)){
                world.campaign.flappy_y=240;world.campaign.flappy_vy=0;world.campaign.flappy_wall_x=520;world.campaign.flappy_score=0;
            }
        }
        if(book_game.active){
            zc_game_advance_menu_time(&game,dt);pointer_x+=mmove.x*300*dt;pointer_y-=mmove.y*300*dt;
            if(pointer_x<0)pointer_x=0;if(pointer_x>800)pointer_x=800;
            if(pointer_y<0)pointer_y=0;if(pointer_y>480)pointer_y=480;
            int res=zc_bookshelf_minigame_step(&book_game,game.time,pointer_x,pointer_y,athena_gamepad_core_pressed(mpad,PAD_CROSS),athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE));
            if(book_game.click_sound)athena_sfx_play(craft_click,-1);
            if(res){
                if(res>0)game.bookshelf_moved=1;
                athena_image_destroy(bookshelf_bg);athena_image_destroy(minigame_overlay);bookshelf_bg=minigame_overlay=NULL;
            }
        }
        if(key_game.active){
            zc_game_advance_menu_time(&game,dt);pointer_x+=mmove.x*300*dt;pointer_y-=mmove.y*300*dt;
            if(pointer_x<0)pointer_x=0;
            if(pointer_x>800)pointer_x=800;
            if(pointer_y<0)pointer_y=0;
            if(pointer_y>480)pointer_y=480;
            int old_state=key_game.state;
            int result;
            if(mini_type){result=zc_lock_minigame_step(&lock_game,game.time,pointer_x,pointer_y,athena_gamepad_core_just_pressed(mpad,PAD_CROSS),athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE));key_game.state=lock_game.solved?2:0;key_game.active=lock_game.active;if(lock_game.pressed_direction&&lock_sound)athena_sfx_play(lock_sound,-1);}
            else result=zc_key_minigame_step(&key_game,game.time,pointer_x,pointer_y,athena_gamepad_core_pressed(mpad,PAD_CROSS),athena_gamepad_core_just_pressed(mpad,PAD_CIRCLE));
            if(old_state!=2&&key_game.state==2&&key_sound)athena_sfx_play(key_sound,-1);
            if(result){zc_house_door_finish(&game.objects,result>0);printf("ZC_%s_END result=%d opened=%u keys=%u\n",mini_type?"LOCK":"KEY",result,(unsigned)game.objects.open_doors,(unsigned)game.objects.keys);fflush(stdout);athena_image_destroy(key_background);athena_image_destroy(minigame_atlas);athena_image_destroy(minigame_overlay);if(lock_opened_background)athena_image_destroy(lock_opened_background);lock_opened_background=NULL;key_background=minigame_atlas=minigame_overlay=NULL;}
        }
        world.sound=combat_sound;world.sound_context=&combat_audio;
        world.damage=zc_damage_numbers_add;world.damage_context=&numbers;
        world.bullet_hit=zc_shot_effects_add;world.bullet_hit_context=&shot_effects;
        world.player_death=zc_player_visual_death;world.player_death_context=&player_visual;
        world.player_hit=zc_player_visual_hit;world.player_hit_context=&player_visual;
        world.extra_hit=extra_player_hit_cb;world.extra_death=extra_player_death_cb;
        if(fixture==9&&fixture_freeze&&athena_gamepad_core_just_pressed(0,PAD_CROSS)){fixture_freeze=0;damage_stage=3;}
        if(fixture==13&&smoke_stage==1&&athena_gamepad_core_just_pressed(0,PAD_CROSS))smoke_stage=2;
        if(fixture==14&&gore_stage==2&&athena_gamepad_core_just_pressed(0,PAD_CROSS))gore_stage=3;
        if(fixture==0&&!paused&&!craft_frame&&!upgrade_frame&&!mini_frame){
            zc_cutscene_check_triggers(&cutscene,world.map_id,game.x,game.y,game.floor);
            if(!cutscene.active&&num_players>1){
                for(int pi=0;pi<num_players-1&&pi<3&&!cutscene.active;pi++)
                    if(extra_players[pi].hp>0)zc_cutscene_check_triggers(&cutscene,world.map_id,extra_players[pi].x,extra_players[pi].y,extra_players[pi].floor);
            }
            int skip_cs=athena_gamepad_core_just_pressed(0,PAD_CIRCLE)||athena_gamepad_core_just_pressed(0,PAD_START);
            uint32_t csev=zc_cutscene_step(&cutscene,dt,skip_cs);
            if(cutscene.move_player){game.x=cutscene.player_x;game.y=cutscene.player_y;}
            if(csev&ZC_CS_EV_CLEAR_ENEMIES)zc_world_clear_enemies(&world);
            if(csev&ZC_CS_EV_LOCK_HOUSE_BOSS){game.objects.boss_door_locked=1;for(int pi=0;pi<num_players-1&&pi<3;pi++)extra_players[pi].objects.boss_door_locked=1;}
            if(csev&ZC_CS_EV_SPAWN_HOUSE_BOSS){
                game.floor=2;game.x=490.f;game.y=2684.f;game.objects.boss_door_locked=1;
                for(int pi=0;pi<num_players-1&&pi<3;pi++){extra_players[pi].floor=2;extra_players[pi].x=490.f+(float)((pi+1)*16);extra_players[pi].y=2684.f;extra_players[pi].objects.boss_door_locked=1;}
                if(!world.boss_spawned){
                    const ZCMapDef *bdef=zc_campaign_map_def(ZC_MAP_HOUSE);
                    int di=world.difficulty==ZC_EASY?0:world.difficulty==ZC_HARD?2:1;
                    if(zc_world_add_boss(&world,bdef->boss_spawn_x,bdef->boss_spawn_y,bdef->boss_hp[di])){world.boss_spawned=1;world.boss_mode=1;}
                }
            }
            if(csev&ZC_CS_EV_HIDE_BOB_TILE)bob_tile_hidden=1;
            if(csev&ZC_CS_EV_SPAWN_BOB_ZOMBIE){
                int bob_hp=world.wave.enemy_hp>1?world.wave.enemy_hp-1:4;
                zc_world_add_named(&world,0,bob_hp,2400.f,1312.f,1,"Bob");
                printf("ZC_BOB_SPAWNED x=2400 y=1312 hp=%d\n",bob_hp);fflush(stdout);
            }
            if(csev&(ZC_CS_EV_SPAWN_LAB_BOSS|ZC_CS_EV_SPAWN_CASINO_BOSS)){
                for(int pi=0;pi<num_players-1&&pi<3;pi++){extra_players[pi].floor=game.floor;extra_players[pi].x=game.x+(float)((pi+1)*16);extra_players[pi].y=game.y;}
                if(!world.boss_spawned){
                    const ZCMapDef *bdef=zc_campaign_map_def(world.map_id);
                    int di=world.difficulty==ZC_EASY?0:world.difficulty==ZC_HARD?2:1;
                    zc_robot_spawn(&world.robot,bdef->boss_spawn_x,bdef->boss_spawn_y,bdef->boss_hp[di],bdef->boss_speed);
                    world.boss_spawned=1;world.boss_mode=1;
                }
            }
            if((csev&ZC_CS_EV_DOOR_CLOSE_SFX)&&door_sound)athena_sfx_play(door_sound,-1);
            if((csev&ZC_CS_EV_ZOMBIE_MOAN_SFX)&&combat_audio.bite)athena_sfx_play(combat_audio.bite,-1);
            if((csev&ZC_CS_EV_ROBOT_BOOT_SFX)&&combat_audio.robot_boot)athena_sfx_play(combat_audio.robot_boot,-1);
            if(world.bob_killed&&zc_profile_unlock_achievement(&profile,37)){ach_toast_id=37;ach_toast_timer=3.5f;zc_profile_save(&profile);}
            if(game.bookshelf_moved&&zc_profile_unlock_achievement(&profile,17)){ach_toast_id=17;ach_toast_timer=3.5f;zc_profile_save(&profile);}
            if(world.campaign.flappy_score>=3&&zc_profile_unlock_achievement(&profile,19)){ach_toast_id=19;ach_toast_timer=3.5f;zc_profile_save(&profile);}
        }
        ZCInput extra_in[3];memset(extra_in,0,sizeof extra_in);
        for(int pi=0;pi<num_players-1&&pi<3;pi++){
            int pad=active_pads[pi+1];
            AthenaGamepadStick mp=athena_gamepad_core_stick(pad,false),ap=athena_gamepad_core_stick(pad,true);
            AthenaGamepadDpad dp=athena_gamepad_core_dpad(pad);
            if(dp.x)mp.x=dp.x;
            if(dp.y)mp.y=dp.y;
            if(athena_gamepad_core_just_pressed(pad,PAD_SQUARE))extra_reload[pi]=1;
            extra_in[pi]=(ZCInput){mp.x,-mp.y,ap.x,-ap.y,athena_gamepad_core_pressed(pad,PAD_R1)||fabsf(ap.x)>.3f||fabsf(ap.y)>.3f,0,athena_gamepad_core_just_pressed(pad,PAD_CROSS),athena_gamepad_core_just_pressed(pad,PAD_L1)||athena_gamepad_core_just_pressed(pad,PAD_TRIANGLE)};
        }
        if(in.action)p1_act_latch=1;
        if(in.switch_weapon)p1_sw_latch=1;
        in.action=p1_act_latch;in.switch_weapon=p1_sw_latch;
        for(int pi=0;pi<num_players-1&&pi<3;pi++){
            if(extra_in[pi].action)extra_act_latch[pi]=1;
            if(extra_in[pi].switch_weapon)extra_sw_latch[pi]=1;
            extra_in[pi].action=extra_act_latch[pi];extra_in[pi].switch_weapon=extra_sw_latch[pi];
        }
        int steps=athena_loop_clock_steps(&clock,1.0f/60.0f,5);
        for(int n=0;n<steps;n++)if(!upgrade_frame&&!craft_frame&&!paused&&!mini_frame&&!fixture_freeze&&!cutscene.active){float prior_x=game.x,prior_y=game.y;in.reload=reload_pending;reload_pending=0;int before=game.magazine,was_reloading=game.reloading,old_floor=game.floor;uint32_t old_doors=game.objects.open_doors,old_shot_serial=game.weapons.shot_serial,old_dry_serial=game.weapons.dry_serial;uint32_t old_pickups[8];for(int id=1;id<=7;id++)old_pickups[id]=world.pickup_serial[id];if(fixture==5&&in.action){for(ZCWorldEnemy *red=world.enemies;red;red=red->next)if(red->enemy.state.type==1&&!red->enemy.state.dead){zc_world_hit(&world,&game,red,1);printf("ZC_WALL destroyed=%u blocked=%d nav=%d\n",(unsigned)game.objects.destroyed_walls,zc_game_blocked(&game,1360,1456,0),zc_nav_passable(42,45,&game));fflush(stdout);break;}}
            if(fixture==6&&in.action){int visible=0;for(ZCWorldEnemy *enemy=world.enemies;enemy;enemy=enemy->next){int top=enemy->enemy.state.type<4;enemy->enemy.state.y=game.y+(top?174:-199);ZCEnemyWarning warning;visible+=zc_enemy_warning(&enemy->enemy.state,game.y,&warning);}printf("ZC_WARNINGS hidden=%d\n",visible);fflush(stdout);}
            if(fixture==7&&in.action&&n==0&&audio_stage<3){
                if(!audio_stage){game.power.active&=~(1u<<4);game.power.armor=2;}
                else{ZCWorldEnemy *red=world.enemies;while(red&&(red->enemy.state.type!=1||red->enemy.state.dead))red=red->next;if(red)zc_world_hit(&world,&game,red,1);}
                audio_stage++;
            }
            if(fixture==8&&n==0){
                if(traversal_stage==1&&athena_gamepad_core_just_pressed(0,PAD_CIRCLE)){game.x=1728;game.y=1088;zc_world_add(&world,1,6,1728,1152);zc_game_collect_power(&game,7);traversal_stage=2;printf("ZC_TRAVERSAL wall-start\n");fflush(stdout);}
                if(traversal_stage==2&&in.action){for(ZCWorldEnemy *red=world.enemies;red;red=red->next)if(red->enemy.state.type==1&&!red->enemy.state.dead){zc_world_hit(&world,&game,red,1);printf("ZC_TRAVERSAL wall-open mask=%u\n",(unsigned)game.objects.destroyed_walls);fflush(stdout);break;}}
            }
            if(fixture==9&&in.action&&n==0&&damage_stage==0){for(ZCWorldEnemy *enemy=world.enemies;enemy;enemy=enemy->next)zc_world_hit(&world,&game,enemy,enemy->enemy.state.type==0?1:enemy->enemy.state.type==5?.5f:15);damage_stage=1;}
            if(fixture==15&&in.action&&n==0){
                if(death_stage==0){zc_world_add(&world,0,12,game.x,game.y);death_stage=1;}
                else if(death_stage==1){zc_game_over_reset(&game_over);zc_world_destroy(&world);zc_world_init(&world,ZC_NORMAL,123);zc_game_reset(&game);game.hp=1;game.time=2;world.spawn_timer=3600;zc_game_collect_power(&game,7);zc_player_visual_reset(&player_visual,&game);world.player_death=zc_player_visual_death;world.player_death_context=&player_visual;zc_world_add(&world,1,6,game.x+48,game.y);zc_world_hit(&world,&game,world.enemies,1);death_stage=2;}
            }
            if(fixture==10&&in.action&&n==0&&zc_game_damage(&game,1)){if(game.hp>0)zc_player_visual_hit(&player_visual);printf("ZC_PLAYER_HIT hp=%d\n",game.hp);fflush(stdout);}
            if(fixture==12&&in.action&&n==0&&!projectile_stage){game.bullets[5]=(ZCBullet){.x=1744,.y=1156,.dy=20,.active=1,.order=1};game.bullets[4]=(ZCBullet){.x=1744,.y=1156,.dy=-20,.active=1,.order=2};game.bullets[0]=(ZCBullet){.x=1744,.y=1156,.dy=-20,.active=1,.order=3};game.bullet_serial=3;projectile_stage=1;}
            if(fixture==13&&in.action&&n==0&&!smoke_stage){game.bullets[0]=(ZCBullet){.x=1072,.y=708,.dy=20,.active=1,.order=1};game.bullet_serial=1;smoke_stage=3;}
            if(fixture==14&&in.action&&n==0&&!gore_stage){game.bullets[0]=(ZCBullet){.x=1104,.y=624,.dx=20,.active=1,.order=1};game.bullet_serial=1;gore_stage=1;}
            world.extra_players=(num_players>1)?extra_players:NULL;
            world.extra_player_count=(num_players>1)?(num_players-1):0;
            zc_world_step(&world,&game,in);
            if(fixture==14&&gore_stage==1){printf("ZC_GORE peak count=%u\n",shot_effects.count);fflush(stdout);for(ZCShotEffect *effect=shot_effects.head;effect;effect=effect->next)effect->time=.14f;gore_stage=2;}
            if(fixture==13&&smoke_stage==3){int saved=zc_save_session(&game,&world),loaded=saved<0?saved:zc_load_session(&game,&world);int restored=saved==0&&loaded==0&&game.bullets[0].smoke&&!game.bullets[0].active&&game.bullets[0].smoke_time==0;printf("ZC_SMOKE restored=%d time=%.3f\n",restored,game.bullets[0].smoke_time);fflush(stdout);smoke_stage=1;game.bullets[0].smoke_time=.05f;}
            if(fixture==12&&projectile_stage==1){printf("ZC_PROJECTILE wall=%u older=%d skipped_y=%.0f later_y=%.0f later=%d\n",(unsigned)game.objects.destroyed_walls,game.bullets[5].active,game.bullets[4].y,game.bullets[0].y,game.bullets[0].active);fflush(stdout);projectile_stage=2;}
            if(fixture==11){
                float dx=game.x-prior_x;
                if(in.move_x>0&&dx>0){unsigned bit=in.fire?2u:1u;if(!(pistol_seen&bit)){pistol_seen|=bit;printf("ZC_PISTOL_SPEED mode=%s dx=%.2f\n",in.fire?"fire":"walk",dx);fflush(stdout);}}
                if(game.magazine<before&&!(pistol_seen&4u)){for(int i=0;i<ZC_BULLETS;i++){ZCBullet *b=&game.bullets[i];if(b->active&&b->travel==20){int zero=fabsf(b->x-b->dx-16-prior_x)<.001f&&fabsf(b->y-b->dy-16-prior_y)<.001f;printf("ZC_PISTOL_MUZZLE zero=%d\n",zero);fflush(stdout);pistol_seen|=4u;break;}}}
                if(was_reloading&&!game.reloading){printf("ZC_PISTOL_RELOAD magazine=%d reserve=%d\n",game.magazine,game.reserve);fflush(stdout);}
            }
            zc_damage_numbers_step(&numbers,1.f/60);
            if(fixture==9&&damage_stage==1&&numbers.head&&!numbers.head->fade_in){fixture_freeze=1;damage_stage=2;printf("ZC_DAMAGE peak count=%u\n",numbers.count);fflush(stdout);}
            if(fixture==9&&damage_stage==3&&!numbers.count){damage_stage=4;printf("ZC_DAMAGE expired count=0\n");fflush(stdout);}
            if(fixture==8){
                if(traversal_stage==0&&game.y>=736){traversal_stage=1;printf("ZC_TRAVERSAL door-crossed x=%.2f y=%.2f\n",game.x,game.y);fflush(stdout);}
                if(traversal_stage==2&&game.y>=1152){traversal_stage=3;printf("ZC_TRAVERSAL wall-crossed x=%.2f y=%.2f\n",game.x,game.y);fflush(stdout);}
                if(traversal_stage==3&&game.y<1120){traversal_stage=4;printf("ZC_TRAVERSAL wall-returned x=%.2f y=%.2f\n",game.x,game.y);fflush(stdout);}
            }
            for(int id=1;id<=7;id++)for(uint32_t event=0;event<world.pickup_serial[id]-old_pickups[id];event++){if(pickup_sound)athena_sfx_play(pickup_sound,-1);printf("ZC_PICKUP id=%d armor=%d reserve=%d active=%u\n",id,game.power.armor,game.reserve,(unsigned)game.power.active);fflush(stdout);}
            if(game.floor!=old_floor){printf("ZC_STAIRS floor=%d x=%.2f y=%.2f boss_locked=%d\n",game.floor,game.x,game.y,game.objects.boss_door_locked);fflush(stdout);}
            if(game.objects.open_doors!=old_doors&&door_sound)athena_sfx_play(door_sound,-1);
            if(game.weapons.shot_serial!=old_shot_serial){int sid=game.weapons.last_shot_sound;if(sid>=0&&sid<ZC_WSND_COUNT&&wep_sfx[sid])athena_sfx_play(wep_sfx[sid],-1);}
            if(game.weapons.dry_serial!=old_dry_serial&&dry_sfx)athena_sfx_play(dry_sfx,-1);
            if(!was_reloading&&game.reloading&&reload)athena_sfx_play(reload,-1);
            if(fixture==21&&in.action){printf("ZC_GENERATOR power=%d gas=%d\n",(int)world.upgrades.power,(int)world.crafting.materials[3]);fflush(stdout);}
            if(num_players>1){
                for(int pi=0;pi<num_players-1&&pi<3;pi++){
                    ZCGame *gp=&extra_players[pi];
                    gp->objects=game.objects;
                    extra_in[pi].reload=extra_reload[pi];extra_reload[pi]=0;
                    uint32_t old_sp=gp->weapons.shot_serial,old_dry=gp->weapons.dry_serial;
                    int was_reloading_p=gp->reloading;
                    uint32_t old_pk_p[8];for(int id=1;id<=7;id++)old_pk_p[id]=world.pickup_serial[id];
                    int had_pending=game.objects.pending_door||world.bookshelf_pending||world.campaign.elevator_open||world.campaign.flappy_active||world.campaign.note_open;
                    if(gp->hp>0){
                        if(zc_world_step_extra_player(&world,&game,gp,extra_in[pi]))extra_stairs_fade[pi]=.2f;
                        if(!had_pending&&(game.objects.pending_door||world.bookshelf_pending||world.campaign.elevator_open||world.campaign.flappy_active||world.campaign.note_open))mini_owner=pi+1;
                        if(gp->weapons.shot_serial!=old_sp){int sid=gp->weapons.last_shot_sound;if(sid>=0&&sid<ZC_WSND_COUNT&&wep_sfx[sid])athena_sfx_play(wep_sfx[sid],-1);}
                        if(gp->weapons.dry_serial!=old_dry&&dry_sfx)athena_sfx_play(dry_sfx,-1);
                        if(!was_reloading_p&&gp->reloading&&reload)athena_sfx_play(reload,-1);
                        for(int id=1;id<=7;id++)for(uint32_t ev=0;ev<world.pickup_serial[id]-old_pk_p[id];ev++)if(pickup_sound)athena_sfx_play(pickup_sound,-1);
                        for(ZCWorldEnemy *en=world.enemies;en;en=en->next){
                            if(en->enemy.state.dead||en->enemy.state.floor!=gp->floor)continue;
                            if(fabsf(en->enemy.state.x-gp->x)<22.f&&fabsf(en->enemy.state.y-gp->y)<22.f){
                                if(zc_game_damage(gp,1)){
                                    if(combat_audio.bite)athena_sfx_play(combat_audio.bite,-1);
                                    if(gp->hp>0)zc_player_visual_hit(&extra_visuals[pi]);
                                    else zc_player_visual_death(&extra_visuals[pi],0);
                                }
                            }
                        }
                        if(game.hp<=0&&extra_in[pi].action&&fabsf(gp->x-game.x)<48.f&&fabsf(gp->y-game.y)<48.f){game.hp=2;zc_player_visual_reset(&player_visual,&game);athena_sfx_play(pickup_sound,-1);}
                        for(int pj=0;pj<num_players-1&&pj<3;pj++){
                            if(pj!=pi&&extra_players[pj].hp<=0&&extra_in[pi].action&&fabsf(gp->x-extra_players[pj].x)<48.f&&fabsf(gp->y-extra_players[pj].y)<48.f){
                                extra_players[pj].hp=2;zc_player_visual_reset(&extra_visuals[pj],&extra_players[pj]);athena_sfx_play(pickup_sound,-1);
                            }
                        }
                    }
                    if(gp->hp<=0&&game.hp>0&&in.action&&fabsf(game.x-gp->x)<48.f&&fabsf(game.y-gp->y)<48.f){gp->hp=2;zc_player_visual_reset(&extra_visuals[pi],gp);athena_sfx_play(pickup_sound,-1);}
                    extra_in[pi].action=0;extra_in[pi].switch_weapon=0;
                }
            }
            in.action=0;in.switch_weapon=0;}
        if(steps>0||upgrade_frame||craft_frame||paused||mini_frame||fixture_freeze||cutscene.active){
            p1_act_latch=p1_sw_latch=0;
            for(int pi=0;pi<3;pi++)extra_act_latch[pi]=extra_sw_latch[pi]=0;
        }
        if(fixture==19&&(floor_stage==1||floor_stage==3)){
            fixture_freeze=1;floor_stage++;printf("ZC_FLOOR stage=%d nailhp=%.0f nail=%.0f oil=%.0f oiled=%.1f\n",floor_stage,world.enemies->enemy.state.hp,world.floor_traps[0]->duration,world.floor_traps[1]->duration,world.enemies->next->oil);fflush(stdout);
        }
        if(fixture>=22&&fixture<=28){
            static int pts[2]={-1,-1},wid[2]={-1,-1},hpv[2]={-1,-1},bar_exp=-1,tick=0;
            ZCGame *pl[2]={&game,&extra_players[0]};
            for(int i=0;i<2;i++){
                int wp=pl[i]->weapons.slots[pl[i]->weapons.active].id;
                if(pl[i]->points!=pts[i]||wp!=wid[i]){printf("ZC_COOP buy p=%d points=%d weapon=%d slots=%d\n",i+1,pl[i]->points,wp,pl[i]->weapons.count);pts[i]=pl[i]->points;wid[i]=wp;}
                if(pl[i]->hp!=hpv[i]){printf("ZC_COOP hp p=%d hp=%d\n",i+1,pl[i]->hp);hpv[i]=pl[i]->hp;}
            }
            int be=0;for(ZCBarrel *b=world.barrels;b;b=b->next)be+=b->exploding!=0;
            if(be!=bar_exp){printf("ZC_COOP barrels exploding=%d\n",be);bar_exp=be;}
            if(fixture==23&&coop_stage==0&&game.hp>0){coop_stage=1;printf("ZC_COOP revived p=1 by=2 hp=%d\n",game.hp);extra_players[0].hp=0;zc_player_visual_death(&extra_visuals[0],0);}
            else if(fixture==23&&coop_stage==1&&extra_players[0].hp>0){coop_stage=2;printf("ZC_COOP revived p=2 by=1 hp=%d\n",extra_players[0].hp);}
            if(++tick%30==0){
                float zx=-1,zy=-1;if(world.enemies){zx=world.enemies->enemy.state.x;zy=world.enemies->enemy.state.y;}
                printf("ZC_COOP tick zombie=(%.1f,%.1f) p1_power=%u p1_armor=%d p2_power=%u p2_armor=%d p1_spd=%d p2_spd=%d\n",zx,zy,(unsigned)game.power.active,game.power.armor,(unsigned)extra_players[0].power.active,extra_players[0].power.armor,(int)game.x,(int)extra_players[0].x);
                fflush(stdout);
            }
        }
        if(fixture==17&&barrel_stage==1&&world.barrels&&world.barrels->exploding){fixture_freeze=1;barrel_stage=2;for(ZCBarrel *b=world.barrels;b;b=b->next)b->animation=.45f;printf("ZC_BARREL peak hp=%d points=%d chain=%d\n",game.hp,game.points,world.barrels->next&&world.barrels->next->exploding);fflush(stdout);}
        if(fixture==18&&world.crafting.opened!=seen_boxes){seen_boxes=world.crafting.opened;printf("ZC_BOX opened=%u\n",(unsigned)seen_boxes);fflush(stdout);}
        if(paused||craft_frame||upgrade_frame)reload_pending=0;
        if(game.stairs_timer!=last_stairs_timer){stairs_fade=.2f;last_stairs_timer=game.stairs_timer;}
        float follow=1-powf(.8f,dt*60);
        float cx_off=num_players==1?300.f:(num_players==2?150.f:210.f);
        float cy_off=num_players<=2?180.f:130.f;
        float target_cx=cutscene.active&&cutscene.use_cam?cutscene.cam_x-300.f:(game.x+16-cx_off);
        float target_cy=cutscene.active&&cutscene.use_cam?(zc_map_height()*32-cutscene.cam_y-180.f):(zc_map_height()*32-game.y-16-cy_off);
        camera_x+=(target_cx-camera_x)*follow;camera_y+=(target_cy-camera_y)*follow;
        if(cutscene.active&&cutscene.shake_amp>0.f){
            camera_x+=sinf(cutscene.time*55.f)*cutscene.shake_amp;
            camera_y+=cosf(cutscene.time*47.f)*cutscene.shake_amp*.5f;
        }
        for(int pi=0;pi<num_players-1&&pi<3;pi++){
            extra_cam_x[pi]+=(extra_players[pi].x+16-cx_off-extra_cam_x[pi])*follow;
            extra_cam_y[pi]+=(zc_map_height()*32-extra_players[pi].y-16-cy_off-extra_cam_y[pi])*follow;
        }
        /* Original Enemy.java: boss death reopens the House boss door for everyone, whoever landed the kill. */
        if(world.map_id==ZC_MAP_HOUSE&&world.boss_defeated){game.objects.boss_door_locked=0;for(int pi=0;pi<num_players-1&&pi<3;pi++)extra_players[pi].objects.boss_door_locked=0;}
        opened_doors=zc_house_tile_state(&game.objects)|(game.bookshelf_moved?(1u<<12):0u);
        bookshelf_moved_render=game.bookshelf_moved;
        int player_body=zc_player_visual_step(&player_visual,&game,dt);
        if(fixture==15&&player_body!=last_player_body){printf("ZC_DEATH stage=%d hp=%d body=%d ashes=%d\n",death_stage,game.hp,player_body,player_visual.ashes);fflush(stdout);last_player_body=player_body;}
        if(fixture==10&&player_body!=last_player_body){printf("ZC_PLAYER_BODY hp=%d frame=%d\n",game.hp,player_body);fflush(stdout);last_player_body=player_body;}
        int shooting=in.fire&&!game.reloading;
        int hand=zc_player_hands_step(&player_visual,&game,dt,
            fabsf(in.move_x)>.2f||fabsf(in.move_y)>.2f,shooting,paused||mini_frame||craft_frame||upgrade_frame||cutscene.active);
        int extra_body[3]={0},extra_hand[3]={0},extra_shoot[3]={0};
        for(int pi=0;pi<num_players-1&&pi<3;pi++){
            extra_body[pi]=zc_player_visual_step(&extra_visuals[pi],&extra_players[pi],dt);
            extra_shoot[pi]=extra_in[pi].fire&&!extra_players[pi].reloading;
            extra_hand[pi]=zc_player_hands_step(&extra_visuals[pi],&extra_players[pi],dt,fabsf(extra_in[pi].move_x)>.2f||fabsf(extra_in[pi].move_y)>.2f,extra_shoot[pi],paused||cutscene.active);
        }
        clearScreen(athena_color_new(0,0,0,128));
        int render_passes=num_players;
        float saved_cam_x=camera_x,saved_cam_y=camera_y;
        for(int pass=0;pass<render_passes;pass++){
            if(num_players==1){
                athena_view_set_clip(0,0,640,448);
                vp_x=0.f;vp_y=0.f;vp_w=640.f;vp_h=448.f;vp_sx=SCALE_X;vp_sy=SCALE_Y;
                camera_x=saved_cam_x;camera_y=saved_cam_y;
            }else if(num_players==2){
                int rx=pass==0?0:320;
                athena_view_set_clip(rx,0,320,448);
                vp_x=(float)rx;vp_y=0.f;vp_w=320.f;vp_h=448.f;vp_sx=SCALE_X;vp_sy=SCALE_Y;
                camera_x=pass==0?saved_cam_x:extra_cam_x[0];
                camera_y=pass==0?saved_cam_y:extra_cam_y[0];
            }else{
                int rx=(pass&1)?320:0,ry=(pass>=2)?224:0;
                athena_view_set_clip(rx,ry,320,224);
                vp_x=(float)rx;vp_y=(float)ry;vp_w=320.f;vp_h=224.f;vp_sx=320.f/420.f;vp_sy=224.f/260.f;
                camera_x=pass==0?saved_cam_x:extra_cam_x[pass-1];
                camera_y=pass==0?saved_cam_y:extra_cam_y[pass-1];
            }
            layers(0,2);
            draw_slimes(&world,&game);layers(2,3);draw_objects(&world,&game);draw_weapon_crates_base(&world);draw_machines(&world,&game);draw_generator(&world,&game);zc_world_render_floor_traps(&world,&game,pass==0?dt:0.f,draw_floor_trap,NULL);
            zc_world_render_mines(&world,(pass>0||(fixture==20&&mine_stage==3))?0.f:dt,draw_mine,NULL);
            draw_player_entity(&game,&player_visual,player_body,hand,shooting,player_skins_sel[0]);
            for(int pi=0;pi<num_players-1&&pi<3;pi++)
                draw_player_entity(&extra_players[pi],&extra_visuals[pi],extra_body[pi],extra_hand[pi],extra_shoot[pi],player_skins_sel[pi+1]);
            draw_enemies(&world,&game);
            draw_cutscene_actors(&cutscene);
            draw_robot_boss(&world);
            draw_bullets_for(&game,pass==0?dt:0.f,fixture==13&&smoke_stage==1);
            for(int pi=0;pi<num_players-1&&pi<3;pi++)draw_bullets_for(&extra_players[pi],pass==0?dt:0.f,0);
            draw_drops(&world,&game,pass==0?dt:0.f);draw_damage_numbers(&numbers);draw_material_boxes(&world,&game);
            zc_shot_effects_render(&shot_effects,(pass>0||(fixture==14&&gore_stage==2))?0.f:dt,draw_shot_impact,NULL);
            draw_upgrade_machine(&world,pass==0?dt:0.f);
            draw_weapon_crates_top(&world,&game);
            layers(3,5);
            draw_world_lighting(&world,&game,extra_players,num_players,(int)vp_x,(int)vp_y,(int)vp_w,(int)vp_h);
            draw_weapon_crates_text(&world,&game);
            zc_world_render_barrels(&world,(pass>0||(fixture==17&&barrel_stage==2))?0.f:dt,draw_barrel,NULL);
            draw_enemy_warnings(&world,pass==0?&game:&extra_players[pass-1]);
            draw_reload_hud(&game);
            for(int pi=0;pi<num_players-1&&pi<3;pi++)draw_reload_hud(&extra_players[pi]);
            if(pass>0&&extra_stairs_fade[pass-1]>0){
                extra_stairs_fade[pass-1]-=dt;
                if(extra_stairs_fade[pass-1]>0)draw_sprite(vp_x,vp_y,vp_w,vp_h,athena_color_new(0,0,0,(int)(extra_stairs_fade[pass-1]*640)));
            }
        }
        camera_x=saved_cam_x;camera_y=saved_cam_y;
        athena_view_set_clip(0,0,640,448);
        vp_x=0.f;vp_y=0.f;vp_w=640.f;vp_h=448.f;vp_sx=SCALE_X;vp_sy=SCALE_Y;
        if(fixture==20&&mine_stage==4&&!world.mines){mine_stage=5;printf("ZC_MINE expired=1\n");fflush(stdout);}
        if(fixture==19&&floor_stage==6&&!world.floor_traps[0]&&!world.floor_traps[1]){floor_stage=7;printf("ZC_FLOOR expired=1\n");fflush(stdout);}
        if(fixture==13&&smoke_stage==2&&!game.bullets[0].smoke){smoke_stage=4;printf("ZC_SMOKE expired=1\n");fflush(stdout);}
        if(fixture==14&&gore_stage==3&&!shot_effects.count){gore_stage=4;printf("ZC_GORE expired count=0\n");fflush(stdout);}
        if(fixture==17&&barrel_stage==3&&!world.barrels){barrel_stage=4;printf("ZC_BARREL expired=1\n");fflush(stdout);}
        if(fixture==16&&reload_hud_stage==3&&!game.reloading){reload_hud_stage=4;printf("ZC_RELOAD_HUD done magazine=%d reserve=%d\n",game.magazine,game.reserve);fflush(stdout);}
        if(world.round!=last_round){
            last_round=world.round;wave_banner_timer=2.5f;
            if(num_players>1){
                /* Co-op difficulty scaling: +50% zombies per extra player (2P=1.5x, 3P=2.0x, 4P=2.5x) */
                world.left=(world.left*(num_players+1))/2;
                if(game.hp<=0){game.hp=2;zc_player_visual_reset(&player_visual,&game);}
                for(int pi=0;pi<num_players-1&&pi<3;pi++)if(extra_players[pi].hp<=0){extra_players[pi].hp=2;zc_player_visual_reset(&extra_visuals[pi],&extra_players[pi]);}
            }
        }
        if(world.boss_mode&&!boss_scaled&&num_players>1){
            float bmult=1.f+0.4f*(float)(num_players-1);
            if(world.robot.active&&!world.robot.dead){world.robot.hp*=bmult;world.robot.max_hp*=bmult;}
            for(ZCWorldEnemy *bn=world.enemies;bn;bn=bn->next)if(bn->is_boss&&!bn->enemy.state.dead){bn->enemy.state.hp*=bmult;bn->enemy.state.max_hp*=bmult;}
            boss_scaled=1;
        }
        if(fixture==0){
            if(world.boss_mode&&music_state!=2&&music_boss){athena_sound_stream_play(music_boss,300);music_state=2;}
            else if(!world.boss_mode&&(music_state!=1||music_map_id!=world.map_id)){
                const char *mpaths[4]={"assets/music/house.ogg","assets/music/lab.ogg","assets/music/plane.ogg","assets/music/casino.ogg"};
                if(music_map){athena_sound_stream_destroy(music_map);music_map=NULL;}
                music_map=athena_sound_stream_open(mpaths[world.map_id&3],&audio_rc);
                if(music_map){athena_sound_stream_set_loop(music_map,true);athena_sound_stream_play(music_map,300);}
                music_state=1;music_map_id=world.map_id;
            }
        }
        if(num_players>1){
            draw_sprite(318,0,4,448,athena_color_new(20,20,24,128));
            if(num_players>=3)draw_sprite(0,222,640,4,athena_color_new(20,20,24,128));
            for(int pi=0;pi<num_players-1&&pi<3;pi++){
                const ZCGame *gp=&extra_players[pi];
                float hx=((pi+1)&1)?328.f:8.f,hy=(pi+1)>=2?230.f:8.f;
                for(int i=0;i<3;i++)athena_image_draw(entities,hx+i*22,hy,20,20,0,i<gp->hp?64:96,32,i<gp->hp?96:128,0,white);
                for(int i=0;i<gp->power.armor;i++)athena_image_draw(power_atlas,hx+i*22,hy,20,20,224,96,256,128,0,white);
                const ZCWeaponSlot *sp_sl=&gp->weapons.slots[gp->weapons.active];
                const ZCWeaponSpec *sp_w=zc_weapon_spec(sp_sl->id);
                char pl[48];snprintf(pl,sizeof pl,"P%d $%d %s %d/%d",pi+2,gp->points,sp_w->name,gp->magazine,gp->reserve);
                ui_nine_patch(hx+96,hy-2,210,24,105,37,2.f,athena_color_new(255,255,255,96));
                text_center(hx+201,hy+3,pl,10,white);
                if(gp->hp<=0)text_center(hx+152,hy+96,"DOWN - Partner X to revive",12,athena_color_new(255,100,100,128));
            }
            if(game.hp<=0)text_center(160,104,"DOWN - Partner X to revive",12,athena_color_new(255,100,100,128));
            if(num_players==3){
                /* 4th quadrant team scoreboard when playing 3P */
                ui_card(336,240,288,192,0);
                text_center(480,256,"3P Co-op Squad",18,athena_color_new(255,235,120,128));
                char sb3[64];
                snprintf(sb3,sizeof sb3,"Wave %d",world.round);text_center(480,296,sb3,17,white);
                snprintf(sb3,sizeof sb3,"Team Kills: %d",world.kills);text_center(480,328,sb3,16,white);
                snprintf(sb3,sizeof sb3,"Team Pts: %d",game.points+extra_players[0].points+extra_players[1].points);text_center(480,360,sb3,16,athena_color_new(110,245,120,128));
            }
        }
        for(int i=0;i<3;i++)athena_image_draw(entities,12+i*24,8,22,22,0,i<game.hp?64:96,32,i<game.hp?96:128,0,white);
        for(int i=0;i<game.power.armor;i++)athena_image_draw(power_atlas,12+i*24,8,22,22,224,96,256,128,0,white);
        /* Active power-up icons + remaining seconds */
        {
            const int pids[4]={3,2,4,7};
            int px_hud=12;
            for(int k=0;k<4;k++){
                int pid=pids[k];
                if(zc_power_active(&game.power,pid)){
                    float rem=game.power.ends[pid]-game.time;if(rem<0)rem=0;
                    if(rem>3.f||((int)(game.time*5)&1)){
                        int idx=(pid-1)*4;
                        athena_image_draw(power_atlas,px_hud,70,22,22,(idx%8)*32,(idx/8)*32,(idx%8)*32+32,(idx/8)*32+32,0,white);
                    }
                    char tb[12];snprintf(tb,sizeof tb,"%.0f",ceilf(rem));text(px_hud+4,92,tb,11);
                    px_hud+=28;
                }
            }
            /* Key / Keycard / Fuse HUD icons matching HUD.java lines 127-136 */
            if(ui_level_bar){
                int has_key=(world.map_id==ZC_MAP_HOUSE)?(game.objects.keys!=0):(world.campaign.keys_held!=0);
                if(has_key){
                    if(world.map_id==ZC_MAP_HOUSE)athena_image_draw(ui_level_bar,12,38,24,24,96,32,128,64,0,white);
                    else athena_image_draw(ui_level_bar,12,42,22,18,128,32,146,48,0,white);
                }
            }
            if(world.map_id==ZC_MAP_LAB&&world.campaign.fuses_held>0&&campaign_atlas){
                for(int fi=0;fi<world.campaign.fuses_held&&fi<3;fi++)
                    athena_image_draw(campaign_atlas,42.f+fi*18.f,38,22,22,224,0,256,32,0,white);
            }
            /* Booster HUD icons matching HUD.java lines 431-439 */
            if(game.boosters){
                if(ui_boosters){
                    int by=110;
                    if(game.boosters&1){athena_image_draw(ui_boosters,8,by,34,34,0,0,64,64,0,white);by+=36;}
                    if(game.boosters&2){athena_image_draw(ui_boosters,8,by,34,34,64,0,128,64,0,white);by+=36;}
                    if(game.boosters&4){athena_image_draw(ui_boosters,8,by,34,34,128,0,192,64,0,white);}
                }else{
                    char bb[24];snprintf(bb,sizeof bb,"%s%s%s",(game.boosters&1)?"[P]":"",(game.boosters&2)?"[T]":"",(game.boosters&4)?"[A]":"");
                    text(12,110,bb,12);
                }
            }
        }
        const ZCWeaponSlot *cur_slot=&game.weapons.slots[game.weapons.active];
        const ZCWeaponSpec *cur_sp=zc_weapon_spec(cur_slot->id);
        char line[80];
        int alive_enemies=world.left;for(ZCWorldEnemy *en=world.enemies;en;en=en->next)if(!en->enemy.state.dead)alive_enemies++;
        if(num_players==1){
            /* Top-right compact weapon frame (translucent button2, zero touch controls) */
            ui_nine_patch(444,6,188,game.weapons.count>=2?44:30,105,37,2.f,athena_color_new(255,255,255,96));
            {
                int u=(cur_slot->id%4)*64,v=(cur_slot->id/4)*32,iw=cur_sp->wide_icon?64:32;
                athena_image_draw(weapons_atlas,452,11,iw*.5f,32*.5f,u,v,u+iw,v+32,0,white);
            }
            snprintf(line,sizeof line,"%s%s %d/%d",cur_sp->name,cur_slot->upgraded?"+":"",game.magazine,game.reserve);text(486,12,line,13);
            if(game.weapons.count>=2){
                const ZCWeaponSpec *sec_sp=zc_weapon_spec(game.weapons.slots[1-game.weapons.active].id);
                snprintf(line,sizeof line,"[L1] %s",sec_sp->name);text_color(486,29,line,11,athena_color_new(210,210,210,128));
            }
            draw_sprite(196,7,216,24,athena_color_new(0,0,0,64));
            snprintf(line,sizeof line,"Wave %d (%d)   Pts %d",world.round,alive_enemies,game.points);text_center(304,11,line,14,white);
        }else{
            /* Split-Screen compact P1 weapon + shared wave pill */
            snprintf(line,sizeof line,"P1 $%d %s %d/%d",game.points,cur_sp->name,game.magazine,game.reserve);
            ui_nine_patch(104,6,210,24,105,37,2.f,athena_color_new(255,255,255,96));
            text_center(209,11,line,10,white);
            int total_pts=game.points;
            for(int pi=0;pi<num_players-1&&pi<3;pi++)total_pts+=extra_players[pi].points;
            draw_sprite(214,416,212,24,athena_color_new(0,0,0,90));
            snprintf(line,sizeof line,"Wave %d (%d)  Team %d",world.round,alive_enemies,total_pts);text_center(320,420,line,13,athena_color_new(255,235,120,128));
        }
        if(wave_banner_timer>0){
            wave_banner_timer-=dt;
            snprintf(line,sizeof line,"WAVE %d",world.round);text_center(320,96,line,28,athena_color_new(255,235,120,128));
        }
        /* Live in-game Player Level-Up HUD notification */
        if(fixture==0&&!game_over.active){
            int est_xp=(int)profile.xp+world.round*100+world.kills*10+(world.boss_defeated?1000:0);
            int est_rank=1+est_xp/1000;
            if((world.kills>0||world.round>1||world.boss_defeated)&&est_rank>live_xp_base_rank){
                live_xp_base_rank=est_rank;
                live_levelup_rank=est_rank;
                live_levelup_timer=3.8f;
                if(pickup_sound)athena_sfx_play(pickup_sound,-1);
            }
            if(live_levelup_timer>0.f){
                live_levelup_timer-=dt;
                float slide=live_levelup_timer>3.3f?(3.8f-live_levelup_timer)*2.f:(live_levelup_timer<0.5f?live_levelup_timer*2.f:1.f);
                if(slide<0.f)slide=0.f;
                if(slide>1.f)slide=1.f;
                float ly=448.f-slide*72.f;
                int xp_in_lvl=est_xp%1000;
                float frac=(float)xp_in_lvl/1000.f;
                if(ui_level_bar){
                    athena_image_draw(ui_level_bar,186.f,ly+26.f,268.f*frac,24.f,0,32,32,64,0,white);
                    athena_image_draw(ui_level_bar,164.f,ly+26.f,312.f,24.f,0,0,256,32,0,white);
                }else{
                    draw_sprite(170.f,ly+28.f,300.f,18.f,athena_color_new(30,30,30,110));
                    draw_sprite(172.f,ly+30.f,296.f*frac,14.f,athena_color_new(255,220,40,128));
                }
                char lub[64];snprintf(lub,sizeof lub,"LEVEL UP!  Level %d  (+1 Skill Point)",live_levelup_rank);
                text_center(320.f,ly+4.f,lub,16.f,athena_color_new(255,235,80,128));
            }
        }
        int all_dead=(game.hp<=0);
        for(int pi=0;pi<num_players-1&&pi<3;pi++)if(extra_players[pi].hp>0)all_dead=0;
        if(zc_game_over_step(&game_over,all_dead,dt)){
            if(fixture==0&&!match_recorded){
                int prev_best=active_diff==ZC_EASY?profile.best_wave_easy:active_diff==ZC_HARD?profile.best_wave_hard:profile.best_wave_normal;
                new_record=(world.round>prev_best);
                int wup=game.weapons.slots[0].upgraded||(game.weapons.count>1&&game.weapons.slots[1].upgraded);
                int total_pts=game.points;
                for(int pi=0;pi<num_players-1&&pi<3;pi++)total_pts+=extra_players[pi].points;
                int old_xp=(int)profile.xp;
                int old_rank=profile.rank>0?(int)profile.rank:1;
                int earned_xp=world.round*100+world.kills*10+(world.boss_defeated?1000:0);
                go_display_rank=old_rank;
                go_display_xp=old_xp%1000;
                go_xp_remaining=earned_xp;
                go_zc_pts=total_pts;
                go_leveled_count=0;
                go_flash=0.f;
                go_levelup_banner=0.f;
                zc_profile_record_match(&profile,world.map_id,(int)active_diff,world.round,world.kills,total_pts,world.boss_defeated,world.crafting.discovered,wup,(game.boosters&7)==7);
                zc_profile_save(&profile);match_recorded=1;
            }
            int rc=zc_forget_session();printf("ZC_DEATH_FORGET result=%d\n",rc);fflush(stdout);
            if(rc<0){message=rc;message_time=4;}
            if(fixture==15){ZCGame candidate=game;int load=zc_load_session(&candidate,&world);printf("ZC_DEATH_LOAD result=%d unchanged=%d\n",load,candidate.hp==game.hp);int checkpoint=zc_load(&candidate);printf("ZC_DEATH_CHECKPOINT_LOAD result=%d unchanged=%d\n",checkpoint,candidate.hp==game.hp);fflush(stdout);}
        }
        draw_game_over(&game_over);
        if(game_over.active&&game_over.time>=5.25f){
            char rb[80];
            int total_pts=game.points;
            for(int pi=0;pi<num_players-1&&pi<3;pi++)total_pts+=extra_players[pi].points;
            /* Animate XP bar filling & Level-Up flash matching GameScreen.renderXPBarGameOverStuff */
            if(fixture==0&&go_xp_remaining>0){
                int step_xp=go_xp_remaining>=1000?25:(go_xp_remaining>=200?10:4);
                if(step_xp>go_xp_remaining)step_xp=go_xp_remaining;
                go_xp_remaining-=step_xp;
                go_display_xp+=step_xp;
                if(go_display_xp>=1000){
                    go_display_xp-=1000;
                    go_display_rank++;
                    go_leveled_count++;
                    go_flash=1.0f;
                    go_levelup_banner=3.5f;
                    if(pickup_sound)athena_sfx_play(pickup_sound,-1);
                }
            }
            if(go_flash>0.f){go_flash-=dt*2.5f;if(go_flash<0.f)go_flash=0.f;}
            if(go_levelup_banner>0.f){go_levelup_banner-=dt;if(go_levelup_banner<0.f)go_levelup_banner=0.f;}
            if(new_record&&ui_new_record)athena_image_draw(ui_new_record,150,104,340,40,0,0,512,64,0,white);
            else if(new_record)text_center(320,110,"NEW RECORD!",24,athena_color_new(255,235,60,128));
            ui_card(120,150,400,208,0);
            snprintf(rb,sizeof rb,"Wave Reached: %d   |   Kills: %d",world.round,world.kills);text_center(320,164,rb,15,white);
            snprintf(rb,sizeof rb,"ZC Points Earned: +%d",fixture==0?go_zc_pts:total_pts);text_center(320,188,rb,16,athena_color_new(110,245,120,128));
            if(fixture==0){
                snprintf(rb,sizeof rb,"Level: %d",go_display_rank);text_center(320,218,rb,21,athena_color_new(255,235,60,128));
                float xp_frac=(float)go_display_xp/1000.f;if(xp_frac>1.f)xp_frac=1.f;
                if(ui_level_bar){
                    athena_image_draw(ui_level_bar,164,250,312.f*xp_frac,28.f,0,32,32,64,0,white);
                    athena_image_draw(ui_level_bar,140,250,360.f,28.f,0,0,256,32,0,white);
                }else{
                    draw_sprite(150,254,340,20,athena_color_new(30,30,35,120));
                    draw_sprite(152,256,336.f*xp_frac,16,athena_color_new(255,220,40,128));
                }
                snprintf(rb,sizeof rb,"XP Earned: %d   (%d / 1000)",go_xp_remaining,go_display_xp);text_center(320,286,rb,14,athena_color_new(220,235,255,128));
                if(go_leveled_count>0){
                    snprintf(rb,sizeof rb,"LEVEL UP!  +%d Skill Point%s!",go_leveled_count,go_leveled_count>1?"s":"");
                    text_center(320,314,rb,16,athena_color_new(255,235,80,128));
                }
            }
            if(go_flash>0.f)draw_sprite(0,0,640,448,athena_color_new(255,255,255,(int)(go_flash*96.f)));
            if(fixture==0){
                ui_button(136,374,174,38,"X: Try Again",16,1);
                ui_button(330,374,174,38,"O: Main Menu",16,0);
            }else{
                ui_button(220,374,200,38,"X: Try Again",16,1);
            }
        }

        if(world.boss_mode){
            if(world.robot.active&&!world.robot.dead){
                float frac=world.robot.max_hp>0?world.robot.hp/world.robot.max_hp:0;
                if(frac<0)frac=0;
                if(frac>1)frac=1;
                draw_sprite(182,66,276*frac,18,athena_color_new(220,20,20,128));
                if(ui_level_bar)athena_image_draw(ui_level_bar,162,64,316,22,0,0,256,32,0,white);
                else draw_sprite(180,64,280,22,athena_color_new(40,0,0,80));
                text_center(320,44,"Zombie Ass Kicker 3000",14,athena_color_new(255,60,60,128));
            }else for(ZCWorldEnemy *bn=world.enemies;bn;bn=bn->next)if(bn->is_boss&&!bn->enemy.state.dead){
                float frac=bn->enemy.state.max_hp>0?bn->enemy.state.hp/bn->enemy.state.max_hp:0;
                if(frac<0)frac=0;
                if(frac>1)frac=1;
                draw_sprite(182,66,276*frac,18,athena_color_new(220,20,20,128));
                if(ui_level_bar)athena_image_draw(ui_level_bar,162,64,316,22,0,0,256,32,0,white);
                else draw_sprite(180,64,280,22,athena_color_new(40,0,0,80));
                text_center(320,44,"Big Zombie Cube",14,athena_color_new(255,60,60,128));
                break;
            }
        }
        if(world.map_id==ZC_MAP_PLANE&&world.campaign.plane_going_down&&!world.campaign.autopilot_done){
            int sec=(int)ceilf(world.campaign.plane_timer);
            char pt[32];snprintf(pt,sizeof pt,"CRASH %02d:%02d",sec/60,sec%60);
            text(260,66,pt,18);
        }
        if(world.campaign.note_open){
            ui_draw_overlay();
            ui_card(120,TOP+84,400,204,0);
            text_center(320,TOP+102,"PILOT NOTE",21,athena_color_new(255,235,120,128));
            text_center(320,TOP+146,"Beat the arcade game to unlock",16,white);
            text_center(320,TOP+174,"the cockpit, then hit AutoPilot!",16,white);
            ui_button(230,TOP+234,180,34,"X / O: Close",15,1);
        }
        if(world.campaign.flappy_active){
            ui_draw_overlay();
            ui_card(84,TOP+36,472,316,0);
            draw_sprite(92,TOP+68,456,246,athena_color_new(18,52,96,124));
            char fb[48];snprintf(fb,sizeof fb,"Flappy Circle   %d / 3",world.campaign.flappy_score);text_center(320,TOP+44,fb,17,athena_color_new(255,235,120,128));
            athena_image_draw(campaign_atlas,world.campaign.flappy_wall_x*.8f,TOP+(480-(world.campaign.flappy_gap_y+120))*.8f,26,120,96,64,128,96,0,white);
            athena_image_draw(campaign_atlas,world.campaign.flappy_wall_x*.8f,TOP+(480-(world.campaign.flappy_gap_y-40))*.8f,26,120,96,64,128,96,0,white);
            athena_image_draw(campaign_atlas,225*.8f,TOP+(480-world.campaign.flappy_y)*.8f,26,26,64,64,96,96,0,white);
            text_center(320,TOP+324,"X: Jump     O: Back",15,white);
        }
        if(world.campaign.elevator_open){
            int ecount=world.upgrades.power?6:5;
            ui_draw_overlay();
            text_center(320,TOP+24,"Casino Elevator",24,athena_color_new(255,235,120,128));
            for(int i=0;i<ecount;i++){
                char eb[32];snprintf(eb,sizeof eb,i==5?"Floor 6 (Boss)":"Floor %d",i+1);
                ui_button(190,TOP+70+i*42,260,36,eb,17,world.campaign.elevator_cursor==i);
            }
            text_center(320,TOP+340,"X: Travel     O: Back",15,white);
        }
        if(key_game.active){if(mini_type)draw_lock_minigame(&lock_game,pointer_x,pointer_y);else draw_key_minigame(&key_game,pointer_x,pointer_y);}
        if(book_game.active)draw_bookshelf_minigame(&book_game,pointer_x,pointer_y);
        if(paused){
            int pitems=fixture==0?5:4;
            ui_draw_overlay();
            char pt[32];
            if(num_players>1)snprintf(pt,sizeof pt,"Paused (P%d)",pause_owner+1);
            else snprintf(pt,sizeof pt,"Paused");
            text_center(320,26,pt,28,athena_color_new(255,235,120,128));
            const char *items[]={"Resume","Save checkpoint","Load checkpoint","Restart","Main Menu"};
            for(int i=0;i<pitems;i++){
                ui_button(180,74+i*50,280,42,items[i],18,cursor==i);
            }
            if(fixture==0){
                int est_xp=(int)profile.xp+world.round*100+world.kills*10+(world.boss_defeated?1000:0);
                int est_rank=1+est_xp/1000;
                float pfrac=(float)(est_xp%1000)/1000.f;
                char plv[48];snprintf(plv,sizeof plv,"Level %d   (%d / 1000 XP)",est_rank,est_xp%1000);
                text_center(320,342,plv,13,athena_color_new(255,235,80,128));
                if(ui_level_bar){
                    athena_image_draw(ui_level_bar,192,362,256.f*pfrac,22.f,0,32,32,64,0,white);
                    athena_image_draw(ui_level_bar,172,362,296.f,22.f,0,0,256,32,0,white);
                }
            }
            text_center(320,404,"X: Confirm     O: Resume",15,athena_color_new(210,210,210,128));
        }
        if(!paused&&!craft_menu&&!upgrade_menu&&!mini_frame){
            if(num_players==1){
                char pbuf[64];
                const char *prompt=build_player_prompt(&world,&game,&game,extra_players,1,pbuf,sizeof pbuf);
                if(prompt)ui_prompt_pill(prompt);
            }else{
                for(int p=0;p<num_players;p++){
                    const ZCGame *gp=(p==0)?&game:&extra_players[p-1];
                    char pbuf[64];
                    const char *prompt=build_player_prompt(&world,&game,gp,extra_players,num_players,pbuf,sizeof pbuf);
                    if(prompt){
                        float cx=(p&1)?480.f:160.f;
                        float py=(num_players==2)?378.f:((p>=2)?384.f:186.f);
                        ui_prompt_pill_at(prompt,cx,py,12.f);
                    }
                }
            }
        }
        if(upgrade_menu){
            ZCGame *ug=(upgrade_owner==0)?&game:&extra_players[upgrade_owner-1];
            draw_trap_upgrade_menu(&world,ug,upgrade_tab,upgrade_cursor);
        }
        if(craft_menu==1)draw_crafting(&world.crafting,craft_cursor,craft_selected,placement_kind);
        if(craft_menu==2){
            ZCGame *cg=(craft_owner==0)?&game:&extra_players[craft_owner-1];
            float saved_cx2=camera_x,saved_cy2=camera_y;
            if(num_players==2){
                int rx=(craft_owner==0)?0:320;
                athena_view_set_clip(rx,0,320,448);
                vp_x=(float)rx;vp_y=0.f;vp_w=320.f;vp_h=448.f;vp_sx=SCALE_X;vp_sy=SCALE_Y;
                camera_x=(craft_owner==0)?saved_cam_x:extra_cam_x[0];
                camera_y=(craft_owner==0)?saved_cam_y:extra_cam_y[0];
            }else if(num_players>=3){
                int rx=(craft_owner&1)?320:0,ry=(craft_owner>=2)?224:0;
                athena_view_set_clip(rx,ry,320,224);
                vp_x=(float)rx;vp_y=(float)ry;vp_w=320.f;vp_h=224.f;vp_sx=320.f/420.f;vp_sy=224.f/260.f;
                camera_x=(craft_owner==0)?saved_cam_x:extra_cam_x[craft_owner-1];
                camera_y=(craft_owner==0)?saved_cam_y:extra_cam_y[craft_owner-1];
            }
            int width=placement_kind>=2?32:64,height=placement_kind==3?32:64;
            if(placement_kind==3)world_image(mine_atlas,0,0,32,32,trap_x,trap_y,32,32,0);
            else if(placement_kind==2)world_image(barrel_image,0,0,32,64,trap_x,trap_y,32,64,0);
            else{int frame=placement_kind?5:0;world_image(floor_trap_atlas,(frame%8)*32,(frame/8)*32,32,32,trap_x,trap_y,64,64,0);if(placement_kind)world_image(floor_trap_atlas,192,0,32,32,trap_x,trap_y,64,64,0);}
            int valid=placement_kind==3?zc_world_mine_placeable(&world,cg,trap_x,trap_y):placement_kind==2?zc_world_barrel_placeable(&world,cg,trap_x,trap_y):zc_world_floor_trap_placeable(&world,cg,trap_x,trap_y);
            draw_sprite(vp_x+(trap_x-camera_x)*vp_sx,vp_y+(zc_map_height()*32-trap_y-height-camera_y)*vp_sy,width*vp_sx,height*vp_sy,valid?athena_color_new(0,255,0,45):athena_color_new(255,0,0,45));
            athena_view_set_clip(0,0,640,448);
            vp_x=0.f;vp_y=0.f;vp_w=640.f;vp_h=448.f;vp_sx=SCALE_X;vp_sy=SCALE_Y;
            camera_x=saved_cx2;camera_y=saved_cy2;
            text_center(320,408,"X: Place    O: Back",20,white);
        }
        if(athena_gamepad_core_just_pressed(0,PAD_L2))show_fps=!show_fps;
        if(show_fps){
            char fbuf[48];snprintf(fbuf,sizeof fbuf,"FPS %.1f  E:%d  %dP",clock.fps,alive_enemies,num_players);
            draw_sprite(6,422,174,20,athena_color_new(0,0,0,96));
            text_color(12,425,fbuf,12,athena_color_new(110,245,120,128));
        }
        draw_cutscene_overlay(&cutscene,game.x,game.y);
        draw_achievement_toast(dt);
        if(message_time>0){message_time-=dt;snprintf(line,sizeof line,message<0?"Memory Card error %d":message==1?"Checkpoint saved":"Checkpoint loaded",message);text_center(320,380,line,18,athena_color_new(255,235,120,128));}
        if(stairs_fade>0){stairs_fade-=dt;if(stairs_fade>0)draw_sprite(0,0,640,448,athena_color_new(0,0,0,(int)(stairs_fade*640)));}
        if(frames%300==0){int enemies=0;for(ZCWorldEnemy *n=world.enemies;n;n=n->next)enemies++;
            printf("ZC_WORLD time=%.2f round=%d enemies=%d left=%d hp=%d fps=%.2f failed=%d\n",game.time,world.round,enemies,world.left,game.hp,clock.fps,world.failed);fflush(stdout);}
        flipScreen();if(++frames==120){printf("ZC_READY House native fps=%.2f x=%.2f y=%.2f\n",clock.fps,game.x,game.y);fflush(stdout);}
    }
    return 0;
}

int athena_main(int argc,char **argv){(void)argc;(void)argv;return run_game(0);}
