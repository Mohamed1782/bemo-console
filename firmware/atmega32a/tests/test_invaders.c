#include "host_stubs.h"
#include "../src/invaders.c"
static void invariants(void){
    CHECK(px>=PMIN && px<=PMAX,"ship out of range");
    for(int r=0;r<AROWS;r++) for(int c=0;c<ACOLS;c++) if(alive[r]&(1<<c))      /* only ALIVE aliens must stay on screen */
        CHECK(ax(c)>=4 && ax(c)+SPR+4<=TFT_W && ay(r)>=PANEL_H,"alien out of range");
    CHECK(lives<=3,"lives");
    if(pb.on) CHECK(pb.y>=PANEL_H-8 && pb.y<BAR_Y,"player bullet out of range");
    for(int i=0;i<3;i++) if(ab[i].on) CHECK(ab[i].y>=0 && ab[i].y+8<=BAR_Y+5,"alien bullet out of range");
}
int main(void){
    srand(3); invaders_start(); invariants();
    bool running=true; long n=0; unsigned best=0; uint8_t maxwave=0;
    /* random play: move, fire, wait. Every draw is bounds-checked by the stub. */
    while(running && n<300000){
        sn=1; si=0; int k=rand()%6; script[0]=(k==0)?D_LEFT:(k==1)?D_RIGHT:(k<=3)?D_UP:D_DOWN; if(k==5) sn=0;
        running=invaders_update(); fake_now+=12; n++; invariants();
        if(score>best) best=score;
        if(wave>maxwave) maxwave=wave;
    }
    printf("invaders random play: %ld steps, best score=%u, wave reached=%u, game over=%d\n",n,best,maxwave+1,!running);

    /* aimed play: stand under the lowest alien column and fire -> should clear waves */
    srand(5); invaders_start(); running=true; n=0; maxwave=0; best=0;
    while(running && n<400000){
        int target=-1; for(int c=0;c<ACOLS && target<0;c++) for(int r=0;r<AROWS;r++) if(alive_count() && (alive[r]&(1<<c))) { target=c; break; }
        sn=0; si=0;
        if(target>=0){ int tx=ax(target)+8-8; if(px+8 < tx+8-4) { sn=1; script[0]=D_RIGHT; } else if(px+8 > tx+8+4){ sn=1; script[0]=D_LEFT; } else { sn=1; script[0]=D_UP; } }
        running=invaders_update(); fake_now+=15; n++; invariants();
        if(score>best) best=score;
        if(wave>maxwave) maxwave=wave;
    }
    printf("invaders aimed play: %ld steps, best score=%u, wave reached=%u\n",n,best,maxwave+1);
    CHECK(best>0,"aimed play must score");
    invaders_start(); for(int r=0;r<AROWS;r++) alive[r]=0;      /* wave cleared -> next wave must start cleanly */
    sn=0; si=0; CHECK(invaders_update(),"still alive after clearing a wave");
    CHECK(wave==1 && alive_count()==ACOLS*AROWS,"next wave must refill the formation");
    puts("wave change: ok");
    puts("INVADERS OK"); return 0;
}
