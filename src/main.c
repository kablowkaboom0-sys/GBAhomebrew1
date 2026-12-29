#include <gba.h>
#include <stdint.h>
#include <stdbool.h>

#define W 240
#define H 160
#define RGB(r,g,b) ((uint16_t)(((r)&31) | (((g)&31)<<5) | (((b)&31)<<10)))
#define SKY RGB(12,18,27)
#define MOUNTAIN RGB(5,9,13)
#define ROAD RGB(12,13,15)
#define ROAD_ALT RGB(14,15,17)
#define WHITE RGB(31,31,29)
#define RED RGB(31,5,4)
#define YELLOW RGB(31,25,3)
#define GREEN RGB(5,25,12)

static volatile uint16_t *const video = (volatile uint16_t*)0x6000000;
static int frame = 0;
static int steer = 0;
static int steerInput = 0;
// Fixed-point lateral motion: 256 units = one screen pixel.
static int lateralPos = 0;
static int lateralVel = 0;
static int speed = 0;
static int curve = 0;
static int distance = 0;
static bool braking = false;

static inline void pixel(int x,int y,uint16_t c) {
    if ((unsigned)x < W && (unsigned)y < H) video[y*W+x]=c;
}
static void rect(int x,int y,int w,int h,uint16_t c) {
    for(int yy=y; yy<y+h; ++yy) for(int xx=x; xx<x+w; ++xx) pixel(xx,yy,c);
}
static int road_center(int y) {
    int depth=H-y;
    int bend=(curve*depth*depth)/4200;
    int wave=((frame/3 + depth*2) % 90)-45;
    return 120 + bend + wave/8;
}
static int road_half(int y) {
    int d=H-y;
    return 8 + (d*d)/30;
}
static void draw_scenery(void) {
    for(int y=0;y<H;y++) {
        uint16_t c = y<54 ? SKY : RGB(3,7,9);
        for(int x=0;x<W;x++) pixel(x,y,c);
    }
    // Distant mountain silhouettes.
    for(int x=0;x<W;x++) {
        int ridge=42 + ((x*17 + (x*x)/19)%18);
        for(int y=ridge;y<65;y++) pixel(x,y,MOUNTAIN);
    }
    for(int y=65;y<H;y++) {
        int center=road_center(y), half=road_half(y);
        int edgeL=center-half, edgeR=center+half;
        bool stripe=((y+frame/2)/5)&1;
        uint16_t shoulder=stripe?RGB(22,20,17):RGB(27,25,22);
        for(int x=0;x<W;x++) {
            if(x<edgeL-4 || x>edgeR+4) pixel(x,y,RGB(2,8,5));
            else if(x<edgeL || x>edgeR) pixel(x,y,shoulder);
            else pixel(x,y,(((y+frame/2)/7)&1)?ROAD:ROAD_ALT);
        }
        // Broken center line, perspective-scaled.
        if(((y+frame/2)/9)&1) {
            int dash=1+(H-y)/25;
            for(int k=-dash/2;k<=dash/2;k++) pixel(center+k,y,YELLOW);
        }
    }
    // Reflective roadside posts.
    for(int i=0;i<7;i++) {
        int y=70+i*13;
        int c=road_center(y), h=road_half(y);
        int postH=2+(H-y)/18;
        rect(c-h-7,y-postH,1,postH,WHITE);
        rect(c+h+6,y-postH,1,postH,WHITE);
    }
}
static void draw_car(int x,int y,bool rival) {
    uint16_t body=rival?RGB(5,13,31):RGB(25,4,3);
    rect(x-13,y-4,26,12,RGB(1,1,2));
    rect(x-10,y-9,20,15,body);
    rect(x-7,y-12,14,6,rival?RGB(9,17,25):RGB(8,13,16));
    rect(x-6,y-11,12,4,RGB(12,19,22));
    rect(x-11,y+1,4,3,RED); rect(x+7,y+1,4,3,RED);
    rect(x-8,y+5,5,3,RGB(1,1,1)); rect(x+4,y+5,5,3,RGB(1,1,1));
}
static void draw_digit(int x,int y,int n,uint16_t c) {
    static const uint8_t seg[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    uint8_t s=seg[n%10];
    if(s&1) rect(x+2,y,6,2,c);
    if(s&2) rect(x+8,y+2,2,6,c);
    if(s&4) rect(x+8,y+10,2,6,c);
    if(s&8) rect(x+2,y+16,6,2,c);
    if(s&16) rect(x,y+10,2,6,c);
    if(s&32) rect(x,y+2,2,6,c);
    if(s&64) rect(x+2,y+8,6,2,c);
}
static void draw_hud(void) {
    rect(0,0,W,17,RGB(1,2,5));
    draw_digit(8,1,(speed/100)%10,WHITE);
    draw_digit(21,1,(speed/10)%10,WHITE);
    draw_digit(34,1,speed%10,WHITE);
    rect(77,5,90,5,RGB(8,10,13));
    rect(77,5,speed*90/220,5,speed>170?RED:GREEN);
    rect(190,5,42,7,RGB(8,10,13));
    rect(190,5,(distance%43),7,YELLOW);
    rect(0,151,W,9,RGB(1,2,5));
    // Steering indicator and lateral-slip meter.
    rect(108,153,24,3,RGB(9,10,13));
    rect(119+steer/8,152,3,5,WHITE);
    rect(145,153,45,3,RGB(8,10,13));
    int slip=lateralVel<0?-lateralVel:lateralVel;
    if(slip>2048) slip=2048;
    rect(145,153,slip*45/2048,3,slip>900?YELLOW:GREEN);
}
int main(void) {
    REG_DISPCNT=MODE_3|BG2_ENABLE;
    irqInit(); irqEnable(IRQ_VBLANK);
    while(1) {
        VBlankIntrWait();
        scanKeys();
        u16 keys=keysHeld();
        steerInput=0;
        if(keys&KEY_LEFT) steerInput=-1;
        if(keys&KEY_RIGHT) steerInput=1;
        // Steering wheel eases toward the requested angle instead of snapping.
        steer += steerInput*4;
        if(!steerInput) steer=steer*7/8;
        if(steer>42) steer=42; if(steer<-42) steer=-42;
        braking=(keys&KEY_B)!=0;
        if(keys&KEY_A) speed+=2; else speed-=1;
        if(braking) speed-=3;
        if(speed<0) speed=0; if(speed>220) speed=220;

        // Arcade grip model: normal steering has strong tyre grip. Holding B
        // acts as a handbrake, sharply reducing grip so the rear can slide.
        int grip=210-(speed/4);
        if(grip<155) grip=155;
        if(braking) grip=48;
        int steeringForce=steer*(speed+35)/90;
        lateralVel += steeringForce;
        lateralVel -= (lateralVel*grip)/256;
        if(lateralVel>3072) lateralVel=3072;
        if(lateralVel<-3072) lateralVel=-3072;
        lateralPos += lateralVel;

        // Keep the car on the course; grass costs speed and recentres it gently.
        int roadLimit=(road_half(137)-14)*256;
        if(roadLimit<0) roadLimit=0;
        if(lateralPos>roadLimit) { lateralPos=roadLimit; speed-=3; lateralVel/=2; }
        if(lateralPos<-roadLimit) { lateralPos=-roadLimit; speed-=3; lateralVel/=2; }
        if(keys&KEY_START) { speed=0; steer=0; lateralPos=0; lateralVel=0; distance=0; }
        curve=((frame/240)%2)?-18:18;
        if((frame/480)%2) curve=-curve;
        if(speed>0) distance+=speed/30+1;
        frame++;
        draw_scenery();
        int playerX=road_center(137)+(lateralPos/256);
        int rivalX=road_center(130)-steer/3;
        draw_car(rivalX,118,true);
        draw_car(playerX,137,false);
        // Small skid puffs appear when the rear is sliding significantly.
        int slipNow=lateralVel<0?-lateralVel:lateralVel;
        if(slipNow>520) {
            uint16_t smoke=RGB(17,18,19);
            int puff=(frame/3)&3;
            rect(playerX-16-puff,140,3,2,smoke);
            rect(playerX+13+puff,143,3,2,smoke);
        }
        draw_hud();
    }
    return 0;
}
