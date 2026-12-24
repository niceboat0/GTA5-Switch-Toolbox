/* Original 1280 x 720 canvas art. All drawing is done with native spans.
 * Integer coordinates keep the home scene independent of file IO and fonts. */
#pragma once
static uint32_t blend(uint32_t a,uint32_t b,int k,int n) {
    if(k<=0)return a;
    if(k>=n)return b;
    unsigned u=(unsigned)(n-k),v=(unsigned)k,d=(unsigned)n;
    return UI_RGB(((a&255)*u+(b&255)*v)/d,
                  (((a>>8)&255)*u+((b>>8)&255)*v)/d,
                  (((a>>16)&255)*u+((b>>16)&255)*v)/d);
}
static void disk(const UiCanvas *c,int x,int y,int radius,uint32_t color) {
    int a=radius;
    for(int j=0;j<=radius;j++) {
        while(a*a+j*j>radius*radius)a--;
        rect(c,x-a,y-j,a*2+1,1,color);
        if(j)rect(c,x-a,y+j,a*2+1,1,color);
    }
}
static void stroke(const UiCanvas *c,int x,int y,int endx,int endy,int w,uint32_t col) {
    int dx=endx-x,dy=endy-y,ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    int len=ax>ay?ax:ay;
    if(!len){rect(c,x,y,w,w,col);return;}
    if(!ax || !ay) {
        rect(c,dx<0?endx:x,dy<0?endy:y,ax+w,ay+w,col);
        return;
    }
    for(int i=0;i<=len;i++)rect(c,x+dx*i/len,y+dy*i/len,w,w,col);
}
static void outline(const UiCanvas *c,int x,int y,int w,int h,int r,int weight,uint32_t ink,uint32_t paper) {
    roundrect(c,x,y,w,h,r,ink);
    roundrect(c,x+weight,y+weight,w-2*weight,h-2*weight,r-weight,paper);
}
static void symbol(const UiCanvas *c,int x,int y,int type,uint32_t ink,uint32_t bg) {
#define SEG(a,b,d,e) stroke(c,x+(a),y+(b),x+(d),y+(e),2,ink)
    switch(type) {
        case UI_MODS:
            SEG(7,6,1,12);SEG(1,12,7,18);
            SEG(18,6,24,12);SEG(24,12,18,18);SEG(15,2,10,22);break;
        case UI_DLC:
            SEG(1,6,12,1);SEG(12,1,23,6);SEG(23,6,12,12);SEG(1,6,12,12);
            SEG(1,6,1,18);SEG(1,18,12,24);SEG(12,24,23,18);SEG(23,18,23,6);
            SEG(12,12,12,24);SEG(7,4,17,9);break;
        case UI_GRAPHICS:
            outline(c,x,y+2,26,18,4,2,ink,bg);
            SEG(12,19,12,22);SEG(5,23,19,23);
            SEG(5,14,11,8);SEG(11,8,15,12);SEG(15,12,18,9);SEG(18,9,21,12);break;
        case UI_SAVES:
            SEG(2,2,17,2);SEG(17,2,22,7);SEG(22,7,22,22);
            SEG(22,22,2,22);SEG(2,22,2,2);
            SEG(7,3,7,8);SEG(7,8,15,8);SEG(15,8,15,3);
            SEG(7,22,7,14);SEG(7,14,17,14);SEG(17,14,17,22);break;
        case UI_RADIO:
            SEG(3,7,20,1);
            outline(c,x,y+7,26,17,4,2,ink,bg);
            disk(c,x+8,y+15,5,ink);disk(c,x+8,y+15,3,bg);
            SEG(16,12,20,12);SEG(16,17,19,17);break;
        case UI_ADVANCED:
            for(int j=0;j<3;j++) {
                int xx=j==1?17:7;
                SEG(1,4+j*8,23,4+j*8);
                disk(c,x+xx,y+4+j*8,4,ink);disk(c,x+xx,y+4+j*8,2,bg);
            }
            break;
        default:
            for(int a=0;a<2;a++)for(int b=0;b<2;b++)roundrect(c,x+14*a,y+14*b,11,11,3,ink);
    }
#undef SEG
}
/* Each frond follows its own quadratic arc, with tapered leaflets. */
static void palm(const UiCanvas *c,int x,int y,int h,int lean,uint32_t ink) {
    for(int i=0;i<h;i++) {
        int tx=x+lean*i*i/(h*h),w=2+h/42+i/38;
        rect(c,tx-w/2,y+i,w,1,ink);
    }
    static const int leaves[][4]={
        {-26,-40,-55,-25},{28,-44,48,-17},{-45,-20,-77,4},
        {44,-30,75,-3},{-50,2,-60,38},{48,-6,57,32},
        {-25,8,-23,52},{22,2,31,45},{-8,-33,9,-50}
    };
    for(int k=0;k<9;k++){
        const int *a=leaves[k];
        int px=x,py=y;
        for(int t=1;t<=24;t++) {
            int d=2*t*(24-t),u=t*t;
            int xx=x+(d*a[0]+u*a[2])*h/(576*135);
            int yy=y+(d*a[1]+u*a[3])*h/(576*135);
            int w=1+(24-t)*h/1500;
            stroke(c,px,py,xx,yy,w,ink);
            if(t>1 && t<23) {
                int size=(28-t)*h/218+(t%3);
                int side=a[2]>0?1:-1;
                stroke(c,xx,yy,xx+side*size/2,yy+size,1+h/120,ink);
                if(t%2)stroke(c,xx,yy,xx+side*size,yy-size/3,1+h/120,ink);
            }
            px=xx;py=yy;
        }
    }
    disk(c,x,y,2+h/30,ink);
}
static void ridge(const UiCanvas *c,int left,int top,const int points[][2],int count,int bottom,uint32_t col) {
    for(int j=1;j<count;j++) {
        int x0=points[j-1][0],x1=points[j][0],y0=points[j-1][1],y1=points[j][1];
        for(int x=x0;x<x1;x++) {
            int y=y0+(y1-y0)*(x-x0)/(x1-x0);
            if(y<bottom)rect(c,left+x,top+y,1,bottom-y,col);
        }
    }
}
static void coast(const UiCanvas *c,int x,int y) {
    /* A pale glow on the left gives way to a terraced waterfront. */
    const uint32_t sky=UI_RGB(220,234,255),mist=UI_RGB(183,213,255);
    const uint32_t peach=UI_RGB(255,147,106),navy=UI_RGB(20,44,102);
    roundrect(c,x,y,1200,190,22,sky);
    for(int i=0;i<190;i++) {
        int inset=0,d=i<22?21-i:i>=168?i-168:0;
        while((22-inset)*(22-inset)+d*d>484)inset++;
        rect(c,x+580,y+i,1200-580-inset,1,blend(mist,UI_RGB(250,236,215),i,152));
    }
    for(int j=0;j<95;j++) {
        int light=j<76?j:76;
        for(int i=0;i<60;i++) {
            int l=340+i*4;
            rect(c,x+l,y+j*2,4,2,blend(blend(sky,mist,i,60),UI_RGB(250,236,215),light*i,76*60));
        }
    }
    disk(c,x+931,y+83,58,UI_RGB(255,238,200));
    disk(c,x+931,y+83,54,peach);
    for(int i=0;i<5;i++)rect(c,x+876,y+89+i*8,110,i+1,UI_RGB(255,226,183));
    const uint32_t cloud=UI_RGB(243,248,255);
    roundrect(c,x+649,y+41,86,4,2,cloud);roundrect(c,x+679,y+33,80,4,2,cloud);
    roundrect(c,x+989,y+49,60,3,1,cloud);roundrect(c,x+536,y+70,62,3,1,cloud);
    static const int hills[][2]={{345,159},{417,143},{454,146},{507,126},{559,129},{631,86},{658,95},{692,84},{718,108},{750,89},{802,103},{865,92},{911,117},{960,108},{1032,66},{1065,81},{1125,65},{1200,91}};
    static const int mid[][2]={{390,161},{506,142},{548,147},{609,119},{639,129},{713,110},{778,129},{855,119},{940,141},{1043,97},{1089,108},{1148,80},{1200,98}};
    ridge(c,x,y,hills,(int)(sizeof(hills)/sizeof(hills[0])),155,UI_RGB(159,185,244));
    ridge(c,x,y,mid,(int)(sizeof(mid)/sizeof(mid[0])),156,UI_RGB(110,149,229));
    for(int i=0;i<49;i++) {
        int xx=605+i*10,h=8+(i*47%23);
        rect(c,x+xx,y+156-h,9+i%5,h,UI_RGB(93,134,221));
    }
    static const int blocks[][3]={{669,15,32},{684,22,52},{710,19,72},{730,12,41},{745,26,98},{774,19,65},{794,29,113},{823,15,60},{841,25,82},{869,19,39},{890,22,51},{916,10,33},{931,26,23},{961,14,44},{980,19,37},{1001,29,24}};
    for(int j=0;j<16;j++) {
        int xx=x+blocks[j][0],w=blocks[j][1],h=blocks[j][2],yy=y+155-h;
        uint32_t face=j%2?UI_RGB(43,84,175):UI_RGB(53,100,201);
        rect(c,xx,yy,w,h,face);
        rect(c,xx+w*2/3,yy,w-w*2/3,h,UI_RGB(106,154,237));
        if(j==6 || j==4) {
            rect(c,xx+4,yy-6,w-8,7,face);
            rect(c,xx+9,yy-11,w-18,6,face);
            rect(c,xx+w/2,yy-21,2,12,face);
        }
        if(j==8)rect(c,xx+4,yy-8,w-8,9,face);
        for(int k=6;k<h-3;k+=7) {
            if(j%3==0)rect(c,xx+3,yy+k,w-6,2,UI_RGB(150,188,251));
            else for(int a=3;a<w*2/3-1;a+=5)if((k+a+j)%3)rect(c,xx+a,yy+k,2,3,UI_RGB(164,198,255));
        }
    }
    static const int shore[][2]={{267,190},{366,165},{492,154},{555,158},{645,144},{740,149},{837,143},{906,152},{1001,150},{1050,135},{1162,117},{1200,121}};
    ridge(c,x,y,shore,(int)(sizeof(shore)/sizeof(shore[0])),162,UI_RGB(53,99,192));
    for(int i=0;i<28;i++) {
        int l=376-i*5;
        rect(c,x+l,y+162+i,1130-l,1,blend(UI_RGB(158,211,252),UI_RGB(92,153,237),i,27));
    }
    for(int i=0;i<29;i++) {
        int xx=428+(i*137)%650,yy=163+(i*11)%25;
        rect(c,x+xx,y+yy,12+i%27,1,UI_RGB(202,232,255));
    }
    for(int i=0;i<7;i++)rect(c,x+886+(i*17)%28,y+164+i*4,79-i*7,2,UI_RGB(255,218,171));
    static const int front[][2]={{758,190},{810,184},{886,185},{944,175},{972,177},{1040,150},{1096,154},{1150,119},{1200,108}};
    ridge(c,x,y,front,(int)(sizeof(front)/sizeof(front[0])),169,navy);
    for(int i=0;i<21;i++) {
        int l=995-i*11,d=i,inset=0;
        while((22-inset)*(22-inset)+d*d>484)inset++;
        rect(c,x+l,y+169+i,1200-l-inset,1,navy);
    }
    palm(c,x+1103,y+52,104,19,navy);palm(c,x+1163,y+81,59,-7,navy);
    palm(c,x+1034,y+107,53,-9,navy);
    palm(c,x+589,y+105,51,5,UI_RGB(48,86,164));
    palm(c,x+551,y+126,33,-2,UI_RGB(48,86,164));
    for(int j=0;j<3;j++){
        int bx=x+494+j*29,by=y+(j==1?46:53+j*5);
        stroke(c,bx,by,bx+7,by+4,2,UI_RGB(55,96,161));
        stroke(c,bx+7,by+4,bx+14,by-1,2,UI_RGB(55,96,161));
    }
}
