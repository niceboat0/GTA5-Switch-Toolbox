#include "ui.h"
#include <stdio.h>
#include <string.h>

#define T(v,chinese,english) ((v)->en ? (english) : (chinese))

static UiEvent event(int a,int p) { UiEvent e={a,p}; return e; }
static void rect(const UiCanvas *c,int x,int y,int w,int h,uint32_t col) {
    if (w>0 && h>0) c->rect(c->ctx,x,y,w,h,col);
}
static void roundrect(const UiCanvas *c,int x,int y,int w,int h,int r,uint32_t col) {
    if (r>h/2) r=h/2;
    if (r>w/2) r=w/2;
    rect(c,x,y+r,w,h-2*r,col);
    for (int j=0;j<r;j++) {
        int d=r-j-1, inset=r;
        /* Find the horizontal circle extent using integer arithmetic. */
        int extent=0;
        while ((extent+1)*(extent+1)+d*d<r*r) extent++;
        inset=r-extent;
        rect(c,x+inset,y+j,w-2*inset,1,col);
        rect(c,x+inset,y+h-j-1,w-2*inset,1,col);
    }
}
static void text(const UiCanvas *c,int x,int y,int size,const char *s,uint32_t col) {
    if (s && *s) c->text(c->ctx,x,y,size,s,col);
}
static int next_char(const char *s) {
    unsigned char a=(unsigned char)*s;
    if (!a) return 0;
    int n=a<128?1:(a&224)==192?2:(a&240)==224?3:(a&248)==240?4:1;
    for (int k=1;k<n;k++) if (!s[k] || ((unsigned char)s[k]&192)!=128) return 1;
    return n;
}
/* Every external filename, translation and error message is width constrained. */
static void fit(const UiCanvas *c,int x,int y,int size,int width,const char *s,uint32_t col) {
    if (!s || width<=0) return;
    if(!strchr(s,'\n') && c->measure(c->ctx,s,size)<=width) {text(c,x,y,size,s,col);return;}
    char b[768]; size_t n=0;int width_used=0;
    while (*s && *s!='\n' && n+8<sizeof(b)) {
        int k=next_char(s);char ch[5]={0};memcpy(ch,s,(size_t)k);
        int advance=c->measure(c->ctx,ch,size);
        if (width_used+advance>width-((s[k] && s[k]!='\n')?c->measure(c->ctx,"...",size):0)) break;
        memcpy(b+n,s,(size_t)k);n+=(size_t)k; s+=k;width_used+=advance;
    }
    if (*s && *s!='\n') { memcpy(b+n,"...",3); n+=3; }
    b[n]=0; text(c,x,y,size,b,col);
}
static const char *next_line(const UiCanvas *c,const char *s,char b[768],int size,int width) {
        size_t n=0,last_space=0;int width_used=0;const char *resume=NULL;
        while (*s && *s!='\n' && n+5<768) {
            int k=next_char(s);char ch[5]={0};memcpy(ch,s,(size_t)k);
            int advance=c->measure(c->ctx,ch,size);
            if (width_used+advance>width && n) {
                if(resume && last_space>=n/2) {n=last_space;s=resume;}
                break;
            }
            if(*s==' ') {last_space=n;resume=s+1;}
            memcpy(b+n,s,(size_t)k);n+=(size_t)k; s+=k;width_used+=advance;
        }
        b[n]=0;
        if (*s=='\n') s++;
        return s;
}
static void paragraph(const UiCanvas *c,int x,int y,int size,int width,int max_lines,
                      const char *s,uint32_t col,int skip) {
    if (!s) return;
    for (int line=0;*s && line<max_lines+skip;line++) {
        char b[768];s=next_line(c,s,b,size,width);
        if (line>=skip) text(c,x,y+(line-skip)*(size+9),size,b,col);
    }
}
int ui_report_max_scroll(const UiCanvas *c,const char *s) {
    if(!s) return 0;
    int lines=0;char b[768];
    while(*s) {s=next_line(c,s,b,17,842);lines++;}
    return lines>9?lines-9:0;
}
static void hit(const UiCanvas *c,int x,int y,int w,int h,int a,int p) {
    if (c->hit) c->hit(c->ctx,x,y,w,h,event(a,p));
}
#include "ui_art.h"

