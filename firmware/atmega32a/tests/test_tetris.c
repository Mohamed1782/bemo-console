#include "host_stubs.h"
#include "../src/tetris.c"
int main(void){
    srand(1);
    tetris_start();                               /* 1) 4 lines at once with a vertical I piece */
    for(int r=16;r<20;r++) for(int c=1;c<10;c++) board[r][c]=1;
    p_type=0; p_rot=1; p_x=-2; p_y=16;
    CHECK(fits(p_type,p_rot,p_x,p_y),"I piece should fit");
    CHECK(lock_piece(),"lock must succeed");
    printf("tetris clear: score=%u lines=%u\n",score,lines);
    CHECK(score==80 && lines==4,"4-line clear scores 80");

    tetris_start(); p_type=0; p_rot=1; p_x=-2; p_y=5;          /* 2) rotating at the wall */
    for(int i=0;i<8;i++){ rotate(); CHECK(fits(p_type,p_rot,p_x,p_y),"rotation made an illegal position"); }

    tetris_start(); bool alive=true; long n=0;                  /* 3) soft drops until game over */
    while(alive && n<100000){ sn=1; si=0; script[0]=D_DOWN; alive=tetris_update(); fake_now+=1000; n++; }
    CHECK(!alive,"game must end"); printf("tetris soft-drop game over after %ld steps\n",n);

    srand(7); tetris_start(); alive=true; n=0;                  /* 4) random play, board must stay consistent */
    while(alive && n<200000){
        sn=1; si=0; int k=rand()%5; script[0]=(k==0)?D_LEFT:(k==1)?D_RIGHT:(k==2)?D_UP:D_DOWN;
        alive=tetris_update(); fake_now+=300; n++;
        for(int r=0;r<20;r++){ int f=0; for(int c=0;c<10;c++) if(board[r][c]) f++; CHECK(f<10,"full row left on board"); }
    }
    printf("tetris random play: %ld steps, lines=%u\n",n,lines);
    puts("TETRIS OK"); return 0;
}
