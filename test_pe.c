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
typedef struct {int id,x,y,w,h,visible,checked;DWORD ex;char text[4096],cls[32];Callback cb;int selected,items,enabled;intptr_t data[300];char list[300][256];} Window;
static Window windows[64];static int count;static Callback panel_cb,ruler_cb;static Window *panel,*overlay;
static POINT cursor={100,100};static int labels,tick_count,ticks[8],min_ink,max_ink,max_text_height;static char text_log[2048];static int timer_started,modal_calls,update_checks,update_prompts,update_errors,offer_mode,http_offset;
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
static MS BOOL rect_mock(HWND h,RECT *r){Window *v=h;*r=(RECT){v->x,v->y,v->x+v->w,v->y+v->h};return 1;}
static MS BOOL client_mock(HWND h,RECT *r){Window *v=h;*r=(RECT){0,0,v->w,v->h};return 1;}
static MS BOOL pos_mock(HWND h,HWND z,int x,int y,int w,int ht,UINT f){(void)z;Window *v=h;if(!(f&SWP_NOMOVE)){v->x=x;v->y=y;}if(!(f&SWP_NOSIZE)){v->w=w;v->h=ht;}return 1;}
static MS BOOL show_mock(HWND h,int mode){((Window*)h)->visible=mode!=0;return 1;}
static MS int read_mock(HWND h,char *dest,int n){snprintf(dest,n,"%s",((Window*)h)->text);return strlen(dest);}
static MS BOOL write_mock(HWND h,const char *s){Window *v=h;assert(strlen(s)<sizeof v->text);strcpy(v->text,s);if(!strcmp(v->cls,"EDIT")&&v->id)command(v->id,EN_CHANGE);return 1;}
static MS BOOL enable_mock(HWND h,BOOL v){((Window*)h)->enabled=v;return 1;}
static MS LRESULT send_mock(HWND h,UINT m,WPARAM w,LPARAM l){Window *v=h;switch(m){
 case BM_GETCHECK:return v->checked;
 case BM_SETCHECK:v->checked=(int)w;return 0;
 case LB_ADDSTRING:case CB_ADDSTRING:assert(v->items<300&&strlen((const char*)l)<256);strcpy(v->list[v->items],(const char*)l);return v->items++;
 case CB_SETITEMDATA:case LB_SETITEMDATA:assert(w<(WPARAM)v->items);v->data[w]=l;return 0;
 case CB_GETITEMDATA:case LB_GETITEMDATA:assert(w<(WPARAM)v->items);return v->data[w];
 case LB_RESETCONTENT:v->items=0;v->selected=-1;return 0;
 case LB_GETCURSEL:case CB_GETCURSEL:return v->selected;
 case LB_SETCURSEL:case CB_SETCURSEL:assert((int)w<v->items);v->selected=(int)w;return w;
 default:return 0;}}
