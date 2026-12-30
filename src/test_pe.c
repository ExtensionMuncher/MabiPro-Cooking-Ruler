/* Linux x86-64 smoke test of the actual linked PE machine code.
 * Maps our own EXE, supplies mock Win32 APIs, calls the entry point.
 * Does NOT emulate Windows window manager or actual GDI output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/mman.h>
#include "win.h"
#include "update_win.h"
#include "model.h"
#include "recipes_data.h"
#define MS __attribute__((ms_abi))
typedef LRESULT (MS *Callback)(HWND,UINT,WPARAM,LPARAM);
typedef struct {int id,x,y,w,h,visible,checked;DWORD ex;char text[32768],cls[32];Callback cb;int selected,items,enabled;intptr_t data[RECIPE_COUNT+16];char list[RECIPE_COUNT+16][256];} Window;
static Window windows[64];static int count;static Callback panel_cb,ruler_cb;static Window *panel,*overlay;
static POINT cursor={100,100};static int labels,tick_count,ticks[8],min_ink,max_ink,max_text_height;static char text_log[2048];static int timer_started,modal_calls,update_checks,update_prompts,update_errors,offer_mode,http_offset,no_rich,rich_streams,rich_zoom,rich_bg,stored_theme=-1,initial_dark,theme_reads,theme_writes;
static Window *get(int id){for(int i=0;i<count;i++)if(windows[i].id==id)return &windows[i];abort();}
static void command(int id,int note){panel_cb(panel,WM_COMMAND,(WPARAM)(id|(note<<16)),0);}
static void edit(int id,const char *s){strcpy(get(id)->text,s);command(id,EN_CHANGE);}
static void draw(void){labels=0;tick_count=0;min_ink=999;max_ink=0;max_text_height=0;text_log[0]=0;ruler_cb(overlay,WM_PAINT,0,0);}
static MS uint64_t noop(void){return 1;}
static MS void exit_mock(UINT n){assert(n==0);puts("PASS: automatic update check/prompt path and safe failed-download behavior in selected mock scenario.");puts("PASS: compiled PE entry, settings creation, percentage changes, painting calls, invalid totals, resize, lock, nudge, drag, hide/show and shutdown under mock Win32 APIs.");exit(0);}
static MS uint16_t reg_mock(const WNDCLASSA *wc){if(strstr(wc->lpszClassName,"Settings"))panel_cb=(Callback)wc->lpfnWndProc;else ruler_cb=(Callback)wc->lpfnWndProc;return 1;}
static MS HWND create_mock(DWORD ex,const char *cls,const char *text,DWORD style,int x,int y,int w,int h,HWND parent,HMENU menu,HINSTANCE inst,void *unused){
    (void)parent;(void)inst;(void)unused;assert(count<64);Window *v=&windows[count++];*v=(Window){.id=(int)(intptr_t)menu,.x=x,.y=y,.w=w,.h=h,.visible=(style&WS_VISIBLE)!=0,.ex=ex};strcpy(v->text,text);strcpy(v->cls,cls);v->selected=-1;v->enabled=1;
    if(!strcmp(cls,"MabiProRulerSettings")){panel=v;v->cb=panel_cb;}if(!strcmp(cls,"MabiProRulerOverlay")){overlay=v;v->cb=ruler_cb;}return v;
}
static MS HINSTANCE library_mock(const char *name,HANDLE file,DWORD flags){assert(!strcmp(name,"msftedit.dll")&&!file&&flags==0x800);return no_rich?0:(HINSTANCE)1;}
static MS LONG reg_get(HANDLE h,const char *key,const char *value,DWORD flags,DWORD *type,void *out,DWORD *size){
    assert(h==(HANDLE)(intptr_t)(int32_t)0x80000001u&&!strcmp(key,"Software\\MabiProCookingRuler")&&!strcmp(value,"DarkMode")&&flags==0x10&&*size==4);(void)type;theme_reads++;
    if(stored_theme<0)return 2;
    *(DWORD*)out=(DWORD)stored_theme;return 0;
}
static MS LONG reg_create(HANDLE h,const char *key,DWORD reserved,char *cls,DWORD opts,DWORD access,void *sec,HANDLE *out,DWORD *disp){
    assert(h==(HANDLE)(intptr_t)(int32_t)0x80000001u&&!strcmp(key,"Software\\MabiProCookingRuler")&&!reserved&&!cls&&!opts&&access==2&&!sec&&!disp);*out=(HANDLE)42;return 0;
}
static MS LONG reg_set(HANDLE h,const char *name,DWORD reserved,DWORD type,const unsigned char *data,DWORD n){
    assert(h==(HANDLE)42&&!strcmp(name,"DarkMode")&&!reserved&&type==4&&n==4);
    stored_theme=(int)*(const DWORD*)data;assert(stored_theme==0||stored_theme==1);theme_writes++;return 0;
}
static MS LONG reg_close(HANDLE h){assert(h==(HANDLE)42);return 0;}
static MS HWND create_wide_mock(DWORD ex,const uint16_t *cls,const uint16_t *title,DWORD style,int x,int y,int w,int h,HWND parent,HMENU menu,HINSTANCE inst,void *unused){
    char c[32],t[32];int i=0;while(cls[i]&&i<31){c[i]=(char)cls[i];i++;}c[i]=0;i=0;while(title[i]&&i<31){t[i]=(char)title[i];i++;}t[i]=0;
    assert(!strcmp(c,"RICHEDIT50W"));return create_mock(ex,c,t,style,x,y,w,h,parent,menu,inst,unused);
}
static MS int caps_mock(HDC dc,int n){assert(dc&&n==88);return 144;}
static MS BOOL rect_mock(HWND h,RECT *r){Window *v=h;*r=(RECT){v->x,v->y,v->x+v->w,v->y+v->h};return 1;}
static MS BOOL client_mock(HWND h,RECT *r){Window *v=h;*r=(RECT){0,0,v->w,v->h};return 1;}
static MS BOOL pos_mock(HWND h,HWND z,int x,int y,int w,int ht,UINT f){(void)z;Window *v=h;if(!(f&SWP_NOMOVE)){v->x=x;v->y=y;}if(!(f&SWP_NOSIZE)){v->w=w;v->h=ht;}return 1;}
static MS BOOL show_mock(HWND h,int mode){((Window*)h)->visible=mode!=0;return 1;}
static MS int read_mock(HWND h,char *dest,int n){snprintf(dest,n,"%s",((Window*)h)->text);return strlen(dest);}
static MS BOOL write_mock(HWND h,const char *s){Window *v=h;assert(strlen(s)<sizeof v->text);strcpy(v->text,s);if(!strcmp(v->cls,"EDIT")&&v->id)command(v->id,EN_CHANGE);return 1;}
static MS BOOL enable_mock(HWND h,BOOL v){((Window*)h)->enabled=v;return 1;}
static MS LRESULT send_mock(HWND h,UINT m,WPARAM w,LPARAM l){Window *v=h;switch(m){
 case EM_SETZOOM:assert(!strcmp(v->cls,"RICHEDIT50W")&&w==2&&l==3);rich_zoom++;return 1;
 case EM_SETBKGNDCOLOR:rich_bg=(int)l;return 1;
 case EM_STREAMIN:{
    assert(!strcmp(v->cls,"RICHEDIT50W")&&w==SF_RTF);
    EDITSTREAM *e=(EDITSTREAM*)l;typedef DWORD(MS *Read)(uintptr_t,unsigned char*,LONG,LONG*);
    Read read=(Read)e->callback;int p=0;LONG n;do{assert(p+37<(int)sizeof(v->text));assert(!read(e->cookie,(unsigned char*)v->text+p,37,&n));assert(n>=0&&n<=37);p+=n;}while(n);v->text[p]=0;
    assert(!strncmp(v->text,"{\\rtf1",6)&&p>0&&v->text[p-1]=='}');rich_streams++;return p;
 }
 case BM_GETCHECK:return v->checked;
 case BM_SETCHECK:v->checked=(int)w;return 0;
 case LB_ADDSTRING:case CB_ADDSTRING:assert(v->items<RECIPE_COUNT+16&&strlen((const char*)l)<256);strcpy(v->list[v->items],(const char*)l);return v->items++;
 case CB_SETITEMDATA:case LB_SETITEMDATA:assert(w<(WPARAM)v->items);v->data[w]=l;return 0;
 case CB_GETITEMDATA:case LB_GETITEMDATA:assert(w<(WPARAM)v->items);return v->data[w];
 case CB_RESETCONTENT:case LB_RESETCONTENT:v->items=0;v->selected=-1;return 0;
 case LB_GETCURSEL:case CB_GETCURSEL:return v->selected;
 case LB_SETCURSEL:case CB_SETCURSEL:assert((int)w<v->items);v->selected=(int)w;return w;
 default:return 0;}}
static void filter(int id,int index){get(id)->selected=index;command(id,CBN_SELCHANGE);}
static void select_recipe(int index){get(205)->selected=index;command(205,LBN_SELCHANGE);}
static Window *detail_window(void){for(int i=0;i<count;i++)if(windows[i].id==0&&!strcmp(windows[i].cls,"EDIT"))return &windows[i];abort();}
static Window *rich_window(void){for(int i=0;i<count;i++)if(!strcmp(windows[i].cls,"RICHEDIT50W"))return &windows[i];return 0;}
static Window *visible_detail(void){Window *r=rich_window();if(r&&r->visible){assert(!detail_window()->visible);return r;}assert(detail_window()->visible);return detail_window();}
static void assert_tab_labels(void){assert(!strcmp(get(215)->text,"Recipe")&&!strcmp(get(216)->text,"Effects")&&!strcmp(get(217)->text,"Sources"));}
static MS LONG_PTR style_mock(HWND h,int n){assert(n==-20);return ((Window*)h)->ex;}
static MS LONG_PTR setstyle_mock(HWND h,int n,LONG_PTR v){assert(n==-20);DWORD old=((Window*)h)->ex;((Window*)h)->ex=v;return old;}
static MS HDC paint_mock(HWND h,PAINTSTRUCT *p){(void)h;memset(p,0,sizeof *p);return (HDC)1;}
static MS int text_mock(HDC dc,const char *s,int len,RECT *r,UINT flags){(void)dc;(void)len;(void)flags;labels++;if(r->top<min_ink)min_ink=r->top;if(r->bottom>max_ink)max_ink=r->bottom;if(r->bottom-r->top>max_text_height)max_text_height=r->bottom-r->top;strcat(text_log,s);strcat(text_log,"|");return 1;}
static MS HBRUSH brush_mock(COLORREF c){return (HBRUSH)(uintptr_t)(c+1);}
static MS int fill_mock(HDC dc,const RECT *r,HBRUSH b){(void)dc;if((uintptr_t)b!=0xff00ff+1){if(r->top<min_ink)min_ink=r->top;if(r->bottom>max_ink)max_ink=r->bottom;}if((uintptr_t)b==0x1000000 && r->right-r->left==1 && r->bottom-r->top==7){assert(tick_count<8);ticks[tick_count++]=r->left;}return 1;}
static MS BOOL extent_mock(HDC dc,const char *s,int n,POINT *p){(void)dc;(void)s;p->x=n*5;p->y=9;return 1;}
static MS BOOL cursor_mock(POINT *p){*p=cursor;return 1;}
static MS uintptr_t timer_mock(HWND h,uintptr_t id,UINT ms,void *callback){assert(h==panel&&id==1&&ms==150&&!callback);timer_started=1;return id;}
static Window *flag_window(void){for(int i=0;i<count;i++)if(windows[i].id==0&&!strcmp(windows[i].cls,"STATIC")&&windows[i].x==390&&windows[i].y==382)return &windows[i];abort();}
static MS WCHAR **argv_mock(const WCHAR *cmd,int *n){(void)cmd;static WCHAR arg[]={ 'x',0 };static WCHAR *v[]={arg,0};*n=1;return v;}
static MS WCHAR *cmd_mock(void){static WCHAR s[]={'x',0};return s;}
typedef DWORD (MS *ThreadProc)(void*);
static MS HANDLE thread_mock(void *a,uintptr_t b,ThreadProc fn,void *ctx,DWORD flags,DWORD *tid){(void)a;(void)b;(void)flags;(void)tid;fn(ctx);return (HANDLE)1;}
static MS HINTERNET http_mock(const WCHAR*a,DWORD b,const WCHAR*c,const WCHAR*d,DWORD e){(void)a;(void)b;(void)c;(void)d;(void)e;update_checks++;http_offset=0;return offer_mode?(HINTERNET)1:0;}
static MS BOOL http_headers_mock(HINTERNET h,DWORD q,const WCHAR*n,void*out,DWORD*len,DWORD*idx){(void)h;(void)n;(void)idx;assert(q==(0x20000000u|19u)&&*len==4);*(DWORD*)out=200;return 1;}
static MS BOOL http_read_mock(HINTERNET h,void*out,DWORD cap,DWORD*n){(void)h;
    const char *body=update_checks==1?"{\"tag_name\":\"v1.4\",\"draft\":false,\"prerelease\":false,\"assets\":[{\"name\":\"MabiProCooking_v1.4.exe\",\"digest\":\"sha256:0000000000000000000000000000000000000000000000000000000000000000\",\"size\":3,\"browser_download_url\":\"https://github.com/ExtensionMuncher/MabiPro-Cooking-Ruler/releases/download/v1.4/MabiProCooking_v1.4.exe\"}]}":"bad";
    DWORD rem=(DWORD)strlen(body)-(DWORD)http_offset;if(rem>cap)rem=cap;memcpy(out,body+http_offset,rem);http_offset+=(int)rem;*n=rem;return 1;
}
static MS BOOL post_mock(HWND h,UINT m,WPARAM w,LPARAM l){assert(h==panel&&m==WM_UPDATE_DONE);panel_cb(h,m,w,l);return 1;}
static MS BOOL message_mock(MSG *m,HWND h,UINT a,UINT b){
    (void)m;(void)h;(void)a;(void)b;assert(panel && overlay && overlay->visible && timer_started);assert(update_checks==(offer_mode==2?2:1)&&update_prompts==(offer_mode?1:0)&&update_errors==(offer_mode==2?1:0)&&!strcmp(get(211)->text,"Check for updates")&&get(211)->enabled);assert(overlay->w==310);
    assert(panel->w==960&&panel->h==686);assert(theme_reads==1&&theme_writes==0&&!strcmp(get(218)->text,initial_dark?"Light mode":"Dark mode"));assert_tab_labels();
    if(!no_rich)assert(rich_bg==(int)(initial_dark?RGB(19,24,30):RGB(250,251,252)));
    panel_cb(panel,WM_PAINT,0,0);assert(strstr(text_log,"MabiPro Cooking")&&strstr(text_log,"Ruler setup")&&strstr(text_log,"Recipe cookbook"));
    assert(panel_cb(panel,WM_CTLCOLORSTATIC,1,(LPARAM)detail_window())!=0);
    assert(panel_cb(panel,WM_CTLCOLOREDIT,1,(LPARAM)get(101))!=0);
    DRAWITEMSTRUCT item={.CtlType=4,.CtlID=206,.itemState=16,.hwndItem=get(206),.hDC=(HDC)1,.rcItem={0,0,336,30}};
    assert(panel_cb(panel,WM_DRAWITEM,0,(LPARAM)&item)==1&&strstr(text_log,"Load selected recipe"));
    item.itemState=4;assert(panel_cb(panel,WM_DRAWITEM,0,(LPARAM)&item)==1);
    for(int i=2;i<count;i++){
        Window *v=&windows[i];if(!v->visible)continue;int height=!strcmp(v->cls,"COMBOBOX")?27:v->h;
        assert(v->x>=0&&v->y>=0&&v->x+v->w<=panel->w&&v->y+height<=panel->h);
        for(int j=2;j<i;j++){
            Window *u=&windows[j];if(!u->visible)continue;int uh=!strcmp(u->cls,"COMBOBOX")?27:u->h;
            assert(v->x>=u->x+u->w||u->x>=v->x+v->w||v->y>=u->y+uh||u->y>=v->y+height);
        }
    }
    MINMAXINFO mm={0};panel_cb(panel,WM_GETMINMAXINFO,0,(LPARAM)&mm);assert(mm.ptMinTrackSize.x==960&&mm.ptMaxTrackSize.x==960&&mm.ptMinTrackSize.y==686);
    panel->h=786;panel_cb(panel,WM_SIZE,0,0);assert(detail_window()->h==251&&get(205)->h==349&&get(206)->y==726);
    panel->h=686;panel_cb(panel,WM_SIZE,0,0);assert(detail_window()->h==151&&get(205)->h==249&&get(206)->y==626);
    puts("PASS: settings paint, themed button focus/disabled paths, control colors, bounds, non-overlap and vertical resize.");
    draw();assert(tick_count==4&&ticks[0]==40&&ticks[1]==132&&ticks[2]==201&&ticks[3]==270);assert(strstr(text_log,"+40%|+40%|40%|40%")&&strstr(text_log,"+30%|+30%|70%|70%")&&strstr(text_log,"+30%|+30%|100%|100%"));
    edit(101,"30");edit(102,"35");edit(103,"35");draw();assert(tick_count==4&&ticks[1]==109&&ticks[2]==190&&ticks[3]==270);assert(strstr(text_log,"+30%|+30%|30%|30%")&&strstr(text_log,"+35%|+35%|65%|65%")&&strstr(text_log,"+35%|+35%|100%|100%"));
    edit(101,"33.3");edit(102,"33.3");edit(103,"33.4");draw();assert(tick_count==4&&ticks[1]==117&&ticks[2]==193);assert(strstr(text_log,"33.3%")&&strstr(text_log,"66.6%")&&strstr(text_log,"33.4%"));
    edit(103,"33.3");draw();assert(!strstr(text_log,"66.6%")&&strstr(text_log,"Fix values"));edit(103,"33.4");
    edit(104,"400");assert(overlay->w==480);edit(104,"49");assert(overlay->w==480);edit(104,"230");assert(overlay->w==310);
    get(105)->checked=1;command(105,0);assert(overlay->ex&WS_EX_TRANSPARENT);draw();assert(!strstr(text_log,"DRAG TO ALIGN")&&strstr(text_log,"66.6%"));
    edit(101,"30");edit(102,"35");edit(103,"35");draw();assert(min_ink==20&&max_ink<=38&&max_text_height<=10);
    get(105)->checked=0;command(105,0);assert(!(overlay->ex&WS_EX_TRANSPARENT));
    int x=overlay->x,y=overlay->y;command(107,0);assert(overlay->x==x+1);x=overlay->x;
    ruler_cb(overlay,WM_LBUTTONDOWN,0,0);cursor.x+=20;cursor.y+=15;ruler_cb(overlay,WM_MOUSEMOVE,0,0);ruler_cb(overlay,WM_LBUTTONUP,0,0);assert(overlay->x==x+20&&overlay->y==y+15);
    assert(get(111)->checked==1&&!strcmp(get(111)->text,"Show measurement bar"));get(111)->checked=0;command(111,0);assert(!overlay->visible);get(111)->checked=1;command(111,0);assert(overlay->visible);
    /* Grouped browser: every matching record is accessible via its variant selector. */
    int all=get(205)->items;assert(all>150&&all<RECIPE_COUNT);
    assert(!get(204)->selected);
    filter(202,2);filter(203,3);assert(get(205)->items>40);assert(!get(204)->selected);
    get(210)->checked=1;command(210,0);assert(get(205)->items==0);
    command(208,0);assert(get(205)->items==all);
    /* Exhaustively compare all variant sets to the independent predicate. */
    int combinations=0;
    for(int exact=0;exact<2;exact++)for(int method=-1;method<METHOD_COUNT;method++)
      for(int rank=-1;rank<RANK_COUNT;rank++)for(int status=-1;status<STATUS_COUNT;status++){
        get(210)->checked=exact;get(202)->selected=method+1;get(203)->selected=rank+1;get(204)->selected=status+1;
        command(209,0);int seen[RECIPE_COUNT]={0},expected=0,actual=0;
        for(int i=0;i<RECIPE_COUNT;i++){
          const Recipe*r=&recipes[i];int ok=(method<0||r->method==method)&&(status<0||r->status==status)&&(rank<0||(exact?r->rank==rank:rank==0?r->rank==0:r->rank>0&&r->rank<=rank));expected+=ok;
        }
        for(int j=0;j<get(205)->items;j++){
          select_recipe(j);Window*v=get(214);assert(v->items>0);
          for(int k=0;k<v->items;k++){int i=(int)v->data[k]-1;assert(i>=0&&i<RECIPE_COUNT&&!seen[i]);seen[i]=1;actual++;
            const Recipe*r=&recipes[i];assert((method<0||r->method==method)&&(status<0||r->status==status)&&(rank<0||(exact?r->rank==rank:rank==0?r->rank==0:r->rank>0&&r->rank<=rank)));}
        }
        assert(actual==expected);combinations++;
      }
    printf("PASS: %d rank/method/status/exact filter combinations, all matching variants accessible.\n",combinations);
    command(208,0);
    for(int fx=0;fx<EFFECT_FILTER_COUNT;fx++){
      filter(212,fx+1);int seen[RECIPE_COUNT]={0},actual=0,expected=0;
      for(int i=0;i<RECIPE_COUNT;i++)expected+=!!(recipes[i].effect_mask&(1u<<fx));
      for(int j=0;j<get(205)->items;j++){select_recipe(j);Window*v=get(214);for(int k=0;k<v->items;k++){int i=v->data[k]-1;assert(!seen[i]&&(recipes[i].effect_mask&(1u<<fx)));seen[i]=1;actual++;}}
      assert(actual==expected);
    }
    command(208,0);edit(201,"fried onion dexterity");assert(get(205)->items>0);
    command(208,0);filter(204,1);assert(get(205)->items>0);
    edit(201,"fried onion");assert(get(205)->items==1);select_recipe(0);
    assert(strstr(visible_detail()->text,"Rank 9")&&strstr(visible_detail()->text,"87%")&&strstr(visible_detail()->text,no_rich?"INGREDIENTS":"Ingredients"));
    command(206,0);assert(!strcmp(get(101)->text,"47")&&!strcmp(get(102)->text,"40")&&!strcmp(get(103)->text,"13"));
    draw();assert(ticks[1]==148&&ticks[2]==240&&strstr(text_log,"87%"));
    assert(!strstr(visible_detail()->text,"Temporary stat reference")&&!strstr(visible_detail()->text,"Select Effects")&&!strstr(visible_detail()->text,"Temporary stats"));
    command(213,0);
    if(no_rich){assert(!rich_window()&&strstr(detail_window()->text,"TEMPORARY STATS"));}
    else{
        Window *rv=rich_window();assert(rv&&rv->visible&&!detail_window()->visible&&rich_zoom==1);
        assert(strstr(rv->text,"Temporary stats")&&strstr(rv->text,"Gradual effects")&&strstr(rv->text,"Buff duration")&&strstr(rv->text,"\\cf3")&&strstr(rv->text,"\\tqr"));
        int oldbg=rich_bg;command(218,0);assert(rich_bg!=oldbg&&rv->visible&&stored_theme==!initial_dark);command(218,0);assert(rich_bg==oldbg&&stored_theme==initial_dark);
    }
    command(215,0);assert(strstr(visible_detail()->text,no_rich?"INGREDIENTS":"Ingredients")&&!strstr(visible_detail()->text,"Temporary stat reference"));assert_tab_labels();
    command(218,0);assert(stored_theme==!initial_dark&&!strcmp(get(218)->text,initial_dark?"Dark mode":"Light mode"));command(218,0);assert(stored_theme==initial_dark);
    command(217,0);assert(strstr(visible_detail()->text,no_rich?"SOURCE LINKS":"Source links")&&strstr(visible_detail()->text,"mabi.pro"));assert_tab_labels();
    command(218,0);assert(stored_theme==!initial_dark&&!strcmp(get(218)->text,initial_dark?"Dark mode":"Light mode"));command(218,0);assert(stored_theme==initial_dark&&!strcmp(get(218)->text,initial_dark?"Light mode":"Dark mode"));
    assert(theme_writes==(no_rich?4:6));
    command(208,0);edit(201,"screw driver");assert(get(205)->items>=1);for(int q=0;q<get(205)->items;q++)if(strstr(get(205)->list[q],"Screw Driver")){select_recipe(q);break;}assert(get(214)->items>=3);
    command(206,0);assert(!strcmp(get(101)->text,"75")&&!strcmp(get(102)->text,"20")&&!strcmp(get(103)->text,"5"));
    command(208,0);edit(201,"honey berry tea");assert(get(205)->items==1&&!get(206)->enabled);
    edit(201,"zzzzzz_no_match");assert(get(205)->items==0&&!get(206)->enabled);
    command(208,0);assert(get(205)->items==all);
    int checked[RECIPE_COUNT]={0},total=0,complete=0;
    for(int j=0;j<all;j++){
      select_recipe(j);Window*v=get(214);int n=v->items;
      for(int k=0;k<n;k++){
        int i=(int)v->data[k]-1;assert(!checked[i]);checked[i]=1;total++;
        filter(214,k);const Recipe*r=&recipes[i];
        assert(strstr(visible_detail()->text,"Rank ")&&strstr(visible_detail()->text,r->name));
        assert(!strstr(visible_detail()->text,"Temporary stat reference")&&!strstr(visible_detail()->text,"Temporary stats"));
        command(216,0);
        if(no_rich)assert(strstr(detail_window()->text,"TEMPORARY STATS"));
        else{Window *rv=rich_window();assert(rv->visible&&!detail_window()->visible&&strstr(rv->text,r->effect_rtf));}
        command(217,0);assert(strstr(visible_detail()->text,r->id)&&strstr(visible_detail()->text,no_rich?"SOURCE LINKS":"Source links"));
        if(!no_rich){
            const char *u=r->source;while((u=strstr(u,"https://"))!=0){const char *end=strstr(u," | ");size_t len=end?(size_t)(end-u):strlen(u);assert(len<2048);char url[2048];memcpy(url,u,len);url[len]=0;assert(strstr(visible_detail()->text,url));u+=len;}
        }
        command(215,0);assert(strstr(visible_detail()->text,no_rich?"INGREDIENTS":"Ingredients"));assert_tab_labels();
        int old[3];for(int q=0;q<3;q++)old[q]=parse_percent(get(101+q)->text);
        command(206,0);assert(!modal_calls);
        if(r->complete){complete++;assert(get(206)->enabled);for(int q=0;q<3;q++)assert(parse_percent(get(101+q)->text)==r->pct[q]);draw();assert(ticks[0]==40&&ticks[tick_count-1]==270);}
        else{assert(!get(206)->enabled);for(int q=0;q<3;q++)assert(parse_percent(get(101+q)->text)==old[q]);}
      }
    }
    assert(total==RECIPE_COUNT);
    if(!no_rich)assert(rich_streams>=3*RECIPE_COUNT&&rich_zoom==1);
    for(int j=0;j<get(205)->items;j++){
        char *row=get(205)->list[j];char *bar=strstr(row," | ");assert(bar&&!strstr(bar+3," | "));
    }
    puts("PASS: all records rendered across Recipe, Effects and Sources; stat isolation, plain tab labels, theme startup and preference writes, fallback coverage.");
    command(207,0);assert(!get(213)->enabled);
    printf("PASS: %d grouped recipe variants, %d loaded and %d incomplete blocked, effects/source views, theme, active recipe navigation.\n",total,complete,total-complete);
    return 0;
}
static MS int fail_mock(HWND h,const char *s,const char *t,UINT type){(void)h;(void)type;
    if(!strcmp(t,"MabiPro Cooking update")){
        if(strstr(s,"A new version of MabiPro Cooking is available")&&strstr(s,"Would you like to update?")){assert(offer_mode);update_prompts++;return offer_mode==2?6:7;}
        if(strstr(s,"Your current version has not been replaced")){assert(offer_mode==2);update_errors++;return 1;}
    }
    modal_calls++;fprintf(stderr,"Unexpected message: %s (%s)\n",s,t);abort();}
