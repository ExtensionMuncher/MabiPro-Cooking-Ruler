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
#define ID_VARIANT 214
#define ID_RECIPE_TAB 215
#define ID_EFFECT_TAB 216
#define ID_SOURCE_TAB 217
#define ID_THEME 218
#define FILTER_TIMER 1
static HWND settings,ruler,ed[3],width_edit,status,check,hide;
static HWND search_edit,method_combo,rank_combo,evidence_combo,recipe_list,detail,recipe_count,load_button,active_label,ingredient_labels[3],evidence_flag,exact_check,effect_combo,active_effect_button;
static HWND variant_combo,effect_view,theme_button,tab_recipe,tab_effect,tab_source;
static HFONT mono_font;
static int dark=0,detail_tab=0,selected_variant=-1,variant_busy=0;
static int layout_h=686;
static int matching[RECIPE_COUNT],match_count;
static int loading=0,active_recipe=-1,visible_count=0,clearing_filters=0,filter_busy=0,flag_level=-1;
static int last_method=-9,last_rank=-9,last_evidence=-9,last_exact=-9,last_effect=-9,last_selection=-9;
static char last_search[100];
static HINSTANCE instance;
static HFONT font,ru_font,ui_font,ui_bold,ui_title;
static HBRUSH ui_card,ui_field;
#define UI_BG (dark?RGB(22,25,31):RGB(242,244,247))
#define UI_CARD (dark?RGB(31,37,45):RGB(255,255,255))
#define UI_FIELD (dark?RGB(19,24,30):RGB(250,251,252))
#define UI_INK (dark?RGB(226,232,239):RGB(33,45,55))
#define UI_MUTED (dark?RGB(164,177,192):RGB(83,100,115))
#define UI_FOREST (dark?RGB(22,47,45):RGB(35,73,65))
#define UI_BORDER (dark?RGB(56,68,81):RGB(199,209,218))
#define UI_ACCENT (dark?RGB(57,114,100):RGB(46,110,96))
#define UI_PALE (dark?RGB(43,52,63):RGB(232,239,241))
#define UI_POS (dark?RGB(126,221,166):RGB(19,113,63))
#define UI_NEG (dark?RGB(255,154,150):RGB(160,42,48))
/* Only a per-user display preference is persisted. No game access or config
   beside the executable; the setting survives replacing the EXE. */
#define HKCU ((HANDLE)(intptr_t)(int32_t)0x80000001u)
#define THEME_KEY "Software\\MabiProCookingRuler"
static void load_theme(void){
    DWORD v=0,size=sizeof v;
    dark=W(RegGetValueA)(HKCU,THEME_KEY,"DarkMode",0x10,0,&v,&size)==0&&size==sizeof v&&v==1;
}
static void save_theme(void){
    HANDLE key=0;DWORD v=dark?1u:0u;
    if(W(RegCreateKeyExA)(HKCU,THEME_KEY,0,0,0,2,0,&key,0)==0){
        W(RegSetValueExA)(key,"DarkMode",0,4,(const unsigned char*)&v,sizeof v);
        W(RegCloseKey)(key);
    }
}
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
static int group_id(void){
    LRESULT row=W(SendMessageA)(recipe_list,LB_GETCURSEL,0,0);
    if(row<0||row>=visible_count)return -1;
    LRESULT id=W(SendMessageA)(recipe_list,LB_GETITEMDATA,row,0);
    return id>=0&&id<RECIPE_COUNT?(int)id:-1;
}
static int same_string(const char *a,const char *b);
static int name_order(const char *a,const char *b);
static int same_dish(int a,int b){return a>=0&&b>=0&&recipes[a].method==recipes[b].method&&name_order(recipes[a].name,recipes[b].name)==0;}
static int selected_recipe(void){int i=group_id();return same_dish(i,selected_variant)?selected_variant:i;}
static int preference(int i){const Recipe *r=&recipes[i];return r->status==0?100:r->preferred?90:r->complete?(r->status==2?70:50):0;}
static void refresh_variants(int desired){
    int g=group_id();variant_busy=1;selected_variant=-1;
    W(SendMessageA)(variant_combo,CB_RESETCONTENT,0,0);
    if(g>=0){
      int sel=0,idx=0;char item[180];
      for(int pass=0;pass<2;pass++)for(int j=0;j<match_count;j++){
        int i=matching[j];if(!same_dish(g,i)||(pass==0)!=(i==g))continue;
        const Recipe *r=&recipes[i];char *p=copy(item,r->variant);p=copy(p," | ");
        if(r->complete){for(int k=0;k<3;k++)if(r->pct[k]){if(k)p=copy(p," / ");p=percent(p,r->pct[k]);}}else p=copy(p,"Incomplete");
        LRESULT row=W(SendMessageA)(variant_combo,CB_ADDSTRING,0,(LPARAM)item);
        if(row>=0){W(SendMessageA)(variant_combo,CB_SETITEMDATA,row,i+1);if(i==desired)sel=idx;idx++;}
      }
      if(idx){W(SendMessageA)(variant_combo,CB_SETCURSEL,sel,0);selected_variant=(int)W(SendMessageA)(variant_combo,CB_GETITEMDATA,sel,0)-1;}
    }
    variant_busy=0;W(EnableWindow)(variant_combo,g>=0);
}
static const char *flag_text(int level){
    switch(level){
    case 0:return "MabiPro player-reported ratio";
    case 1:return "Classic source | server untested";
    case 2:return "Reference | server untested";
    case 3:return "Incomplete ratio";
    default:return "No recipe selected";
    }
}
static COLORREF flag_color(int level){
    if(level==0)return UI_POS;
    if(level==1)return dark?RGB(239,193,111):RGB(137,90,15);
    if(level>=2)return UI_NEG;
    return UI_MUTED;
}
static char *padcol(char *p,const char *v,int width){int n=0;while(*v&&n<width){*p++=*v++;n++;}while(n++<width)*p++=' ';*p=0;return p;}
/* Render a read-only, selectable document in the Windows Rich Edit control.
   A system-only DLL load prevents local DLL search hijacking. If it is unavailable,
   the original plain-text view still provides every effect. */
