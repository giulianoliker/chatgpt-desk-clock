#pragma once
#include <time.h>
namespace weatherface {
constexpr uint16_t navy=0x0023, sky=0x967f, gold=0xff25;

// Small pixel grid, updated in horizontal runs so no full-screen framebuffer is needed.
static void icon(InfoIcon kind, unsigned frame) {
    uint16_t pixels[14][20]={};
    auto dot=[&](int x,int y,uint16_t c){
        if(x>=0 && x<20 && y>=0 && y<14) pixels[y][x]=c;
    };
    auto disc=[&](int cx,int cy,int radius,uint16_t c){
        for(int y=-radius;y<=radius;y++) for(int x=-radius;x<=radius;x++)
            if(x*x+y*y<=radius*radius+1) dot(cx+x,cy+y,c);
    };
    bool sun=kind==InfoIcon::Sun || kind==InfoIcon::SunCloud;
    bool moon=kind==InfoIcon::Moon || kind==InfoIcon::MoonCloud;
    bool cloud=kind!=InfoIcon::Sun && kind!=InfoIcon::Moon;
    int cx=cloud?6:9, cy=cloud?5:6;
    if(sun) {
        disc(cx,cy,3,gold);
        int r=5+(frame/4)%2;
        for(int dx=-1;dx<=1;dx++) for(int dy=-1;dy<=1;dy++) {
            int len=dx && dy?4:r;
            dot(cx+dx*len,cy+dy*len,gold);
        }
    }
    if(moon) {
        disc(cx,cy,4,0xffd7);
        disc(cx+2,cy-2,4,0);
        dot(15,3,TFT_WHITE);
        dot(12,6,sky);
        if((frame/3)%2) { dot(14,3,sky); dot(16,3,sky); dot(15,2,sky); dot(15,4,sky); }
    }
    if(kind==InfoIcon::Fog) {
        for(int y=2;y<13;y+=3) for(int i=0;i<14;i++)
            dot(i+1+(frame/3+y)%5,y,sky);
    } else if(cloud) {
        int x=10+abs(int(frame/2%8)-4)-2, y=sun||moon?9:6;
        disc(x-4,y,2,TFT_WHITE); disc(x,y-1,3,TFT_WHITE); disc(x+4,y,2,TFT_WHITE);
        for(int i=-5;i<=5;i++) {dot(x+i,y+1,TFT_WHITE);dot(x+i,y+2,sky);}
        if(kind==InfoIcon::Storm) {
            if(frame%12<9) for(int i=0;i<5;i++) dot(x+1-i%3,9+i,gold);
        } else if(kind==InfoIcon::Snow || kind==InfoIcon::Rain) {
            for(int i=0;i<4;i++) {
                int py=9+(frame+2*i)%5, px=4+i*4;
                if(kind==InfoIcon::Snow) dot(px+int(frame/2%2),py,TFT_WHITE);
                else {dot(px,py,sky);dot(px-1,py+1,0x447f);}
            }
        }
    }
    for(int y=0;y<14;y++) for(int x=0;x<20;) {
        int left=x++;
        while(x<20 && pixels[y][x]==pixels[y][left]) x++;
        tft.fillRect(12+left*4,95+y*4,(x-left)*4,4,pixels[y][left]?pixels[y][left]:navy);
    }
}

static void draw(const Model &m,const LocalTime &lt,uint32_t now,time_t epoch,bool online,bool live,bool force) {
    static uint32_t last;
    static String old[6];
    if(!force && now-last<200) return;
    last=now;
    if(force) { tft.fillScreen(navy); tft.drawFastHLine(12,182,216,0x33b3); }
    auto line=[&](int slot,int x,int y,int w,int h,int baseline,const uint8_t *font,const String &s,uint16_t colour){
        if(!force && old[slot]==s) return;
        old[slot]=s;
        tft.fillRect(x,y,w,h,navy);
        if(s.length()) text(font,s,x+w/2,baseline,colour,navy,C_BASELINE,false);
    };
    line(0,0,0,240,28,21,U_STATUS,!online?"Wi-Fi disconnected":live?"PC connected":"PC disconnected",live?0x56fa:gold);
    char clock[16]="--:--";
    if(lt.synced) snprintf(clock,sizeof clock,"%d:%02d",(lt.hour+11)%12+1,lt.min);
    String stamp=clock;
    if(lt.synced) stamp+=lt.hour<12?" AM":" PM";
    if(force || old[1]!=stamp) {
        old[1]=stamp;
        tft.fillRect(0,28,240,66,navy);
        const char *period=lt.hour<12?"AM":"PM";
        int digits=textWidth(W_TIME,clock);
        int x=(240-digits-(lt.synced?8+textWidth(W_TIME,period):0))/2;
        text(W_TIME,clock,x,79,TFT_WHITE,navy,L_BASELINE,false);
        if(lt.synced) text(W_TIME,period,x+digits+8,79,TFT_WHITE,navy,L_BASELINE,false);
    }
    const WeatherNow &wx=infoState().weatherNow();
    bool enabled=weatherEnabled() && *deviceOwm() && *deviceLoc();
    bool show=enabled && infoState().hasWeather(now);
    static bool had=false;
    if(show!=had) { had=show; force=true; tft.fillRect(0,94,240,60,navy); }
    String detail;
    if(show) {
        icon(weatherIcon(wx),now/220);
        String temp=String(wx.temp)+"\xC2\xB0" "C";
        line(2,92,94,148,60,140,W_TEMP,temp,TFT_WHITE);
        const WeatherRange &range=weatherRange();
        if(!online) detail="Weather out of date";
        else if(range.at && now-range.at<Info::FORECAST_FRESH_MS)
            detail=String("Next 24h  H ")+range.high+"  L "+range.low+" C";
        else detail=String("Feels like ")+wx.feels+" C";
    } else {
        line(2,0,94,240,60,130,U_STATUS,!weatherEnabled()?"Weather disabled":!enabled?"Weather not set up":!online?"Weather offline":
             fetchDiag().wxCode==0?"Getting weather...":"Weather unavailable",TFT_WHITE);
        detail=!weatherEnabled()?"":!enabled?"Set key and city in settings":fetchDiag().wxCode==401?"Check OpenWeather key":"";
    }
    line(3,0,154,240,26,172,U_STATUS,detail,sky);
    int h=0,w=0;
    uint32_t synced=savedUsage(h,w);
    if(m.hasLimits()) {
        h=100-m.limit5h().pct; w=100-m.limit7d().pct;
        synced=lt.synced?uint32_t(epoch)-m.limitsAgeMs(now)/1000:0;
    }
    bool known=m.hasLimits() || synced;
    String sync=known?"Last known allowances":"Waiting for first sync";
    if(synced && lt.synced && epoch>=synced) {
        uint32_t mins=(epoch-synced)/60;
        sync=mins<1?String("Synced just now"):String("Last sync ")+(mins<60?String(mins)+"m":mins<1440?String(mins/60)+"h":String(mins/1440)+"d")+" ago";
    }
    line(4,0,185,240,22,201,U_STATUS,sync,sky);
    String footer=known?String("5h ")+h+"%  Week "+w+"%":String("5h --  Week --");
    line(5,0,207,240,33,232,U_TIMER,footer,TFT_WHITE);
}
}
