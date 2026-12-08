#ifndef ARENA_SCORE_H
#define ARENA_SCORE_H
/* Scoring is based only on HP actually removed; no credit for scenery or grace-period hits. */
static inline void gsScoreHit(float *sum,int *points,int *wrecks,float hp,float damage){
    if(!(hp>0.0f) || !(damage>0.0f))return;
    *sum += damage<hp?damage:hp;
    *points=(int)*sum;
    if(damage>=hp)++*wrecks;
}
static inline int gsScoreTotal(int damage,int wrecks){return damage+GS_WRECK_POINTS*wrecks;}
static inline int gsScoreKey(int damage,int wrecks,int dq){return gsScoreTotal(damage,wrecks)-(dq?100000:0);}
static inline int gsArenaDone(int alive,int timed,int ticks,int limit){return alive<=1 || (timed && ticks>=limit);}
#endif
