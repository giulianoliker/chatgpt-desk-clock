#pragma once
namespace arcade {
// 5x7 lettering, drawn as solid runs at different horizontal and vertical scales.
static const char alphabet[] = "0123456789-HOURWEKLYdhm";
static const uint8_t glyphs[][7] PROGMEM = {
 {14,27,27,27,27,27,14},{6,14,30,6,6,6,6},{30,3,3,14,24,24,31},
 {30,3,3,14,3,3,30},{3,7,15,27,31,3,3},{31,24,24,30,3,3,30},
 {14,24,24,30,27,27,14},{31,3,6,6,12,12,12},{14,27,27,14,27,27,14},
 {14,27,27,15,3,3,14},{0,0,0,31,0,0,0},
 {17,17,17,31,17,17,17},{14,17,17,17,17,17,14},{17,17,17,17,17,17,14},
 {30,17,17,30,20,18,17},{17,17,17,21,21,21,10},{31,16,16,30,16,16,31},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,17,10,4,4,4,4},
 {1,1,15,17,17,17,15},{16,16,30,17,17,17,17},{0,0,26,21,21,21,21}
};
static void printPixels(const String &s,int cx,int y,int w,int h,uint16_t ink) {
    // Keep a two-pixel gutter on small type. A narrow space fits "23h 59m".
    const int gap = w == 3 ? 2 : w;
    const int advance = 5*w + gap;
    const int space = 5;
    int width = int(s.length())*advance-gap;
    if (s.indexOf(' ') >= 0) width -= advance-space;
    int x=cx-width/2;
    for(unsigned i=0;i<s.length();i++,x+=advance) {
        if (s[i]==' ') { x+=space-advance; continue; }
        const char *g=strchr(alphabet,s[i]);
        if(!g) continue;
        for(int row=0;row<7;row++) {
            int bits=pgm_read_byte(&glyphs[g-alphabet][row]);
            for(int k=0;k<5;) {
                if(!(bits & (16>>k))) { k++; continue; }
                int start=k++;
                while(k<5 && (bits & (16>>k))) k++;
                tft.fillRect(x+start*w,y+row*h,(k-start)*w,h,ink);
            }
        }
    }
}
static void alien(int y,int n,int frame,uint16_t ink,uint16_t paper) {
    tft.fillRect(148,y,68,45,paper);
    int lift=frame==2?6:frame?3:0;
    int top=y+17-(n>=50?lift:0);
    int x=182+(n<20 && frame ? (frame==2?3:-3):0);
    int height=n<=0?12:n<50?15:18;
    top+=18-height;
    tft.fillRect(x-15,top,30,height,ink);
    tft.fillRect(x-18,top+4,36,height-7,ink);
    for(int side : {-1,1}) {
        int a=x+side*9;
        tft.fillRect(a-2,top-4,4,5,ink);
        tft.fillRect(a-2+side*4,top-8,4,4,ink);
        tft.fillRect(x+side*20-3,top+6,6,5,ink);
        tft.fillRect(x+side*24-2,top+(n>=75 || frame?1:10),5,6,ink);
        tft.fillRect(a-3,top+height,7,4,ink);
        tft.fillRect(x+side*7-2,top+5,5,n<=0 || frame==2?1:n<50?3:5,paper);
        if(n>0 && n<20) tft.fillRect(x+side*29-2,y+6+frame*3,4,6,ink);
    }
    if(n>0 && n<20) tft.fillRect(x-3,top+10,6,3,paper);
}
static void panel(int i,int n,const String &timer,uint16_t paper,uint32_t now,bool force,bool fresh) {
    static int old[2]={-2,-2}, pose[2]={-1,-1};
    static String timers[2];
    int y=3+120*i;
    uint16_t ink=(((paper>>11)*8*299+((paper>>5)&63)*4*587+(paper&31)*8*114)>117000)?TFT_BLACK:TFT_WHITE;
    bool repaint=force || old[i]!=n;
    if(repaint) {
        old[i]=n;
        tft.fillRoundRect(3,y,234,114,10,paper);
        String digits=n<0?String("--"):String(n);
        if(n>=0 && n<10) digits="0"+digits;
        printPixels(digits,68,y+12,n==100?7:10,13,ink);
        printPixels(i?"WEEKLY":"5-HOUR",181,y+51,3,3,ink);
    }
    if(repaint || timer!=timers[i]) {
        timers[i]=timer;
        tft.fillRect(128,y+75,106,32,paper);
        if(timer=="Resetting" || timer=="Syncing")
            text(U_STATUS,timer,182,y+97,ink,paper,C_BASELINE,false);
        else printPixels(timer,181,y+80,3,3,ink);
    }
    unsigned phase=(now+2700*i)%(i?7300:5800);
    int frame=fresh && n>0 && phase<420 ? (phase<140?1:phase<280?2:3):0;
    if(repaint || pose[i]!=frame) {
        pose[i]=frame;
        alien(y+3,n,frame,ink,paper);
    }
}
}
