#include "win.h"
#include "model.h"
#include "recipe_model.h"
#define PAD 40
#define TICK_Y 20
#define HEIGHT 75
#define KEY RGB(255,0,255)
#define WHITE RGB(255,255,255)
#define GOLD RGB(255,216,110)
#define BLACK RGB(0,0,0)
#define ID_A 101
#define ID_WIDTH 104
#define ID_LOCK 105
#define ID_LEFT 106
#define ID_RIGHT 107
#define ID_UP 108
#define ID_DOWN 109
#define ID_RESET 110
#define ID_HIDE 111
#define ID_SEARCH 201
#define ID_METHOD 202
#define ID_RANK 203
#define ID_EVIDENCE 204
#define ID_RECIPES 205
#define ID_LOAD 206
#define ID_MANUAL 207
#define ID_CLEAR_FILTERS 208
#define ID_APPLY_FILTERS 209
#define ID_EXACT_RANK 210
#define ID_EFFECT_FILTER 212
#define ID_ACTIVE_EFFECTS 213
#define FILTER_TIMER 1
static HWND settings,ruler,ed[3],width_edit,status,check,hide;
static HWND search_edit,method_combo,rank_combo,evidence_combo,recipe_list,detail,recipe_count,load_button,active_label,ingredient_labels[3],evidence_flag,exact_check,effect_combo,active_effect,active_effect_button;
static int loading=0,active_recipe=-1,visible_count=0,clearing_filters=0,filter_busy=0,flag_level=-1;
static int last_method=-9,last_rank=-9,last_evidence=-9,last_exact=-9,last_effect=-9,last_selection=-9;
static char last_search[100];
static HINSTANCE instance;
static HFONT font,ru_font,ui_font,ui_bold,ui_title;
static HBRUSH ui_card,ui_field;
#define UI_BG RGB(238,237,230)
#define UI_CARD RGB(255,255,252)
#define UI_INK RGB(40,53,48)
#define UI_MUTED RGB(85,100,91)
#define UI_FOREST RGB(34,69,59)
#define UI_BORDER RGB(199,209,199)
#define UI_ACCENT RGB(57,104,83)
#define UI_PALE RGB(232,240,233)
static int parts[3]={400,300,300},bar_width=230,recipe_good=1,width_good=1,locked=0,dragging=0,ready=0,hidden=0;
static POINT drag_origin,window_origin;
static int slen(const char *s){int n=0;while(*s++)n++;return n;}
static char *copy(char *d,const char *s){while(*s)*d++=*s++;*d=0;return d;}
 #include "update_runtime.h"