static void centered(const UiCanvas *c,int x,int y,int w,int z,const char *label,uint32_t color) {
    if(!label)return;
    int width=c->measure(c->ctx,label,z);
    fit(c,x+(width<w?(w-width)/2:0),y,z,w,label,color);
}
static void button(const UiCanvas *c,int x,int y,int w,const char *label,int focused,
                   int primary,int disabled,int danger) {
    int strong=primary && !disabled;
    uint32_t key=danger?UI_ERROR:UI_ACCENT;
    uint32_t bg=disabled?UI_RGB(230,235,241):strong?key:focused?UI_SELECTED:UI_SURFACE;
    uint32_t fg=disabled?UI_RGB(117,130,150):strong?UI_SURFACE:danger?UI_ERROR:UI_TEXT;
    if(focused && !disabled)outline(c,x-4,y-4,w+8,58,16,3,key,UI_BG);
    if(!strong && !disabled)outline(c,x,y,w,50,12,1,UI_BORDER,bg);
    else roundrect(c,x,y,w,50,12,bg);
    int z=label && c->measure(c->ctx,label,17)>w-18?15:17;
    centered(c,x+8,y+(48-z)/2,w-16,z,label,fg);
}

void ui_reset(UiState *s,int page,int section) {
    memset(s,0,sizeof(*s)); s->page=page; s->section=section;s->topbar=page;
}
void ui_clamp(UiState *s,const UiView *v) {
    if (s->selected>=v->row_count) s->selected=v->row_count>0?v->row_count-1:0;
    if (s->selected<0) s->selected=0;
    if (s->button>=v->button_count) s->button=0;
    if(s->page==UI_HOME){s->scroll=0;return;}
    if (s->scroll>s->selected) s->scroll=s->selected;
    if (s->selected>=s->scroll+4) s->scroll=s->selected-3;
    int max_scroll=v->row_count>4?v->row_count-4:0;
    if(s->scroll>max_scroll) s->scroll=max_scroll;
    if(s->scroll<0) s->scroll=0;
    if (!v->row_count && s->focus==UI_LIST) s->focus=v->button_count?UI_BUTTONS:UI_SECTIONS;
    if(s->focus==UI_BUTTONS && v->button_count && v->buttons[s->button].disabled) {
        for(int i=1;i<v->button_count;i++) {
            int next=(s->button+i)%v->button_count;
            if(!v->buttons[next].disabled) {s->button=next;break;}
        }
    }
}
static int next_button(const UiView *v,int start,int dir) {
    for(int n=0;n<v->button_count;n++) {
        start=(start+v->button_count+dir)%v->button_count;
        if (!v->buttons[start].disabled) return start;
    }
    return 0;
}
static void topbar_focus(UiState *s) {s->focus=UI_TOPBAR;s->topbar=s->page;}
UiEvent ui_input(UiState *s,const UiView *v,unsigned keys) {
    ui_clamp(s,v);
    if(v->dialog) {
        if(keys&UI_BACK) return event(UI_DIALOG_CANCEL,0);
        if(keys&UI_ACCEPT) return event(v->dialog==1?UI_DIALOG_OK:UI_DIALOG_CANCEL,0);
        return event(0,0);
    }
    if(keys&UI_BACK) {
        if(s->focus==UI_TOPBAR) return event(UI_GO_PAGE,UI_HOME);
        topbar_focus(s);return event(0,0);
    }
    if(keys&UI_PREV) return event(UI_GO_PAGE,(s->page+UI_PAGE_COUNT-1)%UI_PAGE_COUNT);
    if(keys&UI_NEXT) return event(UI_GO_PAGE,(s->page+1)%UI_PAGE_COUNT);
    if(s->focus==UI_TOPBAR) {
        if(keys&UI_LEFT) s->topbar=(s->topbar+UI_PAGE_COUNT-1)%UI_PAGE_COUNT;
        else if(keys&UI_RIGHT) s->topbar=(s->topbar+1)%UI_PAGE_COUNT;
        if(keys&UI_DOWN) {
            if(s->topbar!=s->page)return event(UI_GO_PAGE,s->topbar);
            s->focus=v->row_count?UI_LIST:v->button_count?UI_BUTTONS:UI_SECTIONS;
            ui_clamp(s,v);return event(0,0);
        }
        if(keys&UI_ACCEPT) return event(UI_BROWSE_PAGE,s->topbar);
        return event(0,0);
    }
    if((keys&UI_ACTIONS) && v->button_count) {
        s->focus=s->focus==UI_BUTTONS?(v->row_count?UI_LIST:UI_SECTIONS):UI_BUTTONS;
        if(v->button_count && v->buttons[s->button].disabled) s->button=next_button(v,s->button,1);
        return event(0,0);
    }
    if(s->page==UI_HOME) {
        int cols=v->row_count>4?3:2;
        if(!v->row_count)return event(0,0);
        if((keys&UI_UP) && s->selected<cols) {topbar_focus(s);return event(0,0);}
        if((keys&UI_LEFT) && s->selected%cols)s->selected--;
        if((keys&UI_RIGHT) && (s->selected+1)%cols && s->selected+1<v->row_count)s->selected++;
        if((keys&UI_UP) && s->selected>=cols)s->selected-=cols;
        if((keys&UI_DOWN) && s->selected+cols<v->row_count)s->selected+=cols;
        if(keys&UI_ACCEPT)return v->rows[s->selected].event;
        return event(0,0);
    }
    if(s->focus==UI_SECTIONS) {
        if(keys&UI_UP) {topbar_focus(s);return event(0,0);}
        int dir=(keys&UI_LEFT)?-1:(keys&UI_RIGHT)?1:0;
        if(dir && v->section_count>1) return event(UI_GO_SECTION,(s->section+dir+v->section_count)%v->section_count);
        if(keys&(UI_DOWN|UI_ACCEPT)) s->focus=v->row_count?UI_LIST:UI_BUTTONS;
    } else if(s->focus==UI_BUTTONS) {

        if(keys&UI_LEFT) s->button=next_button(v,s->button,-1);
        if(keys&UI_RIGHT) s->button=next_button(v,s->button,1);
        if(keys&UI_UP) s->focus=v->row_count?UI_LIST:UI_SECTIONS;
        if(keys&UI_ACCEPT && v->button_count && !v->buttons[s->button].disabled) return v->buttons[s->button].event;
    } else {
        if(keys&UI_UP) { if(s->selected>0) s->selected--; else if(v->section_count>1) s->focus=UI_SECTIONS; else topbar_focus(s); }
        if(keys&UI_DOWN) { if(s->selected+1<v->row_count) s->selected++; else if(v->button_count) s->focus=UI_BUTTONS; }
        if(keys&UI_ACCEPT && v->row_count && !v->rows[s->selected].disabled) return v->rows[s->selected].event;
    }
    ui_clamp(s,v); return event(0,0);
}

