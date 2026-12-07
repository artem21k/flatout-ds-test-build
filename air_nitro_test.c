#include <assert.h>
#include <stdio.h>
#define DT (1.0f/60.0f)
typedef struct {int alive,air,airNitroTicks;float nitro;} Car;
static float clampf(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
#ifndef AIR_NITRO_DELAY
#define AIR_NITRO_DELAY 60
#endif
#ifndef AIR_NITRO_PER_SEC
#define AIR_NITRO_PER_SEC 30.0f
#endif
static void airNitroStep(Car *c){
    if(!c->alive||!c->air){c->airNitroTicks=0;return;}
    if(c->airNitroTicks<AIR_NITRO_DELAY)c->airNitroTicks++;
    else c->nitro=clampf(c->nitro+AIR_NITRO_PER_SEC*DT,0.0f,100.0f);
}

int main(void){Car c={1,1,0,0};for(int i=0;i<60;i++)airNitroStep(&c);assert(c.nitro==0);for(int i=0;i<60;i++)airNitroStep(&c);assert(c.nitro==30);for(int i=0;i<240;i++)airNitroStep(&c);assert(c.nitro==100);c.air=0;airNitroStep(&c);assert(c.airNitroTicks==0);c.air=1;c.nitro=0;for(int i=0;i<60;i++)airNitroStep(&c);assert(c.nitro==0);c.alive=0;airNitroStep(&c);assert(c.airNitroTicks==0);puts("Air nitro: delay, rate, cap, landing reset, dead car reset all pass");}