static void filter(int id,int index){get(id)->selected=index;command(id,CBN_SELCHANGE);}
static void select_recipe(int index){get(205)->selected=index;command(205,LBN_SELCHANGE);}
static Window *detail_window(void){for(int i=0;i<count;i++)if(windows[i].id==0&&!strcmp(windows[i].cls,"EDIT"))return &windows[i];abort();}
static MS LONG_PTR style_mock(HWND h,int n){assert(n==-20);return ((Window*)h)->ex;}
static MS LONG_PTR setstyle_mock(HWND h,int n,LONG_PTR v){assert(n==-20);DWORD old=((Window*)h)->ex;((Window*)h)->ex=v;return old;}
static MS HDC paint_mock(HWND h,PAINTSTRUCT *p){(void)h;memset(p,0,sizeof *p);return (HDC)1;}
static MS int text_mock(HDC dc,const char *s,int len,RECT *r,UINT flags){(void)dc;(void)len;(void)flags;labels++;if(r->top<min_ink)min_ink=r->top;if(r->bottom>max_ink)max_ink=r->bottom;if(r->bottom-r->top>max_text_height)max_text_height=r->bottom-r->top;strcat(text_log,s);strcat(text_log,"|");return 1;}
static MS HBRUSH brush_mock(COLORREF c){return (HBRUSH)(uintptr_t)(c+1);}
static MS int fill_mock(HDC dc,const RECT *r,HBRUSH b){(void)dc;if((uintptr_t)b!=0xff00ff+1){if(r->top<min_ink)min_ink=r->top;if(r->bottom>max_ink)max_ink=r->bottom;}if((uintptr_t)b==0x1000000 && r->right-r->left==1 && r->bottom-r->top==7){assert(tick_count<8);ticks[tick_count++]=r->left;}return 1;}
static MS BOOL extent_mock(HDC dc,const char *s,int n,POINT *p){(void)dc;(void)s;p->x=n*5;p->y=9;return 1;}
static MS BOOL cursor_mock(POINT *p){*p=cursor;return 1;}
static MS uintptr_t timer_mock(HWND h,uintptr_t id,UINT ms,void *callback){assert(h==panel&&id==1&&ms==150&&!callback);timer_started=1;return id;}
static Window *flag_window(void){for(int i=0;i<count;i++)if(windows[i].id==0&&!strcmp(windows[i].cls,"STATIC")&&windows[i].x==476&&windows[i].y==389)return &windows[i];abort();}
static MS WCHAR **argv_mock(const WCHAR *cmd,int *n){(void)cmd;static WCHAR arg[]={ 'x',0 };static WCHAR *v[]={arg,0};*n=1;return v;}
static MS WCHAR *cmd_mock(void){static WCHAR s[]={'x',0};return s;}
typedef DWORD (MS *ThreadProc)(void*);
static MS HANDLE thread_mock(void *a,uintptr_t b,ThreadProc fn,void *ctx,DWORD flags,DWORD *tid){(void)a;(void)b;(void)flags;(void)tid;fn(ctx);return (HANDLE)1;}
static MS HINTERNET http_mock(const WCHAR*a,DWORD b,const WCHAR*c,const WCHAR*d,DWORD e){(void)a;(void)b;(void)c;(void)d;(void)e;update_checks++;http_offset=0;return offer_mode?(HINTERNET)1:0;}
static MS BOOL http_headers_mock(HINTERNET h,DWORD q,const WCHAR*n,void*out,DWORD*len,DWORD*idx){(void)h;(void)n;(void)idx;assert(q==(0x20000000u|19u)&&*len==4);*(DWORD*)out=200;return 1;}
static MS BOOL http_read_mock(HINTERNET h,void*out,DWORD cap,DWORD*n){(void)h;
    const char *body=update_checks==1?"{\"tag_name\":\"v1.3\",\"draft\":false,\"prerelease\":false,\"assets\":[{\"name\":\"MabiProCooking_v1.3.exe\",\"digest\":\"sha256:0000000000000000000000000000000000000000000000000000000000000000\",\"size\":3,\"browser_download_url\":\"https://github.com/ExtensionMuncher/MabiPro-Cooking-Ruler/releases/download/v1.3/MabiProCooking_v1.3.exe\"}]}":"bad";
    DWORD rem=(DWORD)strlen(body)-(DWORD)http_offset;if(rem>cap)rem=cap;memcpy(out,body+http_offset,rem);http_offset+=(int)rem;*n=rem;return 1;
}
static MS BOOL post_mock(HWND h,UINT m,WPARAM w,LPARAM l){assert(h==panel&&m==WM_UPDATE_DONE);panel_cb(h,m,w,l);return 1;}
static MS BOOL message_mock(MSG *m,HWND h,UINT a,UINT b){
    (void)m;(void)h;(void)a;(void)b;assert(panel && overlay && overlay->visible && timer_started);assert(update_checks==(offer_mode==2?2:1)&&update_prompts==(offer_mode?1:0)&&update_errors==(offer_mode==2?1:0)&&!strcmp(get(211)->text,"Check for updates")&&get(211)->enabled);assert(overlay->w==310);
    assert(panel->w==840&&panel->h==686);
    panel_cb(panel,WM_PAINT,0,0);assert(strstr(text_log,"MabiPro Cooking")&&strstr(text_log,"Ruler setup")&&strstr(text_log,"Recipe cookbook"));
    assert(panel_cb(panel,WM_CTLCOLORSTATIC,1,(LPARAM)detail_window())!=0);
    assert(panel_cb(panel,WM_CTLCOLOREDIT,1,(LPARAM)get(101))!=0);
    DRAWITEMSTRUCT item={.CtlType=4,.CtlID=206,.itemState=16,.hwndItem=get(206),.hDC=(HDC)1,.rcItem={0,0,336,30}};
    assert(panel_cb(panel,WM_DRAWITEM,0,(LPARAM)&item)==1&&strstr(text_log,"Load selected recipe"));
    item.itemState=4;assert(panel_cb(panel,WM_DRAWITEM,0,(LPARAM)&item)==1);
    for(int i=2;i<count;i++){
        Window *v=&windows[i];int height=!strcmp(v->cls,"COMBOBOX")?27:v->h;
        assert(v->x>=0&&v->y>=0&&v->x+v->w<=panel->w&&v->y+height<=panel->h);
        for(int j=2;j<i;j++){
            Window *u=&windows[j];int uh=!strcmp(u->cls,"COMBOBOX")?27:u->h;
            assert(v->x>=u->x+u->w||u->x>=v->x+v->w||v->y>=u->y+uh||u->y>=v->y+height);
        }
    }
    puts("PASS: settings paint, themed button focus/disabled paths, control colors, bounds and non-overlap of closed controls.");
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
    /* Default shows the full database, not just the 7 MabiPro reported variants. */
    assert(get(205)->items==258&&get(204)->selected==0);
    filter(204,1);assert(get(205)->items==7);
    filter(202,2);assert(get(205)->items==0);
    assert(strstr(detail_window()->text,"Clear filters"));
    command(208,0);assert(get(205)->items==258&&get(202)->selected==0&&get(203)->selected==0&&get(204)->selected==0);
    /* User-reported regression: F-rank Mixing must show Novice recipes
       from all evidence categories, not only server-reported recipes. */
    filter(202,2);filter(203,3);
    assert(get(205)->items==77&&get(204)->selected==0);
    int classic=0,other=0;
    for(int i=0;i<get(205)->items;i++){
        assert(strstr(get(205)->list[i],"R Novice |"));
        if(strstr(get(205)->list[i],"Classic documented ratio"))classic++;else other++;
    }
    assert(classic==11&&other==66);
    filter(202,3);assert(get(205)->items==59); /* Baking rank F */
    filter(202,0);assert(get(205)->items==136); /* all Novice + F */
    filter(203,2);assert(get(205)->items==77); /* Novice */
    filter(203,1);assert(get(205)->items==8); /* Unknown only */
    command(208,0);assert(get(205)->items==258);
    puts("PASS: user regression F + Mixing + All records = 77 (11 classic documented); F + Baking = 59; F + All methods = 136; unknown only = 8.");
    /* Verify every combination of the actual compiled filter event handlers
       against the underlying embedded data independently. */
    int combinations=0;
    for(int exact=0;exact<=1;exact++){
      get(210)->checked=exact;command(210,0);
    for(int status=0;status<=STATUS_COUNT;status++){
        filter(204,status);
        for(int method=0;method<=METHOD_COUNT;method++){
            filter(202,method);
            for(int rank=0;rank<=RANK_COUNT;rank++){
                filter(203,rank);int expected=0;
                for(int i=0;i<RECIPE_COUNT;i++){
                    const Recipe *r=&recipes[i];
                    if((!method||r->method==method-1)&&(!rank||(exact?r->rank==rank-1:rank==1?r->rank==0:r->rank>0&&r->rank<=rank-1))&&(!status||r->status==status-1)){
                        assert(expected<get(205)->items&&get(205)->data[expected]==i);
                        assert(strstr(get(205)->list[expected],r->name));
                        expected++;
                    }
                }
                assert(get(205)->items==expected&&get(206)->enabled==(expected>0&&strstr(detail_window()->text,"Cannot load:")==NULL));
                combinations++;
            }
        }
    }
    }
    assert(combinations==3380);
    edit(201,"not a recipe");command(208,0);assert(get(205)->items==258&&!get(201)->text[0]);
    assert(!get(210)->checked);
    assert(!strcmp(get(202)->list[2],"Mixing")&&!strcmp(get(203)->list[3],"F")&&!strcmp(get(204)->list[0],"All records"));
    /* Simulate real dropdown values changed without CBN_SELCHANGE, a delayed
       selection notification, and a manual refresh. */
    get(202)->selected=2;get(203)->selected=3;
    panel_cb(panel,WM_TIMER,1,0);assert(get(205)->items==77);
    get(202)->selected=3;command(202,CBN_SELENDOK);assert(get(205)->items==59);
    get(202)->selected=2;command(202,CBN_CLOSEUP);assert(get(205)->items==77);
    get(210)->checked=1;command(210,0);assert(get(205)->items==0);
    get(210)->checked=0;command(209,0);assert(get(205)->items==77);
    strcpy(get(201)->text,"  fruit  ");panel_cb(panel,WM_TIMER,1,0);assert(get(205)->items>0&&get(205)->items<77);
    command(208,0);assert(get(205)->items==258);
    puts("PASS: 3,380 exact/unlocked method/rank/evidence combinations, reset, delayed/dropdown-close notifications, timer fallback and manual Apply filters.");
    /* New effect filters combine with rank, method, evidence and exact mode. */
    assert(get(212)->items==EFFECT_FILTER_COUNT+1);
    for(int f=0;f<=EFFECT_FILTER_COUNT;f++){
      for(int scenario=0;scenario<4;scenario++){
        command(208,0);
        int method=scenario==1?2:0,rank=scenario==1?3:scenario==2?3:0,status=scenario==3?1:0,exact=scenario==2;
        filter(202,method);filter(203,rank);filter(204,status);get(210)->checked=exact;command(210,0);
        filter(212,f);int expected=0;
        for(int i=0;i<RECIPE_COUNT;i++){
          const Recipe *r=&recipes[i];
          if((!f||(r->effect_mask&(1u<<(f-1))))&&(!method||r->method==method-1)&&(!rank||(exact?r->rank==rank-1:r->rank>0&&r->rank<=rank-1))&&(!status||r->status==status-1)){
            assert(expected<get(205)->items&&get(205)->data[expected]==i);expected++;
          }
        }
        assert(get(205)->items==expected);
      }
    }
    command(208,0);get(212)->selected=1;panel_cb(panel,WM_TIMER,1,0);assert(get(205)->items>0&&get(205)->items<258);
    command(208,0);assert(get(212)->selected==0&&get(205)->items==258);
    edit(201,"fried onion dexterity");assert(get(205)->items>0);
    command(208,0);filter(212,12);assert(get(205)->items==36&&strstr(detail_window()->text,"Unknown"));
    command(208,0);assert(get(205)->items==258);
    puts("PASS: all effect filter options in 84 combined scenarios, timer fallback, reset, stat search, unknown evidence.");
    filter(204,1);assert(get(205)->items==7);
    /* Rank and ingredient/stop details. */
    assert(strstr(get(205)->list[0],"R 9 | Fried Onion"));
    assert(strstr(detail_window()->text,"Rank 9")&&strstr(detail_window()->text,"Stop at 87%")&&strstr(detail_window()->text,"HP +10, DEX +12")&&strstr(detail_window()->text,"FOOD EFFECTS")&&strstr(detail_window()->text,"mgb.game-db.tw"));
    command(206,0);assert(!strcmp(get(101)->text,"47")&&!strcmp(get(102)->text,"40")&&!strcmp(get(103)->text,"13"));draw();assert(ticks[1]==148&&ticks[2]==240&&strstr(text_log,"87%"));
    assert(get(213)->enabled);select_recipe(1);command(206,0);draw();assert(tick_count==3&&strstr(text_log,"55%")&&!strstr(text_log,"+0%"));
    edit(101,"54.5");edit(102,"45.5");draw();assert(strstr(text_log,"54.5%"));
    filter(204,0);assert(get(205)->items==258);
    filter(202,12);filter(203,12);assert(get(205)->items==6);for(int i=0;i<get(205)->items;i++)assert(strstr(get(205)->list[i],"R 6 |"));
    filter(202,0);filter(203,0);edit(201,"fReNch fRiEs");assert(get(205)->items==2);select_recipe(1);assert(strstr(detail_window()->text,"Rank A"));
    command(206,0);assert(modal_calls==0&&!strcmp(get(101)->text,"72.5")&&!strcmp(get(102)->text,"17.5")&&!strcmp(get(103)->text,"10"));draw();assert(strstr(text_log,"72.5%")&&strstr(text_log,"90%"));
    edit(201,"honey berry tea");assert(get(205)->items==1&&!get(206)->enabled&&strstr(detail_window()->text,"Rank Unknown")&&strstr(detail_window()->text,"Cannot load"));command(206,0);assert(modal_calls==0&&!strcmp(get(101)->text,"72.5"));
    edit(201,"zzzzzz_no_match");assert(get(205)->items==0&&!get(206)->enabled);
    edit(201,"");filter(204,0);assert(get(205)->items==258);
    for(int i=0;i<RECIPE_COUNT;i++){
        select_recipe(i);const Recipe *r=&recipes[i];char rank_text[40];snprintf(rank_text,sizeof rank_text,"Rank %s",rank_names[r->rank]);assert(strstr(detail_window()->text,rank_text));
        int old_p[3];for(int j=0;j<3;j++)old_p[j]=parse_percent(get(101+j)->text);
        assert(strstr(flag_window()->text,!r->complete?"INCOMPLETE":r->status<=1?"MabiPro player-reported":r->status==2?"CLASSIC":"CAUTION"));
        command(206,0);assert(modal_calls==0);
        if(r->complete){assert(get(206)->enabled);for(int j=0;j<3;j++)assert(parse_percent(get(101+j)->text)==r->pct[j]);assert(modal_calls==0);draw();assert(ticks[0]==40&&ticks[tick_count-1]==270);}
        else{assert(!get(206)->enabled&&modal_calls==0);for(int j=0;j<3;j++)assert(parse_percent(get(101+j)->text)==old_p[j]);}
    }
    command(207,0);assert(!get(213)->enabled);edit(101,"40");edit(102,"30");edit(103,"30");draw();assert(tick_count==4);
    puts("PASS: actual compiled recipe browser, 258 records, available-rank/method/evidence filters, case-insensitive search, details, all 241 complete presets and 17 blocked incomplete records, 2-slot labels, decimals, nonmodal evidence flags/no modal calls, incomplete/no-match guards, manual editing.");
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
    MAP(CommandLineToArgvW,argv_mock);MAP(GetCommandLineW,cmd_mock);MAP(CreateThread,thread_mock);MAP(WinHttpOpen,http_mock);MAP(WinHttpQueryHeaders,http_headers_mock);MAP(WinHttpReadData,http_read_mock);MAP(PostMessageA,post_mock);MAP(SetTimer,timer_mock);MAP(EnableWindow,enable_mock);MAP(CreateSolidBrush,brush_mock);MAP(FillRect,fill_mock);MAP(ExitProcess,exit_mock);MAP(RegisterClassA,reg_mock);MAP(CreateWindowExA,create_mock);MAP(GetWindowRect,rect_mock);MAP(GetClientRect,client_mock);MAP(SetWindowPos,pos_mock);MAP(ShowWindow,show_mock);MAP(GetWindowTextA,read_mock);MAP(SetWindowTextA,write_mock);MAP(SendMessageA,send_mock);MAP(GetWindowLongPtrA,style_mock);MAP(SetWindowLongPtrA,setstyle_mock);MAP(BeginPaint,paint_mock);MAP(DrawTextA,text_mock);MAP(GetTextExtentPoint32A,extent_mock);MAP(GetCursorPos,cursor_mock);MAP(GetMessageA,message_mock);MAP(MessageBoxA,fail_mock);
    const char *allowed[]={"CloseHandle","LocalFree","GetModuleFileNameW","GetCurrentProcessId","GetLastError","CreateFileW","ReadFile","WriteFile","FlushFileBuffers","DeleteFileW","CopyFileW","CreateProcessW","OpenProcess","WaitForSingleObject","ReplaceFileW","MoveFileExW","GetFileAttributesW","WinHttpSetTimeouts","WinHttpConnect","WinHttpOpenRequest","WinHttpSetOption","WinHttpSendRequest","WinHttpReceiveResponse","WinHttpQueryHeaders","WinHttpReadData","WinHttpCloseHandle","KillTimer","GetModuleHandleA","AdjustWindowRectEx","SetProcessDPIAware","GetStockObject","CreateFontA","LoadCursorA","SetLayeredWindowAttributes","InvalidateRect","UpdateWindow","CreateSolidBrush","FillRect","DeleteObject","SelectObject","SetBkMode","SetBkColor","SetTextColor","EndPaint","SetCapture","ReleaseCapture","GetSystemMetrics","DestroyWindow","PostQuitMessage","DefWindowProcA","TranslateMessage","DispatchMessageA"};
    for(unsigned i=0;i<sizeof allowed/sizeof *allowed;i++)if(!strcmp(n,allowed[i]))return (void*)noop;
    fprintf(stderr,"Unexpected import: %s\n",n);abort();
}
static uint16_t u16(unsigned char*p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t u32(unsigned char*p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t u64(unsigned char*p){uint64_t v;memcpy(&v,p,8);return v;}
int main(int argc,char **argv){
    assert(argc==2);const char *offer=getenv("TEST_UPDATE_OFFER");offer_mode=offer?(!strcmp(offer,"yes")?2:1):0;FILE*f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t size=ftell(f);rewind(f);unsigned char*file=malloc(size);assert(fread(file,1,size,f)==size);fclose(f);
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