static void box(HDC dc,int x,int y,int w,int h,COLORREF color){
    RECT r={x,y,x+w,y+h};HBRUSH b=W(CreateSolidBrush)(color);if(b){W(FillRect)(dc,&r,b);W(DeleteObject)(b);}
}
static void print(HDC dc,const char *s,int x,int y,int w,int h,COLORREF c){
    RECT r={x+1,y+1,x+w+1,y+h+1};W(SetTextColor)(dc,BLACK);W(DrawTextA)(dc,s,-1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    r.left--;r.right--;r.top--;r.bottom--;W(SetTextColor)(dc,c);W(DrawTextA)(dc,s,-1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
}
typedef struct {int x,w,row,iw,tw;char target[16],ingredient[16];} Tag;
static void assign_rows(Tag *tags,int n) {
    for(int i=0;i<n;i++){
        int row=0,collision;
        do {collision=0;for(int j=0;j<i;j++)if(tags[j].row==row && tags[i].x-tags[i].w/2<tags[j].x+(tags[j].w+1)/2+2 && tags[i].x+(tags[i].w+1)/2+2>tags[j].x-tags[j].w/2)collision=1;if(collision)row++;}while(collision);
        tags[i].row=row;
    }
}
/* One small unboxed line per endpoint. Gold contribution precedes the
 * white cumulative stop, with no background covering the game controls. */
static void paint_ruler(HWND window){
    PAINTSTRUCT ps;HDC dc=W(BeginPaint)(window,&ps);RECT r;W(GetClientRect)(window,&r);
    box(dc,0,0,r.right,r.bottom,KEY); W(SelectObject)(dc,ru_font);W(SetBkMode)(dc,1);
    if(!locked){box(dc,0,0,r.right,14,RGB(44,48,53));print(dc,"DRAG TO ALIGN",0,0,r.right,14,WHITE);}
    if(recipe_good && width_good){
        int sums[4]={0},amounts[4]={0},n=1,total=0;Tag tags[4];POINT s1,s2;
        for(int i=0;i<3;i++){total+=parts[i];if(parts[i]){sums[n]=total;amounts[n++]=parts[i];}}
        for(int i=0;i<n;i++){
            Tag *t=&tags[i];t->x=PAD+point_at(bar_width,sums[i]);percent(t->target,sums[i]);t->ingredient[0]=0;
            if(i){t->ingredient[0]='+';percent(t->ingredient+1,amounts[i]);}
            W(GetTextExtentPoint32A)(dc,t->target,slen(t->target),&s1);
            s2.x=0;if(i)W(GetTextExtentPoint32A)(dc,t->ingredient,slen(t->ingredient),&s2);
            t->tw=s1.x+2;t->iw=i?s2.x+2:0;t->w=t->tw+t->iw+(i?2:0);
        }
        assign_rows(tags,n);
        /* Only a 1px rail and short 6px tick marks; place rail at the
         * bottom edge of the game's fill so labels sit below Add buttons. */
        box(dc,PAD,TICK_Y,bar_width+1,2,BLACK);
        box(dc,PAD,TICK_Y,bar_width+1,1,WHITE);
        for(int i=0;i<n;i++){
            int y=TICK_Y+7+11*tags[i].row;
            if(tags[i].row){box(dc,tags[i].x-1,TICK_Y+6,3,y-TICK_Y-6,BLACK);box(dc,tags[i].x,TICK_Y+6,1,y-TICK_Y-6,WHITE);}
            box(dc,tags[i].x-1,TICK_Y,3,8,BLACK);
            box(dc,tags[i].x,TICK_Y,1,7,WHITE);
        }
        for(int i=0;i<n;i++){
            Tag *t=&tags[i];int x=t->x-t->w/2;int y=TICK_Y+7+11*t->row;
            if(i){print(dc,t->ingredient,x,y,t->iw,10,GOLD);x+=t->iw+2;}
            print(dc,t->target,x,y,t->tw,10,WHITE);
        }
    }else if(!locked){print(dc,"Fix values in settings",0,20,r.right,14,WHITE);}
    W(EndPaint)(window,&ps);
}
static LRESULT ruler_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    (void)w;(void)l;
    switch(m){
        case WM_PAINT:paint_ruler(h);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_MOUSEACTIVATE:return 3; /* MA_NOACTIVATE */
        case WM_LBUTTONDOWN:if(!locked){RECT r;W(GetCursorPos)(&drag_origin);W(GetWindowRect)(h,&r);window_origin.x=r.left;window_origin.y=r.top;dragging=1;W(SetCapture)(h);}return 0;
        case WM_MOUSEMOVE:if(dragging && !locked){POINT p;W(GetCursorPos)(&p);W(SetWindowPos)(h,HWND_TOPMOST,window_origin.x+p.x-drag_origin.x,window_origin.y+p.y-drag_origin.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);}return 0;
        case WM_LBUTTONUP:if(dragging){dragging=0;W(ReleaseCapture)();}return 0;
        case WM_CAPTURECHANGED:dragging=0;return 0;
        case WM_CLOSE:return 0;
    }
    return W(DefWindowProcA)(h,m,w,l);
}
static HWND control(const char *type,const char *caption,DWORD style,DWORD ex,int x,int y,int w,int h,int id){
    HWND v=W(CreateWindowExA)(ex,type,caption,WS_CHILD|WS_VISIBLE|style,x,y,w,h,settings,(HMENU)(intptr_t)id,instance,0);
    if(!v) {W(MessageBoxA)(settings,"Could not create an interface control.","MabiPro Cooking Ruler",16);W(ExitProcess)(1);}
    W(SendMessageA)(v,WM_SETFONT,(WPARAM)ui_font,1);return v;
}
static HWND label(const char *s,int x,int y,int w,int h){return control("STATIC",s,0,0,x,y,w,h,0);}
static void button(const char *s,int x,int y,int w,int h,int id){control("BUTTON",s,WS_TABSTOP|BS_OWNERDRAW,0,x,y,w,h,id);}
static void update(void){
    if(!ready||loading)return;
    int p[3],width;char input[24],msg[96];
    for(int i=0;i<3;i++){W(GetWindowTextA)(ed[i],input,sizeof input);p[i]=parse_percent(input);}
    W(GetWindowTextA)(width_edit,input,sizeof input);width=parse_width(input);
    recipe_good=valid(p[0],p[1],p[2]);width_good=width>=0;
    if(p[0]>=0 && p[1]>=0 && p[2]>=0){
        char *q=copy(msg,"Total: ");q=percent(q,p[0]+p[1]+p[2]);copy(q,recipe_good?"  |  Ready":"  |  Must equal 100%");
    }else copy(msg,"Enter 0-100 with up to one decimal.");
    if(!width_good)copy(msg,"Bar width must be 50-2000 pixels.");
    W(SetWindowTextA)(status,msg);
    if(recipe_good)for(int i=0;i<3;i++)parts[i]=p[i];
    if(width_good && width!=bar_width){bar_width=width;W(SetWindowPos)(ruler,HWND_TOPMOST,0,0,bar_width+2*PAD,HEIGHT,SWP_NOMOVE|SWP_NOACTIVATE);}
    W(InvalidateRect)(ruler,0,0);
}
static void toggle_lock(void){
    locked=(int)W(SendMessageA)(check,BM_GETCHECK,0,0)==1;
    if(dragging){dragging=0;W(ReleaseCapture)();}
    LONG_PTR ex=W(GetWindowLongPtrA)(ruler,-20);
    /* Layered + WS_EX_TRANSPARENT makes the entire overlay click-through. */
    if(locked)ex|=WS_EX_TRANSPARENT;else ex&=~(LONG_PTR)WS_EX_TRANSPARENT;
    W(SetWindowLongPtrA)(ruler,-20,ex);
    W(SetWindowPos)(ruler,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    W(InvalidateRect)(ruler,0,0);
}
static void nudge(int x,int y){RECT r;W(GetWindowRect)(ruler,&r);W(SetWindowPos)(ruler,HWND_TOPMOST,r.left+x,r.top+y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);}
static void recenter(void){RECT r;W(GetWindowRect)(settings,&r);int x=r.left,y=r.bottom+8;int bottom=W(GetSystemMetrics)(1);if(y+HEIGHT>bottom)y=r.top-HEIGHT-8;if(y<0)y=40;W(SetWindowPos)(ruler,HWND_TOPMOST,x,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);}
static int selected_recipe(void){
    LRESULT row=W(SendMessageA)(recipe_list,LB_GETCURSEL,0,0);
    if(row<0||row>=visible_count)return -1;
    LRESULT id=W(SendMessageA)(recipe_list,LB_GETITEMDATA,row,0);
    return id>=0&&id<RECIPE_COUNT?(int)id:-1;
}
static const char *flag_text(int level){
    switch(level){
    case 0:return "MabiPro player-reported ratio";
    case 1:return "CLASSIC: server not independently tested";
    case 2:return "CAUTION: ratio not server-verified";
    case 3:return "INCOMPLETE: cannot load";
    default:return "No recipe selected";
    }
}
static COLORREF flag_color(int level){
    if(level==0)return UI_FOREST;
    if(level==1)return RGB(137,90,15);
    if(level>=2)return RGB(155,35,41);
    return UI_MUTED;
}
static void show_details(void){
    int i=selected_recipe();static char msg[sizeof(Recipe)+512];char *p=msg;
    last_selection=i;flag_level=i<0?-1:evidence_level(&recipes[i]);
    W(SetWindowTextA)(evidence_flag,flag_text(flag_level));W(InvalidateRect)(evidence_flag,0,1);
    if(i<0){W(SetWindowTextA)(detail,"No recipes match all of the selected filters.\r\n\r\nChoose All records under Evidence, broaden rank/method/effects, or click Clear filters.\r\n\r\nRank includes lower ranks unless Exact rank is checked.");W(EnableWindow)(load_button,0);return;}
    const Recipe *r=&recipes[i];
    p=copy(p,r->name);p=copy(p,"  |  Rank ");p=copy(p,rank_names[r->rank]);p=copy(p,"  |  ");p=copy(p,method_names[r->method]);p=copy(p,"\r\n");
    p=copy(p,status_names[r->status]);p=copy(p,"\r\n");p=copy(p,r->variant);p=copy(p,"\r\n");p=copy(p,r->effect_summary);p=copy(p,"\r\n\r\n");
    int total=0;
    for(int j=0;j<3;j++)if(r->ingredient[j][0]){
        p=copy(p,r->ingredient[j]);p=copy(p,": ");
        if(r->complete){p=percent(p,r->pct[j]);total+=r->pct[j];p=copy(p,"  |  Stop at ");p=percent(p,total);}else p=copy(p,"see notes (incomplete)");
        p=copy(p,"\r\n");
    }
    if(!r->complete)p=copy(p,"Cannot load: complete measurements not available.\r\n");
    p=copy(p,"\r\nFOOD EFFECTS\r\n");p=copy(p,r->effect_detail);p=copy(p,"\r\n\r\nRECIPE NOTES\r\n");p=copy(p,r->notes);p=copy(p,"\r\n\r\nSources: ");p=copy(p,r->source);p=copy(p,"\r\nID: ");copy(p,r->id);
    W(SetWindowTextA)(detail,msg);W(EnableWindow)(load_button,recipe_loadable(r));
}
/* Read stable values stored in the native controls, not assumed positions. */
static int combo_filter(HWND h){
    LRESULT row=W(SendMessageA)(h,CB_GETCURSEL,0,0);
    if(row<0)return -1;
    LRESULT value=W(SendMessageA)(h,CB_GETITEMDATA,row,0);
    return value<=0?-1:(int)value-1;
}
static int same_string(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void refresh_recipes(int force){
    if(!ready||clearing_filters||filter_busy)return;
    char search[100],item[256],count_text[80];int old=selected_recipe(),sel=0,expected=0;
    W(GetWindowTextA)(search_edit,search,sizeof search);
    int method=combo_filter(method_combo),rank=combo_filter(rank_combo),evidence=combo_filter(evidence_combo),effect=combo_filter(effect_combo);
    int exact=W(SendMessageA)(exact_check,BM_GETCHECK,0,0)==1;
    if(!force&&method==last_method&&rank==last_rank&&evidence==last_evidence&&exact==last_exact&&effect==last_effect&&same_string(search,last_search)){
        if(old!=last_selection)show_details();
        return;
    }
    filter_busy=1;last_method=method;last_rank=rank;last_evidence=evidence;last_exact=exact;last_effect=effect;copy(last_search,search);
    W(SendMessageA)(recipe_list,WM_SETREDRAW,0,0);
    W(SendMessageA)(recipe_list,LB_RESETCONTENT,0,0);visible_count=0;
    for(int i=0;i<RECIPE_COUNT;i++){
        const Recipe *r=&recipes[i];
        if(!effect_matches(r,effect)||!(exact?recipe_matches_mode(r,search,method,rank,evidence,1):recipe_matches(r,search,method,rank,evidence)))continue;
        expected++;
        char *p=copy(item,"R ");p=copy(p,rank_names[r->rank]);p=copy(p," | ");p=copy(p,r->name);p=copy(p," | ");p=copy(p,r->effect_summary);p=copy(p," | ");p=copy(p,r->variant);p=copy(p," | ");p=copy(p,status_names[r->status]);
        if(!r->complete)p=copy(p," [no ratios]");
        LRESULT idx=W(SendMessageA)(recipe_list,LB_ADDSTRING,0,(LPARAM)item);
        if(idx<0||idx>=RECIPE_COUNT)continue;
        if(W(SendMessageA)(recipe_list,LB_SETITEMDATA,idx,i)<0){W(SendMessageA)(recipe_list,LB_DELETESTRING,idx,0);continue;}
        if(i==old)sel=(int)idx;
        visible_count++;
    }
    char *p=number(count_text,visible_count);p=copy(p," / ");p=number(p,RECIPE_COUNT);p=copy(p," records");
    if(expected!=visible_count)copy(p," (list error)");
    W(SetWindowTextA)(recipe_count,count_text);
    if(visible_count)W(SendMessageA)(recipe_list,LB_SETCURSEL,sel,0);
    W(SendMessageA)(recipe_list,WM_SETREDRAW,1,0);
    W(InvalidateRect)(recipe_list,0,1);
    filter_busy=0;show_details();
}
static void clear_filters(void){
    clearing_filters=1;
    W(SetWindowTextA)(search_edit,"");
    W(SendMessageA)(method_combo,CB_SETCURSEL,0,0);
    W(SendMessageA)(rank_combo,CB_SETCURSEL,0,0);
    W(SendMessageA)(evidence_combo,CB_SETCURSEL,0,0);
    W(SendMessageA)(effect_combo,CB_SETCURSEL,0,0);
    W(SendMessageA)(exact_check,BM_SETCHECK,0,0);
    clearing_filters=0;
    refresh_recipes(1);
}
static void active_caption(int modified){
    char msg[180],*p=msg;
    if(active_recipe<0)copy(msg,"Manual percentages");else{
        const Recipe *r=&recipes[active_recipe];p=copy(p,r->name);p=copy(p," | Rank ");p=copy(p,rank_names[r->rank]);p=copy(p," | ");p=copy(p,method_names[r->method]);p=copy(p," | ");p=copy(p,flag_text(evidence_level(r)));if(modified)copy(p," | Edited");
    }
    W(SetWindowTextA)(active_label,msg);W(InvalidateRect)(active_label,0,1);
    W(SetWindowTextA)(active_effect,active_recipe<0?"No active recipe effects":modified?"Recipe edited - reference effects only":recipes[active_recipe].effect_summary);
    W(EnableWindow)(active_effect_button,active_recipe>=0);
}
static void manual_mode(void){active_recipe=-1;for(int j=0;j<3;j++){char buf[30],*p=copy(buf,"Ingredient ");p=number(p,j+1);copy(p," (%)");W(SetWindowTextA)(ingredient_labels[j],buf);}active_caption(0);}
static void apply_recipe(void){
    int i=selected_recipe();if(i<0)return;const Recipe *r=&recipes[i];if(!recipe_loadable(r))return;
    active_recipe=i;loading=1;
    for(int j=0;j<3;j++){char buf[20];char *p=number(buf,r->pct[j]/10);if(r->pct[j]%10){*p++='.';*p++=(char)('0'+r->pct[j]%10);*p=0;}W(SetWindowTextA)(ed[j],buf);W(SetWindowTextA)(ingredient_labels[j],r->ingredient[j][0]?r->ingredient[j]:"Unused slot");}
    loading=0;active_caption(0);update();
}
static HWND combo(int id,int x,int y,int width,const char *first,const char *base,int n,int stride,int initial){
    HWND h=control("COMBOBOX","",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST,0,x,y,width,260,id);
    LRESULT row=W(SendMessageA)(h,CB_ADDSTRING,0,(LPARAM)first);
    if(row<0||W(SendMessageA)(h,CB_SETITEMDATA,row,0)<0)W(ExitProcess)(1);
    for(int i=0;i<n;i++){
        row=W(SendMessageA)(h,CB_ADDSTRING,0,(LPARAM)(base+i*stride));
        if(row<0||W(SendMessageA)(h,CB_SETITEMDATA,row,i+1)<0)W(ExitProcess)(1);
    }
    W(SendMessageA)(h,CB_SETCURSEL,initial,0);return h;
}
/* Settings-only theme; overlay paint and interaction are independent. */
static void ui_text(HDC dc,const char *s,int x,int y,int w,int h,HFONT f,COLORREF c,UINT align){
    RECT r={x,y,x+w,y+h};HGDIOBJ old=W(SelectObject)(dc,f);W(SetBkMode)(dc,1);W(SetTextColor)(dc,c);
    W(DrawTextA)(dc,s,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    W(SelectObject)(dc,old);
}
static void ui_panel(HDC dc,int x,int y,int w,int h){
    box(dc,x,y+2,w,h,RGB(224,226,217));box(dc,x,y,w,h,UI_BORDER);
    box(dc,x+1,y+1,w-2,h-2,UI_CARD);
}
static void paint_settings(HWND h){
    PAINTSTRUCT ps;HDC dc=W(BeginPaint)(h,&ps);RECT r;W(GetClientRect)(h,&r);
    box(dc,0,0,r.right,r.bottom,UI_BG);
    box(dc,0,0,r.right,58,UI_FOREST);
    box(dc,0,58,r.right,3,RGB(190,164,105));
    ui_text(dc,"MabiPro Cooking",27,3,480,38,ui_title,WHITE,0);
    ui_text(dc,"Classic cooking  /  Offline cookbook",29,37,480,17,ui_font,RGB(210,224,214),0);
    ui_panel(dc,14,73,812,186);
    ui_text(dc,"Ruler setup",28,81,165,23,ui_bold,UI_FOREST,0);
    box(dc,28,194,784,1,UI_BORDER);
    ui_panel(dc,14,271,812,401);
    ui_text(dc,"Recipe cookbook",28,280,420,24,ui_bold,UI_FOREST,0);
    box(dc,28,380,784,1,UI_BORDER);
    W(EndPaint)(h,&ps);
}
static LRESULT draw_ui_button(const DRAWITEMSTRUCT *d){
    if(!d||d->CtlType!=4)return 0;
    RECT r=d->rcItem;int x=r.left,y=r.top,w=r.right-x,h=r.bottom-y;
    int primary=d->CtlID==ID_LOAD,disabled=(d->itemState&4)!=0,pressed=(d->itemState&1)!=0,focus=(d->itemState&16)!=0;
    COLORREF fill=disabled?UI_BG:primary?(pressed?UI_FOREST:UI_ACCENT):(pressed?RGB(208,224,211):UI_PALE);
    COLORREF ink=disabled?RGB(120,130,123):primary?WHITE:UI_FOREST;
    box(d->hDC,x,y,w,h,focus?UI_ACCENT:UI_BORDER);
    box(d->hDC,x+1,y+1,w-2,h-2,fill);
    if(focus&&w>6&&h>6){box(d->hDC,x+2,y+2,w-4,1,ink);box(d->hDC,x+2,y+h-3,w-4,1,ink);box(d->hDC,x+2,y+2,1,h-4,ink);box(d->hDC,x+w-3,y+2,1,h-4,ink);}
    char title[100];W(GetWindowTextA)(d->hwndItem,title,sizeof title);
    ui_text(d->hDC,title,x+3,y+2,w-6,h-4,ui_font,ink,DT_CENTER);
    return 1;
}
static LRESULT settings_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
        case WM_UPDATE_DONE:update_done((int)(intptr_t)w,(int)l);return 0;
        case WM_CLOSE:if(update_busy==2){W(MessageBoxA)(h,"An update download is in progress. Please wait a moment.","MabiPro Cooking update",0x40);return 0;}break;
        case WM_PAINT:paint_settings(h);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_DRAWITEM:return draw_ui_button((const DRAWITEMSTRUCT*)l);
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:{
            int field=m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX||(HWND)l==detail;
            HDC dc=(HDC)w;W(SetTextColor)(dc,(HWND)l==evidence_flag?flag_color(flag_level):((HWND)l==active_label&&active_recipe>=0?flag_color(evidence_level(&recipes[active_recipe])):UI_INK));W(SetBkColor)(dc,field?WHITE:UI_CARD);
            W(SetBkMode)(dc,field?2:1);
            return (LRESULT)(field?ui_field:ui_card);
        }
        case WM_COMMAND:{
            int id=(int)(w&0xffff),note=(int)((w>>16)&0xffff);
            if(id>=ID_A && id<=ID_WIDTH && note==EN_CHANGE){if(ready&&!loading&&id<ID_WIDTH&&active_recipe>=0){const Recipe *r=&recipes[active_recipe];int modified=0;char buf[24];for(int j=0;j<3;j++){W(GetWindowTextA)(ed[j],buf,sizeof buf);if(parse_percent(buf)!=r->pct[j])modified=1;}active_caption(modified);}update();}
            else if(id==ID_SEARCH && note==EN_CHANGE)refresh_recipes(0);
            else if(id>=ID_METHOD&&id<=ID_EVIDENCE&&(note==CBN_SELCHANGE||note==CBN_SELENDOK||note==CBN_CLOSEUP))refresh_recipes(0);
            else if(id==ID_EFFECT_FILTER&&(note==CBN_SELCHANGE||note==CBN_SELENDOK||note==CBN_CLOSEUP))refresh_recipes(0);
            else if(id==ID_ACTIVE_EFFECTS&&active_recipe>=0)W(MessageBoxA)(settings,recipes[active_recipe].effect_detail,recipes[active_recipe].name,0x40);
            else if(id==ID_EXACT_RANK)refresh_recipes(0);
            else if(id==ID_APPLY_FILTERS)refresh_recipes(1);
            else if(id==ID_RECIPES&&note==LBN_SELCHANGE)show_details();
            else if(id==ID_CHECK_UPDATE)check_updates(1);
            else if(id==ID_CLEAR_FILTERS)clear_filters();
            else if(id==ID_LOAD)apply_recipe();
            else if(id==ID_MANUAL)manual_mode();
            else if(id==ID_LOCK)toggle_lock();
            else if(id==ID_LEFT)nudge(-1,0);
            else if(id==ID_RIGHT)nudge(1,0);
            else if(id==ID_UP)nudge(0,-1);
            else if(id==ID_DOWN)nudge(0,1);
            else if(id==ID_RESET)recenter();
            else if(id==ID_HIDE){hidden=W(SendMessageA)(hide,BM_GETCHECK,0,0)!=1;W(ShowWindow)(ruler,hidden?0:4);}
            return 0;
        }
        case WM_TIMER:if(w==FILTER_TIMER)refresh_recipes(0);return 0;
        case WM_DESTROY:W(KillTimer)(h,FILTER_TIMER);if(ruler)W(DestroyWindow)(ruler);W(PostQuitMessage)(0);return 0;
    }
    return W(DefWindowProcA)(h,m,w,l);
}
/* Freestanding executable entry point: no CRT, scripts or external runtime. */
void entry(void){
    updater_entry();
    W(SetProcessDPIAware)();
    instance=W(GetModuleHandleA)(0);
    font=(HFONT)W(GetStockObject)(17);
    ru_font=W(CreateFontA)(-9,0,0,0,700,0,0,0,1,0,0,3,0,"Segoe UI");
    if(!ru_font)ru_font=font;
    ui_font=W(CreateFontA)(-14,0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
    ui_bold=W(CreateFontA)(-18,0,0,0,600,0,0,0,1,0,0,5,0,"Segoe UI");
    ui_title=W(CreateFontA)(-27,0,0,0,600,0,0,0,1,0,0,5,0,"Segoe UI");
    if(!ui_font)ui_font=font;
    if(!ui_bold)ui_bold=ui_font;
    if(!ui_title)ui_title=ui_bold;
    ui_card=W(CreateSolidBrush)(UI_CARD);ui_field=W(CreateSolidBrush)(WHITE);
    WNDCLASSA a={0};a.lpfnWndProc=settings_proc;a.hInstance=instance;a.hCursor=W(LoadCursorA)(0,(const char*)32512);a.hbrBackground=(HBRUSH)(intptr_t)16;a.lpszClassName="MabiProRulerSettings";
    WNDCLASSA b={0};b.lpfnWndProc=ruler_proc;b.hInstance=instance;b.hCursor=a.hCursor;b.lpszClassName="MabiProRulerOverlay";
    if(!W(RegisterClassA)(&a)||!W(RegisterClassA)(&b)){W(MessageBoxA)(0,"Could not register window classes.","MabiPro Cooking Ruler",16);W(ExitProcess)(1);}
    RECT r={0,0,840,686};W(AdjustWindowRectEx)(&r,WS_OVERLAPPED_SIMPLE,0,WS_EX_TOPMOST);
    settings=W(CreateWindowExA)(WS_EX_TOPMOST,a.lpszClassName,"MabiPro Cooking Ruler v" APP_VERSION,WS_OVERLAPPED_SIMPLE|WS_CLIPCHILDREN,100,24,r.right-r.left,r.bottom-r.top,0,0,instance,0);
    ruler=W(CreateWindowExA)(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,b.lpszClassName,"MabiPro Ruler",WS_POPUP,100,390,bar_width+2*PAD,HEIGHT,0,0,instance,0);
    if(!settings||!ruler||!W(SetLayeredWindowAttributes)(ruler,KEY,255,1)){W(MessageBoxA)(0,"Could not create transparent ruler.","MabiPro Cooking Ruler",16);W(ExitProcess)(1);}
    update_button=control("BUTTON","Check for updates",WS_TABSTOP|BS_OWNERDRAW,0,650,15,162,29,ID_CHECK_UPDATE);
    active_label=label("Manual percentages",28,105,784,22);
    active_effect=label("No active recipe effects",200,82,441,21);
    active_effect_button=control("BUTTON","Active food effects",WS_TABSTOP|BS_OWNERDRAW,0,650,79,162,26,ID_ACTIVE_EFFECTS);
    W(EnableWindow)(active_effect_button,0);
    for(int i=0;i<3;i++){char buf[30],*p=copy(buf,"Ingredient ");p=number(p,i+1);copy(p," (%)");ingredient_labels[i]=label(buf,28+i*190,132,180,27);}
    const char *initial[3]={"40","30","30"};
    for(int i=0;i<3;i++){ed[i]=control("EDIT",initial[i],WS_TABSTOP|0x80,0x200,28+i*190,160,178,27,ID_A+i);W(SendMessageA)(ed[i],EM_SETLIMITTEXT,8,0);}
    label("Bar width (px)",598,132,100,23);
    width_edit=control("EDIT","230",WS_TABSTOP|0x80,0x200,598,160,100,27,ID_WIDTH);W(SendMessageA)(width_edit,EM_SETLIMITTEXT,4,0);
    button("Manual",710,160,102,27,ID_MANUAL);
    status=label("",28,200,340,19);
    check=control("BUTTON","Lock (click-through)",WS_TABSTOP|BS_AUTOCHECKBOX,0,380,198,206,23,ID_LOCK);
    hide=control("BUTTON","Show measurement bar",WS_TABSTOP|BS_AUTOCHECKBOX,0,598,198,214,23,ID_HIDE);
    W(SendMessageA)(hide,BM_SETCHECK,1,0);
    label("Move 1 px:",28,230,78,19);button("<",109,223,34,28,ID_LEFT);button(">",148,223,34,28,ID_RIGHT);button("Up",187,223,42,28,ID_UP);button("Down",234,223,55,28,ID_DOWN);
    button("Recenter",301,223,104,28,ID_RESET);
    label("White = cumulative stop; gold + = amount",465,230,347,19);
    label("Search dish / ingredient / stat",28,310,245,20);label("Method",285,310,145,20);label("Your Cooking rank",442,310,129,20);label("Evidence (optional)",583,310,229,20);
    label("Food effect",462,281,94,21);
    effect_combo=combo(ID_EFFECT_FILTER,558,277,254,"All effects",&effect_filter_names[0][0],EFFECT_FILTER_COUNT,sizeof effect_filter_names[0],0);
    search_edit=control("EDIT","",WS_TABSTOP|0x80,0x200,28,333,245,27,ID_SEARCH);W(SendMessageA)(search_edit,EM_SETLIMITTEXT,96,0);
    method_combo=combo(ID_METHOD,285,333,145,"All methods",&method_names[0][0],METHOD_COUNT,sizeof method_names[0],0);
    rank_combo=combo(ID_RANK,442,333,129,"All ranks",&rank_names[0][0],RANK_COUNT,sizeof rank_names[0],0);
    evidence_combo=combo(ID_EVIDENCE,583,333,229,"All records",&status_names[0][0],STATUS_COUNT,sizeof status_names[0],0);
    exact_check=control("BUTTON","Exact rank only",WS_TABSTOP|BS_AUTOCHECKBOX,0,28,362,180,18,ID_EXACT_RANK);
    recipe_count=label("",28,389,180,22);
    button("Apply filters",214,385,120,26,ID_APPLY_FILTERS);
    button("Clear filters",340,385,120,26,ID_CLEAR_FILTERS);
    evidence_flag=label("",476,389,336,22);
    recipe_list=control("LISTBOX","",WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,0x200,28,414,432,207,ID_RECIPES);
    W(SendMessageA)(recipe_list,LB_SETHORIZONTALEXTENT,1700,0);
    detail=control("EDIT","",WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,0x200,476,414,336,207,0);
    load_button=control("BUTTON","Load selected recipe",WS_TABSTOP|BS_OWNERDRAW,0,476,632,336,30,ID_LOAD);
    label("Amber = classic source; red = uncertain / incomplete.\r\nAll complete ratios load without prompts.",28,631,432,36);
    ready=1;update();refresh_recipes(1);W(SetTimer)(settings,FILTER_TIMER,150,0);W(ShowWindow)(settings,5);recenter();W(ShowWindow)(ruler,4);W(UpdateWindow)(settings);W(UpdateWindow)(ruler);
    if(!skip_startup_check)check_updates(0);
    MSG msg;int result;while((result=W(GetMessageA)(&msg,0,0,0))>0){W(TranslateMessage)(&msg);W(DispatchMessageA)(&msg);}
    if(ru_font!=font)W(DeleteObject)(ru_font);
    if(ui_title!=ui_bold)W(DeleteObject)(ui_title);
    if(ui_bold!=ui_font)W(DeleteObject)(ui_bold);
    if(ui_font!=font)W(DeleteObject)(ui_font);
    W(DeleteObject)(ui_card);W(DeleteObject)(ui_field);
    W(ExitProcess)(result<0?1:0);
}