/* One tap on release. A drag, long hold or extra finger never repeats actions. */
UiTouchResult ui_touch(UiTouch *t,UiState *s,const UiView *v,int count,int id,int x,int y) {
    UiTouchResult r={0};
    if(count==0) {
        if(t->active==1 && !t->dragged && t->page==v->page && t->section==v->section && t->dialog==v->dialog) {r.tap=1;r.x=t->start_x;r.y=t->start_y;}
        memset(t,0,sizeof(*t));return r;
    }
    if(count!=1 || t->active==-1) {t->active=-1;return r;}
    if(!t->active) {
        t->active=1;t->id=id;t->start_x=x;t->start_y=y;t->last_y=y;
        t->page=v->page;t->section=v->section;t->dialog=v->dialog;
        if(v->dialog && x>=219 && x<1082 && y>=227 && y<521) t->area=2;
        else if(!v->dialog && v->page!=UI_HOME && x>=40 && x<800 && y>=215 && y<551) t->area=1;
        return r;
    }
    if(id!=t->id || t->page!=v->page || t->section!=v->section || t->dialog!=v->dialog) {t->active=-1;return r;}
    int dx=x-t->start_x,dy=y-t->start_y;
    if(dx>12 || dx<-12 || dy>12 || dy<-12) t->dragged=1;
    if(t->dragged && t->area && (dy>12 || dy<-12 || t->carry)) {
        t->carry+=t->last_y-y;
        int step=t->area==2?26:52,lines=t->carry/step;t->carry-=lines*step;
        if(t->area==2) {r.report_lines=lines;r.changed=lines!=0;}
        else if(lines && v->row_count>4) {
            int old=s->scroll,next=old+lines,max=v->row_count-4;
            if(next<0) next=0;
            if(next>max) next=max;
            s->scroll=next;s->selected+=next-old;s->focus=UI_LIST;
            ui_clamp(s,v);r.changed=old!=next;
        }
    }
    t->last_y=y;return r;
}