static char *rtf_escape(char *p,const char *s){
    while(*s){if(*s=='{'||*s=='}'||*s=='\\')*p++='\\';*p++=*s++;}*p=0;return p;
}
static char *rtf_color(char *p,COLORREF c){
    p=copy(p,"\\red");p=number(p,c&255);p=copy(p,"\\green");p=number(p,(c>>8)&255);p=copy(p,"\\blue");p=number(p,(c>>16)&255);return copy(p,";");
}
typedef struct {const char *p;int left;} EffectStream;
static DWORD effect_stream_read(uintptr_t cookie,unsigned char *dest,LONG cap,LONG *read){
    EffectStream *s=(EffectStream*)cookie;int n=cap<s->left?cap:s->left;if(n<0)n=0;
    for(int i=0;i<n;i++)dest[i]=(unsigned char)s->p[i];
    s->p+=n;s->left-=n;*read=n;return 0;
}
/* All cookbook tabs share the same font, margins, section hierarchy, and theme. */
static char *rtf_text_n(char *p,const char *s,int n){
    while(n--&&*s){
        if(*s=='\r'){s++;continue;}
        if(*s=='\n'){p=copy(p,"\\line ");s++;continue;}
        if(*s=='{'||*s=='}'||*s=='\\')*p++='\\';
        *p++=*s++;
    }
    *p=0;return p;
}
static char *rtf_par(char *p,const char *s,int n,int muted){
    p=copy(p,muted?"\\pard\\plain\\f0\\li180\\ri180\\sa80\\fs20\\cf2 ":"\\pard\\plain\\f0\\li180\\ri180\\sa90\\fs22\\cf1 ");
    p=rtf_text_n(p,s,n);return copy(p,"\\par ");
}
static char *rtf_section(char *p,const char *s){
    p=copy(p,"\\pard\\plain\\f0\\li180\\ri180\\sb180\\sa70\\fs26\\b\\cf1 ");
    p=rtf_escape(p,s);return copy(p,"\\par ");
}
static char *rtf_recipe(char *p,const Recipe *r){
    p=rtf_section(p,"Ingredients");
    const char *layout="\\pard\\plain\\f0\\li180\\ri180\\tqr\\tx5200\\tqr\\tx6900\\sa0\\sb0\\sl350\\slmult0 ";
    p=copy(p,layout);p=copy(p,"\\fs20\\b\\cf2\\brdrb\\brdrs\\brdrw10\\brdrcf5\\brsp20 Ingredient\\tab Amount\\tab Stop\\par ");
    int total=0;
    for(int j=0;j<3;j++)if(r->ingredient[j][0]){
        p=copy(p,layout);p=copy(p,"\\fs22\\cf1 ");p=rtf_escape(p,r->ingredient[j]);p=copy(p,"\\tab {\\b ");
        char amount[20],stop[20];
        if(r->complete){percent(amount,r->pct[j]);total+=r->pct[j];percent(stop,total);}
        else{if(r->pct[j]>=0)percent(amount,r->pct[j]);else copy(amount,"Unknown");copy(stop,"--");}
        p=rtf_escape(p,amount);p=copy(p,"}\\tab {\\b ");p=rtf_escape(p,stop);p=copy(p,"}\\par ");
    }
    const char *note=r->complete?"Stop = cumulative fill of the whole ruler.":"Cannot load: complete measurements not available.";
    p=copy(p,"\\pard\\plain\\f0\\li180\\ri180\\sb160\\sa90\\fs20\\cf2 ");
    p=rtf_escape(p,note);return copy(p,"\\par ");
}
static char *rtf_sources(char *p,const Recipe *r){
    p=rtf_section(p,"Evidence");
    p=rtf_par(p,status_names[r->status],slen(status_names[r->status]),0);
    p=rtf_par(p,r->variant,slen(r->variant),1);
    if(r->notes[0]){p=rtf_section(p,"Research notes");p=rtf_par(p,r->notes,slen(r->notes),0);}
    p=rtf_section(p,"Source links");
    const char *u=r->source;
    if(!*u)p=rtf_par(p,"No source links recorded.",slen("No source links recorded."),1);
    while(*u){
        const char *end=u;
        while(*end&&!(end[0]==' '&&end[1]=='|'&&end[2]==' '))end++;
        const char *nl=u;while(nl<end&&*nl!='\r'&&*nl!='\n')nl++;
        if(nl<end){p=rtf_par(p,u,(int)(nl-u),0);while(nl<end&&(*nl=='\r'||*nl=='\n'))nl++;}
        else nl=u;
        p=copy(p,"\\pard\\plain\\f0\\li180\\ri180\\sa150\\fs20\\cf2 ");
        p=rtf_text_n(p,nl,(int)(end-nl));p=copy(p,"\\par ");
        u=*end?end+3:end;
    }
    p=rtf_section(p,"Record ID");p=rtf_par(p,r->id,slen(r->id),0);
    return rtf_par(p,"Full source-specific evidence is in data/recipes.json.",slen("Full source-specific evidence is in data/recipes.json."),1);
}
static int render_tab(const Recipe *r){
    if(!effect_view)return 0;
    static char doc[sizeof(Recipe)*3+4096];char *p=doc;
    p=copy(p,"{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0 Segoe UI;}}{\\colortbl;");
    p=rtf_color(p,UI_INK);p=rtf_color(p,UI_MUTED);p=rtf_color(p,UI_POS);p=rtf_color(p,UI_NEG);p=rtf_color(p,UI_BORDER);
    p=copy(p,"}\\viewkind4\\uc1\\pard\\li180\\ri180\\sb150\\sa40\\fs30\\b\\cf1 ");
    p=rtf_escape(p,r->name);
    p=copy(p,"\\par\\pard\\plain\\f0\\li180\\ri180\\sa70\\fs20\\cf2 Rank ");
    p=rtf_escape(p,rank_names[r->rank]);p=copy(p,"  |  ");p=rtf_escape(p,method_names[r->method]);p=copy(p,"\\par ");
    if(detail_tab==0)p=rtf_recipe(p,r);
    else if(detail_tab==1)p=copy(p,r->effect_rtf);
    else p=rtf_sources(p,r);
    p=copy(p,"}");
    EffectStream source={doc,slen(doc)};EDITSTREAM stream={(uintptr_t)&source,0,effect_stream_read};
    W(SendMessageA)(effect_view,EM_SETBKGNDCOLOR,0,(LPARAM)UI_FIELD);
    W(SendMessageA)(effect_view,EM_SETREADONLY,0,0);
    LRESULT chars=W(SendMessageA)(effect_view,EM_STREAMIN,SF_RTF,(LPARAM)&stream);
    W(SendMessageA)(effect_view,EM_SETREADONLY,1,0);
    if(stream.error||source.left||chars<=0)return 0;
    W(SendMessageA)(effect_view,EM_SETSEL,0,0);
    W(SendMessageA)(effect_view,EM_SCROLLCARET,0,0);return 1;
}
static void detail_visibility(int rich){
    W(ShowWindow)(detail,rich?0:5);
    if(effect_view)W(ShowWindow)(effect_view,rich?5:0);
}
static void show_details(void){
    int i=selected_recipe();static char msg[sizeof(Recipe)+2048];char *p=msg;
    last_selection=i;flag_level=i<0?-1:evidence_level(&recipes[i]);
    W(SetWindowTextA)(evidence_flag,flag_text(flag_level));W(InvalidateRect)(evidence_flag,0,1);
    W(InvalidateRect)(tab_recipe,0,1);W(InvalidateRect)(tab_effect,0,1);W(InvalidateRect)(tab_source,0,1);
    if(i<0){detail_visibility(0);W(SetWindowTextA)(detail,"No recipes match these filters.\r\n\r\nBroaden the search or choose Clear filters.");W(EnableWindow)(load_button,0);return;}
    const Recipe *r=&recipes[i];
    if(render_tab(r)){
        W(SetWindowTextA)(detail,"");detail_visibility(1);
        W(EnableWindow)(load_button,recipe_loadable(r));W(InvalidateRect)(settings,0,1);return;
    }
    detail_visibility(0);
    p=copy(p,r->name);p=copy(p,"  |  Rank ");p=copy(p,rank_names[r->rank]);p=copy(p,"  |  ");p=copy(p,method_names[r->method]);p=copy(p,"\r\n\r\n");
    if(detail_tab==0){
      p=copy(p,"INGREDIENTS                  AMOUNT      STOP\r\n");
      p=copy(p,"-----------------------------------------------\r\n");
      int total=0;
      for(int j=0;j<3;j++)if(r->ingredient[j][0]){
        char a[20],b[20];if(slen(r->ingredient[j])>29){p=copy(p,r->ingredient[j]);p=copy(p,"\r\n");p=padcol(p,"",29);}else p=padcol(p,r->ingredient[j],29);
        if(r->complete){percent(a,r->pct[j]);total+=r->pct[j];percent(b,total);}
        else{if(r->pct[j]>=0)percent(a,r->pct[j]);else copy(a,"Unknown");copy(b,"--");}
        p=padcol(p,a,12);p=copy(p,b);p=copy(p,"\r\n");
      }
      p=copy(p,"\r\n");p=copy(p,r->complete?"Stop = cumulative fill of the whole ruler.":"Cannot load: complete measurements not available.");p=copy(p,"\r\n\r\n");

    }else if(detail_tab==1)p=copy(p,r->effect_detail);
    else{
      p=copy(p,"EVIDENCE\r\n");p=copy(p,status_names[r->status]);p=copy(p,"\r\n");p=copy(p,r->variant);p=copy(p,"\r\n\r\n");p=copy(p,r->notes);
      p=copy(p,"\r\n\r\nSOURCE LINKS\r\n");const char *u=r->source;while(*u){if(u[0]==' '&&u[1]=='|'&&u[2]==' '){p=copy(p,"\r\n\r\n");u+=3;}else *p++=*u++;}*p=0;
      p=copy(p,"\r\n\r\nRecord ID: ");p=copy(p,r->id);p=copy(p,"\r\nFull source-specific evidence is in data/recipes.json.");
    }
    W(SetWindowTextA)(detail,msg);W(SendMessageA)(detail,EM_SETSEL,0,0);W(SendMessageA)(detail,EM_SCROLLCARET,0,0);
    W(EnableWindow)(load_button,recipe_loadable(r));W(InvalidateRect)(settings,0,1);
}
/* Read stable values stored in the native controls, not assumed positions. */
static int combo_filter(HWND h){
    LRESULT row=W(SendMessageA)(h,CB_GETCURSEL,0,0);
    if(row<0)return -1;
    LRESULT value=W(SendMessageA)(h,CB_GETITEMDATA,row,0);
    return value<=0?-1:(int)value-1;
}
static int same_string(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int name_order(const char *a,const char *b){while(*a&&lower_ascii(*a)==lower_ascii(*b)){a++;b++;}return lower_ascii(*a)-lower_ascii(*b);}
static void refresh_recipes(int force){
    if(!ready||clearing_filters||filter_busy)return;
    char search[100],item[256],count_text[80];int old=selected_recipe(),sel=0,expected=0;
    W(GetWindowTextA)(search_edit,search,sizeof search);
    int method=combo_filter(method_combo),rank=combo_filter(rank_combo),evidence=combo_filter(evidence_combo),effect=combo_filter(effect_combo);
    int exact=W(SendMessageA)(exact_check,BM_GETCHECK,0,0)==1;
    if(!force&&method==last_method&&rank==last_rank&&evidence==last_evidence&&exact==last_exact&&effect==last_effect&&same_string(search,last_search)){
        if(old!=last_selection){refresh_variants(-1);show_details();}
        return;
    }
    filter_busy=1;last_method=method;last_rank=rank;last_evidence=evidence;last_exact=exact;last_effect=effect;copy(last_search,search);
    W(SendMessageA)(recipe_list,WM_SETREDRAW,0,0);
    W(SendMessageA)(recipe_list,LB_RESETCONTENT,0,0);visible_count=0;match_count=0;
    int groups[RECIPE_COUNT],counts[RECIPE_COUNT];
    for(int i=0;i<RECIPE_COUNT;i++){
      const Recipe *r=&recipes[i];
      if(!effect_matches(r,effect)||!(exact?recipe_matches_mode(r,search,method,rank,evidence,1):recipe_matches(r,search,method,rank,evidence)))continue;
      matching[match_count++]=i;int g=0;while(g<expected&&!same_dish(groups[g],i))g++;
      if(g==expected){groups[expected]=i;counts[expected++]=1;}
      else{counts[g]++;if(preference(i)>preference(groups[g]))groups[g]=i;}
    }
    /* Alphabetical by dish, with all matching ratio variants in the selector. */
    for(int j=1;j<expected;j++){int i=j;while(i>0&&name_order(recipes[groups[i]].name,recipes[groups[i-1]].name)<0){int q=groups[i];groups[i]=groups[i-1];groups[i-1]=q;q=counts[i];counts[i]=counts[i-1];counts[i-1]=q;i--;}}
    for(int j=0;j<expected;j++){
      int i=groups[j];const Recipe *r=&recipes[i];char *p=copy(item,rank_names[r->rank]);p=copy(p," | ");p=copy(p,r->name);
      if(counts[j]>1){p=copy(p,"  (");p=number(p,counts[j]);p=copy(p,")");}
      if(!r->complete)p=copy(p,"  [no ratio]");
      LRESULT idx=W(SendMessageA)(recipe_list,LB_ADDSTRING,0,(LPARAM)item);
      if(idx<0||idx>=RECIPE_COUNT)continue;
      if(W(SendMessageA)(recipe_list,LB_SETITEMDATA,idx,i)<0){W(SendMessageA)(recipe_list,LB_DELETESTRING,idx,0);continue;}
      if(same_dish(i,old))sel=(int)idx;
      visible_count++;
    }
    char *p=number(count_text,visible_count);p=copy(p," dishes / ");p=number(p,match_count);p=copy(p," variants");
    if(expected!=visible_count)copy(p," (list error)");
    W(SetWindowTextA)(recipe_count,count_text);
    if(visible_count)W(SendMessageA)(recipe_list,LB_SETCURSEL,sel,0);
    W(SendMessageA)(recipe_list,WM_SETREDRAW,1,0);
    W(InvalidateRect)(recipe_list,0,1);
    filter_busy=0;refresh_variants(old);show_details();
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
    char msg[256],*p=msg;
    if(active_recipe<0)copy(msg,"Manual percentages");else{
        const Recipe *r=&recipes[active_recipe];p=copy(p,r->name);p=copy(p," | Rank ");p=copy(p,rank_names[r->rank]);p=copy(p," | ");p=copy(p,method_names[r->method]);p=copy(p," | ");p=copy(p,r->variant);if(modified)copy(p," | Edited (reference effects)");
    }
    W(SetWindowTextA)(active_label,msg);W(InvalidateRect)(active_label,0,1);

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
    box(dc,x,y+2,w,h,UI_BG);box(dc,x,y,w,h,UI_BORDER);
    box(dc,x+1,y+1,w-2,h-2,UI_CARD);
}
static void resize_cookbook(int height){
    if(!ready||height<686)return;
    layout_h=height;int extra=height-686;
    W(SetWindowPos)(recipe_list,0,28,407,347,249+extra,0x14);
    W(SetWindowPos)(detail,0,390,468,542,151+extra,0x14);
    if(effect_view)W(SetWindowPos)(effect_view,0,390,468,542,151+extra,0x14);
    W(SetWindowPos)(load_button,0,390,626+extra,542,30,0x14);
    W(InvalidateRect)(settings,0,1);
}
static void paint_settings(HWND h){
    PAINTSTRUCT ps;HDC dc=W(BeginPaint)(h,&ps);RECT r;W(GetClientRect)(h,&r);
    box(dc,0,0,r.right,r.bottom,UI_BG);
    box(dc,0,0,r.right,56,UI_FOREST);
    ui_text(dc,"MabiPro Cooking Ruler",24,4,600,34,ui_title,WHITE,0);
    ui_text(dc,"v1.3   /   Classic cookbook",26,37,500,16,ui_font,RGB(205,222,216),0);
    ui_panel(dc,14,64,932,181);
    ui_text(dc,"Ruler setup",28,72,164,24,ui_bold,UI_INK,0);
    ui_panel(dc,14,255,932,layout_h-269);
    ui_text(dc,"Recipe cookbook",28,261,400,24,ui_bold,UI_INK,0);
    box(dc,28,376,904,1,UI_BORDER);
    W(EndPaint)(h,&ps);
}
static LRESULT draw_ui_button(const DRAWITEMSTRUCT *d){
    if(!d||d->CtlType!=4)return 0;
    RECT r=d->rcItem;int x=r.left,y=r.top,w=r.right-x,h=r.bottom-y;
    int selected_tab=d->CtlID>=ID_RECIPE_TAB&&d->CtlID<=ID_SOURCE_TAB&&(int)d->CtlID-ID_RECIPE_TAB==detail_tab;
    int primary=d->CtlID==ID_LOAD||selected_tab,disabled=(d->itemState&4)!=0,pressed=(d->itemState&1)!=0,focus=(d->itemState&16)!=0;
    COLORREF fill=disabled?UI_BG:primary?(pressed?UI_FOREST:UI_ACCENT):(pressed?UI_ACCENT:UI_PALE);
    COLORREF ink=disabled?UI_MUTED:primary?WHITE:UI_INK;
    box(d->hDC,x,y,w,h,focus?UI_ACCENT:UI_BORDER);
    box(d->hDC,x+1,y+1,w-2,h-2,fill);
    if(selected_tab)box(d->hDC,x+1,y+h-4,w-2,3,dark?RGB(126,221,166):UI_FOREST);
    if(focus&&w>6&&h>6){box(d->hDC,x+2,y+2,w-4,1,ink);box(d->hDC,x+2,y+h-3,w-4,1,ink);box(d->hDC,x+2,y+2,1,h-4,ink);box(d->hDC,x+w-3,y+2,1,h-4,ink);}
    char title[100];W(GetWindowTextA)(d->hwndItem,title,sizeof title);
    ui_text(d->hDC,title,x+3,y+2,w-6,h-4,ui_font,ink,DT_CENTER);
    return 1;
}
static LRESULT settings_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
        case WM_GETMINMAXINFO:{
            /* The compact ruler setup stays fixed; the cookbook grows vertically. */
            MINMAXINFO *mm=(MINMAXINFO*)l;RECT rr={0,0,960,686};
            W(AdjustWindowRectEx)(&rr,WS_OVERLAPPED_RESIZE,0,WS_EX_TOPMOST);
            mm->ptMinTrackSize.x=mm->ptMaxTrackSize.x=rr.right-rr.left;
            mm->ptMinTrackSize.y=rr.bottom-rr.top;
            return 0;
        }
        case WM_SIZE:if(ready){RECT r;W(GetClientRect)(h,&r);resize_cookbook(r.bottom);}return 0;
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
            HDC dc=(HDC)w;W(SetTextColor)(dc,(HWND)l==evidence_flag?flag_color(flag_level):UI_INK);W(SetBkColor)(dc,field?UI_FIELD:UI_CARD);
            W(SetBkMode)(dc,field?2:1);
            return (LRESULT)(field?ui_field:ui_card);
        }
        case WM_COMMAND:{
            int id=(int)(w&0xffff),note=(int)((w>>16)&0xffff);
            if(id>=ID_A && id<=ID_WIDTH && note==EN_CHANGE){if(ready&&!loading&&id<ID_WIDTH&&active_recipe>=0){const Recipe *r=&recipes[active_recipe];int modified=0;char buf[24];for(int j=0;j<3;j++){W(GetWindowTextA)(ed[j],buf,sizeof buf);if(parse_percent(buf)!=r->pct[j])modified=1;}active_caption(modified);}update();}
            else if(id==ID_SEARCH && note==EN_CHANGE)refresh_recipes(0);
            else if(id>=ID_METHOD&&id<=ID_EVIDENCE&&(note==CBN_SELCHANGE||note==CBN_SELENDOK||note==CBN_CLOSEUP))refresh_recipes(0);
            else if(id==ID_EFFECT_FILTER&&(note==CBN_SELCHANGE||note==CBN_SELENDOK||note==CBN_CLOSEUP))refresh_recipes(0);
            else if(id==ID_ACTIVE_EFFECTS&&active_recipe>=0){int found=0;for(int j=0;j<match_count;j++)if(matching[j]==active_recipe)found=1;if(!found)clear_filters();for(int k=0;k<visible_count;k++){int g=(int)W(SendMessageA)(recipe_list,LB_GETITEMDATA,k,0);if(same_dish(g,active_recipe)){W(SendMessageA)(recipe_list,LB_SETCURSEL,k,0);refresh_variants(active_recipe);break;}}detail_tab=1;show_details();}
            else if(id==ID_VARIANT&&!variant_busy&&(note==CBN_SELCHANGE||note==CBN_SELENDOK)){int row=(int)W(SendMessageA)(variant_combo,CB_GETCURSEL,0,0);if(row>=0)selected_variant=(int)W(SendMessageA)(variant_combo,CB_GETITEMDATA,row,0)-1;show_details();}
            else if(id>=ID_RECIPE_TAB&&id<=ID_SOURCE_TAB){detail_tab=id-ID_RECIPE_TAB;show_details();}
            else if(id==ID_THEME){dark=!dark;save_theme();W(DeleteObject)(ui_card);W(DeleteObject)(ui_field);ui_card=W(CreateSolidBrush)(UI_CARD);ui_field=W(CreateSolidBrush)(UI_FIELD);W(SetWindowTextA)(theme_button,dark?"Light mode":"Dark mode");show_details();W(InvalidateRect)(settings,0,1);W(RedrawWindow)(settings,0,0,0x185);}

            else if(id==ID_EXACT_RANK)refresh_recipes(0);
            else if(id==ID_APPLY_FILTERS)refresh_recipes(1);
            else if(id==ID_RECIPES&&note==LBN_SELCHANGE){refresh_variants(-1);detail_tab=0;show_details();}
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
    load_theme();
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
    ui_card=W(CreateSolidBrush)(UI_CARD);ui_field=W(CreateSolidBrush)(UI_FIELD);
    mono_font=W(CreateFontA)(-13,0,0,0,400,0,0,0,1,0,0,5,0,"Consolas");if(!mono_font)mono_font=ui_font;
    WNDCLASSA a={0};a.lpfnWndProc=settings_proc;a.hInstance=instance;a.hCursor=W(LoadCursorA)(0,(const char*)32512);a.hbrBackground=(HBRUSH)(intptr_t)16;a.lpszClassName="MabiProRulerSettings";
    WNDCLASSA b={0};b.lpfnWndProc=ruler_proc;b.hInstance=instance;b.hCursor=a.hCursor;b.lpszClassName="MabiProRulerOverlay";
    if(!W(RegisterClassA)(&a)||!W(RegisterClassA)(&b)){W(MessageBoxA)(0,"Could not register window classes.","MabiPro Cooking Ruler",16);W(ExitProcess)(1);}
    int screen_h=W(GetSystemMetrics)(1);int initial_h=screen_h>860?screen_h-115:686;if(initial_h>860)initial_h=860;
    RECT r={0,0,960,initial_h};W(AdjustWindowRectEx)(&r,WS_OVERLAPPED_RESIZE,0,WS_EX_TOPMOST);
    int panel_x=(W(GetSystemMetrics)(0)-(r.right-r.left))/2;if(panel_x<0)panel_x=0;
    settings=W(CreateWindowExA)(WS_EX_TOPMOST,a.lpszClassName,"MabiPro Cooking Ruler v" APP_VERSION,WS_OVERLAPPED_RESIZE|WS_CLIPCHILDREN,panel_x,24,r.right-r.left,r.bottom-r.top,0,0,instance,0);
    ruler=W(CreateWindowExA)(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,b.lpszClassName,"MabiPro Ruler",WS_POPUP,100,390,bar_width+2*PAD,HEIGHT,0,0,instance,0);
    if(!settings||!ruler||!W(SetLayeredWindowAttributes)(ruler,KEY,255,1)){W(MessageBoxA)(0,"Could not create transparent ruler.","MabiPro Cooking Ruler",16);W(ExitProcess)(1);}
    update_button=control("BUTTON","Check for updates",WS_TABSTOP|BS_OWNERDRAW,0,767,13,165,29,ID_CHECK_UPDATE);
    theme_button=control("BUTTON",dark?"Light mode":"Dark mode",WS_TABSTOP|BS_OWNERDRAW,0,643,13,112,29,ID_THEME);
    active_label=label("Manual percentages",28,98,904,22);
    active_effect_button=control("BUTTON","Active food effects",WS_TABSTOP|BS_OWNERDRAW,0,767,71,165,26,ID_ACTIVE_EFFECTS);
    W(EnableWindow)(active_effect_button,0);
    for(int i=0;i<3;i++){char buf[30],*p=copy(buf,"Ingredient ");p=number(p,i+1);copy(p," (%)");ingredient_labels[i]=label(buf,28+i*210,123,200,20);}
    const char *initial[3]={"40","30","30"};
    for(int i=0;i<3;i++){ed[i]=control("EDIT",initial[i],WS_TABSTOP|0x80,0x200,28+i*210,144,198,26,ID_A+i);W(SendMessageA)(ed[i],EM_SETLIMITTEXT,8,0);}
    label("Bar width (px)",658,123,126,20);
    width_edit=control("EDIT","230",WS_TABSTOP|0x80,0x200,658,144,126,26,ID_WIDTH);W(SendMessageA)(width_edit,EM_SETLIMITTEXT,4,0);
    button("Manual",798,144,134,26,ID_MANUAL);
    status=label("",28,178,340,22);
    check=control("BUTTON","Lock (click-through)",WS_TABSTOP|BS_AUTOCHECKBOX,0,380,178,200,22,ID_LOCK);
    hide=control("BUTTON","Show measurement bar",WS_TABSTOP|BS_AUTOCHECKBOX,0,658,178,274,22,ID_HIDE);
    W(SendMessageA)(hide,BM_SETCHECK,1,0);
    label("Move 1 px:",28,212,80,20);button("<",109,205,34,28,ID_LEFT);button(">",148,205,34,28,ID_RIGHT);button("Up",187,205,42,28,ID_UP);button("Down",234,205,55,28,ID_DOWN);
    button("Recenter",301,205,104,28,ID_RESET);
    label("White = cumulative stop   |   Gold = amount",550,212,382,20);
    label("Search dish / ingredient / stat",28,291,267,20);label("Method",308,291,145,20);label("Cooking rank",465,291,125,20);label("Evidence",603,291,329,20);
    label("Food effect",568,266,92,20);
    effect_combo=combo(ID_EFFECT_FILTER,663,261,269,"All effects",&effect_filter_names[0][0],EFFECT_FILTER_COUNT,sizeof effect_filter_names[0],0);
    search_edit=control("EDIT","",WS_TABSTOP|0x80,0x200,28,313,267,27,ID_SEARCH);W(SendMessageA)(search_edit,EM_SETLIMITTEXT,96,0);
    method_combo=combo(ID_METHOD,308,313,145,"All methods",&method_names[0][0],METHOD_COUNT,sizeof method_names[0],0);
    rank_combo=combo(ID_RANK,465,313,125,"All ranks",&rank_names[0][0],RANK_COUNT,sizeof rank_names[0],0);
    evidence_combo=combo(ID_EVIDENCE,603,313,329,"All records",&status_names[0][0],STATUS_COUNT,sizeof status_names[0],0);
    exact_check=control("BUTTON","Exact rank only",WS_TABSTOP|BS_AUTOCHECKBOX,0,28,346,180,22,ID_EXACT_RANK);
    button("Apply filters",216,344,120,26,ID_APPLY_FILTERS);
    button("Clear filters",344,344,120,26,ID_CLEAR_FILTERS);
    recipe_count=label("",28,382,347,22);
    recipe_list=control("LISTBOX","",WS_TABSTOP|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,0x200,28,407,347,249,ID_RECIPES);
    evidence_flag=label("",390,382,542,22);
    variant_combo=control("COMBOBOX","",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST,0,390,407,542,260,ID_VARIANT);
    tab_recipe=control("BUTTON","Recipe",WS_TABSTOP|BS_OWNERDRAW,0,390,438,174,26,ID_RECIPE_TAB);
    tab_effect=control("BUTTON","Effects",WS_TABSTOP|BS_OWNERDRAW,0,574,438,174,26,ID_EFFECT_TAB);
    tab_source=control("BUTTON","Sources",WS_TABSTOP|BS_OWNERDRAW,0,758,438,174,26,ID_SOURCE_TAB);
    detail=control("EDIT","",WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,0x200,390,468,542,151,0);
    W(SendMessageA)(detail,WM_SETFONT,(WPARAM)mono_font,1);
    if(W(LoadLibraryExA)("msftedit.dll",0,0x800)){
        effect_view=W(CreateWindowExW)(0x200,L"RICHEDIT50W",L"",WS_CHILD|WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,390,468,542,151,settings,0,instance,0);
        if(effect_view){
            /* Fixed-pixel app layout: keep text and tables within the viewport at high DPI. */
            HDC dc=W(GetDC)(settings);
            if(dc){
                int dpi=W(GetDeviceCaps)(dc,88);W(ReleaseDC)(settings,dc);
                if(dpi>0){int a=96,b=dpi,x=a,y=b;while(y){int q=x%y;x=y;y=q;}a/=x;b/=x;if(a<=64&&b<=64)W(SendMessageA)(effect_view,EM_SETZOOM,a,b);}
            }
        }
    }
    load_button=control("BUTTON","Load selected recipe",WS_TABSTOP|BS_OWNERDRAW,0,390,626,542,30,ID_LOAD);
    ready=1;resize_cookbook(initial_h);update();refresh_recipes(1);W(SetTimer)(settings,FILTER_TIMER,150,0);W(ShowWindow)(settings,5);recenter();W(ShowWindow)(ruler,4);W(UpdateWindow)(settings);W(UpdateWindow)(ruler);
    if(!skip_startup_check)check_updates(0);
    MSG msg;int result;while((result=W(GetMessageA)(&msg,0,0,0))>0){W(TranslateMessage)(&msg);W(DispatchMessageA)(&msg);}
    if(ru_font!=font)W(DeleteObject)(ru_font);
    if(mono_font!=ui_font)W(DeleteObject)(mono_font);
    if(ui_title!=ui_bold)W(DeleteObject)(ui_title);
    if(ui_bold!=ui_font)W(DeleteObject)(ui_bold);
    if(ui_font!=font)W(DeleteObject)(ui_font);
    W(DeleteObject)(ui_card);W(DeleteObject)(ui_field);
    W(ExitProcess)(result<0?1:0);
}