static void *api(const char *n){
#define MAP(name,fn) if(!strcmp(n,#name))return (void*)fn
    MAP(RegGetValueA,reg_get);MAP(RegCreateKeyExA,reg_create);MAP(RegSetValueExA,reg_set);MAP(RegCloseKey,reg_close);MAP(LoadLibraryExA,library_mock);MAP(CreateWindowExW,create_wide_mock);MAP(GetDeviceCaps,caps_mock);MAP(CommandLineToArgvW,argv_mock);MAP(GetCommandLineW,cmd_mock);MAP(CreateThread,thread_mock);MAP(WinHttpOpen,http_mock);MAP(WinHttpQueryHeaders,http_headers_mock);MAP(WinHttpReadData,http_read_mock);MAP(PostMessageA,post_mock);MAP(SetTimer,timer_mock);MAP(EnableWindow,enable_mock);MAP(CreateSolidBrush,brush_mock);MAP(FillRect,fill_mock);MAP(ExitProcess,exit_mock);MAP(RegisterClassA,reg_mock);MAP(CreateWindowExA,create_mock);MAP(GetWindowRect,rect_mock);MAP(GetClientRect,client_mock);MAP(SetWindowPos,pos_mock);MAP(ShowWindow,show_mock);MAP(GetWindowTextA,read_mock);MAP(SetWindowTextA,write_mock);MAP(SendMessageA,send_mock);MAP(GetWindowLongPtrA,style_mock);MAP(SetWindowLongPtrA,setstyle_mock);MAP(BeginPaint,paint_mock);MAP(DrawTextA,text_mock);MAP(GetTextExtentPoint32A,extent_mock);MAP(GetCursorPos,cursor_mock);MAP(GetMessageA,message_mock);MAP(MessageBoxA,fail_mock);
    const char *allowed[]={"CloseHandle","LocalFree","GetModuleFileNameW","GetCurrentProcessId","GetLastError","CreateFileW","ReadFile","WriteFile","FlushFileBuffers","DeleteFileW","CopyFileW","CreateProcessW","OpenProcess","WaitForSingleObject","ReplaceFileW","MoveFileExW","GetFileAttributesW","WinHttpSetTimeouts","WinHttpConnect","WinHttpOpenRequest","WinHttpSetOption","WinHttpSendRequest","WinHttpReceiveResponse","WinHttpQueryHeaders","WinHttpReadData","WinHttpCloseHandle","KillTimer","GetModuleHandleA","GetDC","ReleaseDC","AdjustWindowRectEx","SetProcessDPIAware","GetStockObject","CreateFontA","LoadCursorA","SetLayeredWindowAttributes","InvalidateRect","RedrawWindow","UpdateWindow","CreateSolidBrush","FillRect","DeleteObject","SelectObject","SetBkMode","SetBkColor","SetTextColor","EndPaint","SetCapture","ReleaseCapture","GetSystemMetrics","DestroyWindow","PostQuitMessage","DefWindowProcA","TranslateMessage","DispatchMessageA"};
    for(unsigned i=0;i<sizeof allowed/sizeof *allowed;i++)if(!strcmp(n,allowed[i]))return (void*)noop;
    fprintf(stderr,"Unexpected import: %s\n",n);abort();
}
static uint16_t u16(unsigned char*p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t u32(unsigned char*p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t u64(unsigned char*p){uint64_t v;memcpy(&v,p,8);return v;}
int main(int argc,char **argv){
    assert(argc==2);no_rich=getenv("TEST_NO_RICHEDIT")!=0;const char *theme=getenv("TEST_THEME");stored_theme=theme?atoi(theme):-1;initial_dark=stored_theme==1;const char *offer=getenv("TEST_UPDATE_OFFER");offer_mode=offer?(!strcmp(offer,"yes")?2:1):0;FILE*f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t size=ftell(f);rewind(f);unsigned char*file=malloc(size);assert(fread(file,1,size,f)==size);fclose(f);
    unsigned char*pe=file+u32(file+60);assert(!memcmp(pe,"PE\0\0",4)&&u16(pe+4)==0x8664);
    unsigned char*opt=pe+24;assert(u16(opt)==0x20b&&u16(opt+68)==2);
    unsigned char*img=mmap(0,u32(opt+56),PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(img!=MAP_FAILED);
    memcpy(img,file,u32(opt+60));unsigned char*sec=opt+u16(pe+20);
    for(int i=0;i<u16(pe+6);i++,sec+=40){uint32_t raw=u32(sec+16),off=u32(sec+20),rva=u32(sec+12);if(raw&&off){assert(off+raw<=size);memcpy(img+rva,file+off,raw);}}
    uint64_t delta=(uintptr_t)img-u64(opt+24);
    uint32_t reloc=u32(opt+112+5*8),len=u32(opt+116+5*8);
    for(uint32_t off=0;off<len;){unsigned char*b=img+reloc+off;uint32_t page=u32(b),bytes=u32(b+4);assert(bytes>=8);for(uint32_t j=8;j<bytes;j+=2){unsigned v=u16(b+j);if((v>>12)==10){unsigned char*p=img+page+(v&4095);uint64_t x=u64(p)+delta;memcpy(p,&x,8);}else assert((v>>12)==0);}off+=bytes;}
    unsigned char*d=img+u32(opt+120);for(;u32(d);d+=20){for(int i=0;;i++){uint64_t t=u64(img+u32(d)+i*8);if(!t)break;const char*n=(char*)img+t+2;uint64_t addr=(uintptr_t)api(n);memcpy(img+u32(d+16)+i*8,&addr,8);}}
    void(MS *entry)(void)=(void*)(img+u32(opt+16));entry();abort();
}