static void topbar(const UiCanvas *c,const UiState *s,const UiView *v) {
    static const char *zh[]={"总览","脚本模组","DLC 管理","画质设置","存档","电台","高级工具"};
    static const char *en[]={"Overview","Scripts","DLC","Graphics","Saves","Radio","Advanced"};
    rect(c,0,0,1280,76,UI_SURFACE);
    rect(c,0,75,1280,1,UI_BORDER);
    for(int j=0;j<28;j++) {
        rect(c,38+j/2,24+j,9,1,UI_ACCENT);
        rect(c,65-j/2,24+j,9,1,UI_ACCENT);
    }
    rect(c,55,24,4,4,UI_ACCENT);
    text(c,86,19,19,"GTA V",UI_TEXT);
    text(c,86,42,11,"T O O L B O X",UI_ACCENT);
    rect(c,198,23,1,30,UI_BORDER);
    for(int i=0;i<UI_PAGE_COUNT;i++) {
        int x=220+i*146,active=s->page==i,focus=s->focus==UI_TOPBAR && s->topbar==i;
        if(focus)roundrect(c,x+5,14,134,47,13,UI_ACCENT);
        centered(c,x+6,27,132,18,v->en?en[i]:zh[i],focus?UI_SURFACE:active?UI_ACCENT:UI_MUTED);
        if(active)roundrect(c,x+51,71,42,4,2,UI_ACCENT);
        hit(c,x,7,144,65,UI_GO_PAGE,i);
    }
}
static int cue(const UiCanvas *c,int x,const char *key,const char *label) {
    int w=c->measure(c->ctx,key,14)+16;
    if(w<27)w=27;
    roundrect(c,x,679,w,26,8,UI_TEXT);
    centered(c,x+2,683,w-4,14,key,UI_SURFACE);
    int len=c->measure(c->ctx,label,15);
    fit(c,x+w+9,682,15,180,label,UI_MUTED);
    return x+w+9+len+31;
}
static void footer(const UiCanvas *c,const UiState *s,const UiView *v) {
    rect(c,0,662,1280,58,UI_SURFACE);
    rect(c,0,662,1280,1,UI_BORDER);
    int x=40;
    if(s->focus==UI_TOPBAR) {
        x=cue(c,x,T(v,"左右","Left / Right"),T(v,"选择页面","Choose page"));
        x=cue(c,x,"A",T(v,"打开","Open"));
        x=cue(c,x,T(v,"下","Down"),T(v,"进入内容","Enter page"));
        cue(c,x,"B",T(v,"返回总览","Overview"));
    } else {
        x=cue(c,x,"L / R",T(v,"切换页面","Switch page"));
        x=cue(c,x,"A",s->page==UI_HOME?T(v,"打开","Open"):T(v,"确认","Select"));
        x=cue(c,x,"B",T(v,"顶部导航","Navigation"));
        if(s->page!=UI_HOME && v->button_count)cue(c,x,"X",T(v,"操作栏","Actions"));
    }
    fit(c,1163,683,14,75,"v7.3.0",UI_MUTED);
}
static void dashboard(const UiCanvas *c,const UiState *s,const UiView *v) {
    coast(c,40,98);
    text(c,70,127,14,"G T A   V    /    S W I T C H",UI_ACCENT);
    text(c,68,155,v->en?35:40,T(v,"洛圣都工具箱","Los Santos Toolbox"),UI_TEXT);
    fit(c,71,223,17,416,v->subtitle,UI_RGB(55,77,119));
    static const uint32_t ink[]={UI_ACCENT,UI_RGB(113,71,204),UI_RGB(6,122,129),
        UI_RGB(185,75,41),UI_RGB(185,53,115),UI_RGB(40,76,132)};
    int columns=v->row_count>4?3:2;
    int w=(1200-(columns-1)*18)/columns;
    for(int i=0;i<v->row_count && i<6;i++) {
        int x=40+(i%columns)*(w+18),y=310+(i/columns)*138;
        int sel=s->focus==UI_LIST && s->selected==i;
        uint32_t tile=sel?UI_ACCENT:UI_SURFACE;
        uint32_t badge=sel?UI_RGB(68,112,249):blend(UI_SURFACE,ink[i],11,100);
        roundrect(c,x,y+2,w,121,18,sel?UI_RGB(187,205,244):UI_RGB(224,230,240));
        roundrect(c,x,y,w,121,18,tile);
        roundrect(c,x+21,y+19,46,46,14,badge);
        symbol(c,x+31,y+29,i+1,sel?UI_SURFACE:ink[i],badge);
        fit(c,x+82,y+26,22,w-150,v->rows[i].title,sel?UI_SURFACE:UI_TEXT);
        fit(c,x+23,y+80,16,w-44,v->rows[i].subtitle,sel?UI_RGB(233,241,255):UI_MUTED);
        uint32_t ar=sel?UI_SURFACE:UI_RGB(126,145,173);
        stroke(c,x+w-43,y+42,x+w-29,y+28,2,ar);
        rect(c,x+w-42,y+28,15,2,ar);
        rect(c,x+w-29,y+28,2,15,ar);
        hit(c,x,y,w,121,UI_GO_PAGE,v->rows[i].event.param);
    }
    int x=48,y=606;
    uint32_t ink2=UI_MUTED;
    stroke(c,x,y+3,x+9,y,2,ink2);stroke(c,x+9,y,x+18,y+3,2,ink2);
    rect(c,x,y+3,2,10,ink2);rect(c,x+18,y+3,2,10,ink2);
    stroke(c,x,y+12,x+9,y+20,2,ink2);stroke(c,x+9,y+20,x+18,y+12,2,ink2);
    stroke(c,x+5,y+9,x+8,y+12,2,ink2);stroke(c,x+8,y+12,x+13,y+6,2,ink2);
    fit(c,82,606,16,1140,T(v,"修改资源包前，请完整备份 update.rpf 和 update2.rpf。","Back up update.rpf and update2.rpf before modifying game archives."),UI_MUTED);
}
static void tabs(const UiCanvas *c,const UiState *s,const UiView *v) {
    fit(c,40,93,32,338,v->title,UI_TEXT);
    fit(c,390,107,16,v->dirty?653:846,v->subtitle,UI_MUTED);
    if(v->dirty) {
        roundrect(c,1064,99,176,34,11,UI_RGB(255,236,204));
        centered(c,1070,106,164,15,T(v,"有未保存的修改","Unsaved changes"),UI_WARN);
    }
    int x=40;
    for(int i=0;i<v->section_count;i++) {
        int w=c->measure(c->ctx,v->sections[i],17)+48;
        if(w<132)w=132;
        if(w>244)w=244;
        int sel=i==s->section,focused=sel && s->focus==UI_SECTIONS;
        if(sel)roundrect(c,x,153,w,44,14,focused?UI_ACCENT:UI_SELECTED);
        centered(c,x+9,165,w-18,17,v->sections[i],focused?UI_SURFACE:sel?UI_ACCENT:UI_MUTED);
        hit(c,x,149,w,52,UI_GO_SECTION,i);
        x+=w+7;
    }
    if(v->row_count>0) {
        char count[48];
        snprintf(count,sizeof(count),"%02d   /   %02d",s->selected+1,v->row_count);
        int len=c->measure(c->ctx,count,15);
        fit(c,1238-len,166,15,len+1,count,UI_MUTED);
    }
}
static void items(const UiCanvas *c,const UiState *s,const UiView *v) {
    int visible=v->row_count<4?v->row_count:4;
    roundrect(c,40,215,748,visible*84,18,UI_SURFACE);
    for(int j=0;j<visible;j++) {
        int i=s->scroll+j,y=215+j*84,sel=i==s->selected;
        const UiRow *r=&v->rows[i];
        int focus=sel && s->focus==UI_LIST;
        int strong=focus && !r->disabled;
        uint32_t chip=r->tone?r->tone:UI_MUTED;
        if(sel) {
            roundrect(c,40,y,748,84,16,strong?UI_ACCENT:UI_SELECTED);
            if(!strong)roundrect(c,40,y+19,4,46,2,UI_ACCENT);
        } else if(j && i-1!=s->selected)rect(c,62,y,702,1,UI_BORDER);
        int bw=r->badge[0]?c->measure(c->ctx,r->badge,14)+24:0;
        if(bw>154)bw=154;
        fit(c,64,y+13,20,690-bw,r->title,strong?UI_SURFACE:r->disabled?UI_MUTED:UI_TEXT);
        fit(c,64,y+46,16,698,r->subtitle,strong?UI_RGB(234,241,255):UI_MUTED);
        if(bw) {
            uint32_t bg=strong?UI_SURFACE:blend(UI_SURFACE,chip,10,100);
            roundrect(c,766-bw,y+12,bw,28,10,bg);
            centered(c,773-bw,y+17,bw-14,14,r->badge,chip);
        }
        hit(c,40,y,748,84,UI_SELECT_ROW,i);
    }
    if(v->row_count>4) {
        int h=336*4/v->row_count;
        if(h<18)h=18;
        roundrect(c,796,215,4,336,2,UI_BORDER);
        roundrect(c,796,215+(336-h)*s->scroll/(v->row_count-4),4,h,2,UI_ACCENT);
    }
    const UiRow *r=&v->rows[s->selected];
    roundrect(c,812,215,428,336,18,UI_PANEL);
    symbol(c,837,236,s->page,UI_ACCENT,UI_PANEL);
    text(c,875,239,15,T(v,"当前选择","Selection"),UI_ACCENT);
    for(int j=0;j<3;j++)stroke(c,1171+j*12,257,1182+j*12,236,4,UI_RGB(195,213,251));
    int title_lines=(strchr(r->title,'\n') || c->measure(c->ctx,r->title,22)>377)?2:1;
    paragraph(c,837,274,22,377,2,r->title,UI_TEXT,0);
    const char *details=r->note[0]?r->note:r->subtitle;
    int y=title_lines==2?341:313,sz=16;
    int lines=0;char line[768];
    const char *p=details;
    while(*p && lines<=8){p=next_line(c,p,line,sz,377);lines++;}
    if(lines>(491-y)/25)sz=14;
    paragraph(c,837,y,sz,377,(494-y)/(sz+9),details,UI_RGB(56,76,108),0);
    rect(c,837,492,377,1,UI_RGB(198,214,241));
    fit(c,837,508,16,377,r->disabled?T(v,"当前项目不可用","Unavailable"):v->primary,r->disabled?UI_MUTED:UI_ACCENT);
}
static void empty_state(const UiCanvas *c,const UiState *s,const UiView *v) {
    roundrect(c,40,215,1200,336,20,UI_SURFACE);
    roundrect(c,75,252,62,62,18,UI_PANEL);
    symbol(c,93,270,s->page,UI_ACCENT,UI_PANEL);
    fit(c,160,263,26,1030,v->empty_title,UI_TEXT);
    paragraph(c,160,325,18,1026,4,v->empty_body,UI_MUTED,0);
    if(v->empty_path && *v->empty_path) {
        roundrect(c,159,455,1035,52,11,UI_BG);
        fit(c,178,469,17,996,v->empty_path,UI_ACCENT);
    }
}
static void action_bar(const UiCanvas *c,const UiState *s,const UiView *v) {
    int n=v->button_count;
    int w=n?(1200-12*(n-1))/n:0;
    for(int i=0;i<n;i++) {
        const UiButton *b=&v->buttons[i];
        int x=40+i*(w+12);
        button(c,x,571,w,b->label,s->focus==UI_BUTTONS && i==s->button,i==0,b->disabled,b->danger);
        if(!b->disabled)hit(c,x,571,w,50,UI_RUN_BUTTON,i);
    }
    if(v->status && *v->status) {
        uint32_t tone=v->status_tone?v->status_tone:UI_MUTED;
        disk(c,46,641,4,tone);
        fit(c,61,631,15,1178,v->status,tone);
    }
}
static void modal(const UiCanvas *c,const UiView *v) {
    int review=v->dialog==1;
    rect(c,0,0,1280,720,UI_RGB(23,39,68));
    roundrect(c,180,93,920,534,22,UI_SURFACE);
    roundrect(c,219,128,6,20,3,UI_ACCENT);
    text(c,238,128,15,review?T(v,"操作确认","Review change"):T(v,"详细信息","Details"),UI_ACCENT);
    fit(c,218,160,30,842,v->dialog_title,UI_TEXT);
    rect(c,219,217,842,1,UI_BORDER);
    paragraph(c,219,238,17,842,9,v->dialog_body,UI_RGB(50,68,95),v->dialog_scroll);
    /* The adapter measures each report once, when opening it. */
    int max=v->dialog_max_scroll;
    if(max>0) {
        int h=226*9/(9+max);
        if(h<16)h=16;
        roundrect(c,1076,238,4,226,2,UI_BORDER);
        roundrect(c,1076,238+(226-h)*v->dialog_scroll/max,4,h,2,UI_ACCENT);
        text(c,219,482,14,T(v,"上下滚动查看全文","Scroll up or down for the full text"),UI_MUTED);
    }
    hit(c,0,0,1280,720,UI_NO_EVENT,0);
    if(review) {
        button(c,219,536,411,T(v,"B   取消","B   Cancel"),0,0,0,0);
        button(c,650,536,411,v->dialog_confirm?v->dialog_confirm:T(v,"A   确认执行","A   Confirm"),0,1,0,0);
        hit(c,219,536,411,50,UI_DIALOG_CANCEL,0);hit(c,650,536,411,50,UI_DIALOG_OK,0);
    } else {
        button(c,219,536,842,T(v,"A / B   关闭","A / B   Close"),0,1,0,0);
        hit(c,219,536,842,50,UI_DIALOG_CANCEL,0);
    }
}
void ui_render(const UiCanvas *c,UiState *s,const UiView *v) {
    ui_clamp(s,v);
    if(v->dialog){modal(c,v);return;}
    rect(c,0,0,1280,720,UI_BG);
    topbar(c,s,v);
    if(s->page==UI_HOME)dashboard(c,s,v);
    else {
        tabs(c,s,v);
        if(v->row_count)items(c,s,v);
        else empty_state(c,s,v);
        action_bar(c,s,v);
    }
    footer(c,s,v);
}
