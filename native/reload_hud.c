#include "reload_hud.h"
/* HUD.renderShapes: world-space interior is 60x10, inside a 64x14 rim. */
ZCReloadHud zc_reload_hud(const ZCGame *g){
 float divisor=zc_power_active(&g->power,3)?g->power.speed_level+2:1;
 const ZCWeaponSpec *s=zc_weapon_spec(g->weapons.slots[g->weapons.active].id);
 float rtime=s->reload_time>0?s->reload_time:1.5f;
 if(g->hp>0&&g->weapons.bow_drawing)return (ZCReloadHud){g->x-17,g->y+36,g->weapons.bow_bar*60.f,1};
 return (ZCReloadHud){g->x-17,g->y+36,g->reload_timer/(rtime/divisor)*60,g->hp>0&&g->reloading};
}
