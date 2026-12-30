#ifndef WIN_H
#define WIN_H
#include <stdint.h>
typedef void *HANDLE; typedef HANDLE HWND,HDC,HINSTANCE,HFONT,HBRUSH,HPEN,HGDIOBJ,HICON,HCURSOR,HMENU;
typedef uint32_t UINT,DWORD,COLORREF; typedef int32_t BOOL,LONG; typedef uint64_t WPARAM; typedef int64_t LPARAM,LRESULT,LONG_PTR;
typedef struct {LONG x,y;} POINT;
typedef struct {LONG left,top,right,bottom;} RECT;
typedef struct {HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;DWORD lPrivate;} MSG;
typedef struct {HDC hdc;BOOL fErase;RECT rcPaint;BOOL fRestore,fIncUpdate;unsigned char rgbReserved[32];} PAINTSTRUCT;
typedef LRESULT (*WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct {UINT style;WNDPROC lpfnWndProc;int cbClsExtra,cbWndExtra;HINSTANCE hInstance;HICON hIcon;HCURSOR hCursor;HBRUSH hbrBackground;const char *lpszMenuName,*lpszClassName;} WNDCLASSA;
#define API(ret,n,args) extern ret (*__imp_##n) args __attribute__((visibility("hidden")))
API(HINSTANCE,GetModuleHandleA,(const char*));
API(LONG,RegGetValueA,(HANDLE,const char*,const char*,DWORD,DWORD*,void*,DWORD*));
API(LONG,RegCreateKeyExA,(HANDLE,const char*,DWORD,char*,DWORD,DWORD,void*,HANDLE*,DWORD*));
API(LONG,RegSetValueExA,(HANDLE,const char*,DWORD,DWORD,const unsigned char*,DWORD));
API(LONG,RegCloseKey,(HANDLE));

API(HINSTANCE,LoadLibraryExA,(const char*,HANDLE,DWORD));
API(HWND,CreateWindowExW,(DWORD,const uint16_t*,const uint16_t*,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*));
API(HDC,GetDC,(HWND));
API(int,ReleaseDC,(HWND,HDC));
API(int,GetDeviceCaps,(HDC,int));
API(void,ExitProcess,(UINT));
API(BOOL,SetProcessDPIAware,(void));
API(uint16_t,RegisterClassA,(const WNDCLASSA*));
API(HWND,CreateWindowExA,(DWORD,const char*,const char*,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*));
API(LRESULT,DefWindowProcA,(HWND,UINT,WPARAM,LPARAM));
API(BOOL,ShowWindow,(HWND,int));
API(BOOL,UpdateWindow,(HWND));
API(BOOL,DestroyWindow,(HWND));
API(void,PostQuitMessage,(int));
API(BOOL,GetMessageA,(MSG*,HWND,UINT,UINT));
API(BOOL,TranslateMessage,(const MSG*));
API(LRESULT,DispatchMessageA,(const MSG*));
API(LRESULT,SendMessageA,(HWND,UINT,WPARAM,LPARAM));
API(BOOL,SetWindowTextA,(HWND,const char*));
API(int,GetWindowTextA,(HWND,char*,int));
API(BOOL,SetWindowPos,(HWND,HWND,int,int,int,int,UINT));
API(BOOL,GetWindowRect,(HWND,RECT*));
API(BOOL,GetClientRect,(HWND,RECT*));
API(BOOL,AdjustWindowRectEx,(RECT*,DWORD,BOOL,DWORD));
API(BOOL,GetCursorPos,(POINT*));
API(HWND,SetCapture,(HWND));
API(BOOL,ReleaseCapture,(void));
API(LONG_PTR,GetWindowLongPtrA,(HWND,int));
API(LONG_PTR,SetWindowLongPtrA,(HWND,int,LONG_PTR));
API(BOOL,SetLayeredWindowAttributes,(HWND,COLORREF,unsigned char,DWORD));
API(BOOL,InvalidateRect,(HWND,const RECT*,BOOL));
API(HDC,BeginPaint,(HWND,PAINTSTRUCT*));
API(BOOL,EndPaint,(HWND,const PAINTSTRUCT*));
API(int,FillRect,(HDC,const RECT*,HBRUSH));
API(int,DrawTextA,(HDC,const char*,int,RECT*,UINT));
API(HCURSOR,LoadCursorA,(HINSTANCE,const char*));
API(int,MessageBoxA,(HWND,const char*,const char*,UINT));
API(int,GetSystemMetrics,(int));
API(BOOL,EnableWindow,(HWND,BOOL));
API(BOOL,SetFocus,(HWND)); /* unused: intentionally not imported */
API(HBRUSH,CreateSolidBrush,(COLORREF));
API(HGDIOBJ,GetStockObject,(int));
API(HGDIOBJ,SelectObject,(HDC,HGDIOBJ));
API(BOOL,DeleteObject,(HGDIOBJ));
API(COLORREF,SetTextColor,(HDC,COLORREF));
API(int,SetBkMode,(HDC,int));
API(HFONT,CreateFontA,(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,const char*));
API(BOOL,GetTextExtentPoint32A,(HDC,const char*,int,POINT*));
typedef struct {UINT CtlType,CtlID,itemID,itemAction,itemState;HWND hwndItem;HDC hDC;RECT rcItem;uintptr_t itemData;} DRAWITEMSTRUCT;
API(COLORREF,SetBkColor,(HDC,COLORREF));
#define WS_CLIPCHILDREN 0x02000000u
#define BS_OWNERDRAW 0x0000000bu
#define BM_SETCHECK 241
#define WM_DRAWITEM 43
#define WM_CTLCOLOREDIT 0x0133
#define WM_CTLCOLORLISTBOX 0x0134
#define WM_CTLCOLORBTN 0x0135
#define WM_CTLCOLORSTATIC 0x0138
#define W(n) __imp_##n
#define RGB(r,g,b) ((COLORREF)((r)|((g)<<8)|((b)<<16)))
#define WS_POPUP 0x80000000u
#define WS_VISIBLE 0x10000000u
#define WS_CHILD 0x40000000u
#define WS_VSCROLL 0x00200000u
#define WS_HSCROLL 0x00100000u
#define CBS_DROPDOWNLIST 3
#define CB_ADDSTRING 0x143
#define CB_RESETCONTENT 0x14b
#define EM_SETSEL 0xb1
#define EM_SCROLLCARET 0xb7
#define EM_SETREADONLY 0xcf
#define EM_SETBKGNDCOLOR (0x400+67)
#define EM_STREAMIN (0x400+73)
#define EM_SETZOOM (0x400+225)
#define SF_RTF 2
/* Richedit.h uses 4-byte structure packing, including on x64. */
typedef struct __attribute__((packed,aligned(4))) {uintptr_t cookie;DWORD error;DWORD (*callback)(uintptr_t,unsigned char*,LONG,LONG*);} EDITSTREAM;
API(BOOL,RedrawWindow,(HWND,const RECT*,HANDLE,UINT));
#define CB_GETCURSEL 0x147
#define CB_SETCURSEL 0x14e
#define CBN_SELCHANGE 1
#define CBN_CLOSEUP 8
#define CBN_SELENDOK 9
#define CB_GETITEMDATA 0x150
#define CB_SETITEMDATA 0x151
#define LB_GETITEMDATA 0x199
#define LB_SETITEMDATA 0x19a
#define LB_DELETESTRING 0x182
#define WM_TIMER 0x113
#define WM_SETREDRAW 11
API(uintptr_t,SetTimer,(HWND,uintptr_t,UINT,void*));
API(BOOL,KillTimer,(HWND,uintptr_t));
#define LB_ADDSTRING 0x180
#define LB_RESETCONTENT 0x184
#define LB_SETCURSEL 0x186
#define LB_GETCURSEL 0x188
#define LB_SETHORIZONTALEXTENT 0x194
#define LBS_NOTIFY 1
#define LBS_NOINTEGRALHEIGHT 0x100
#define LBN_SELCHANGE 1
#define ES_MULTILINE 4
#define ES_AUTOVSCROLL 0x40
#define ES_READONLY 0x800
#define WS_TABSTOP 0x00010000u
#define WS_OVERLAPPED_SIMPLE 0x00ca0000u
#define WS_OVERLAPPED_RESIZE 0x00ce0000u
#define WM_SIZE 5
#define WM_GETMINMAXINFO 36
typedef struct {POINT ptReserved,ptMaxSize,ptMaxPosition,ptMinTrackSize,ptMaxTrackSize;} MINMAXINFO;
#define WS_EX_TOPMOST 8u
#define WS_EX_TOOLWINDOW 0x80u
#define WS_EX_LAYERED 0x80000u
#define WS_EX_TRANSPARENT 0x20u
#define WS_EX_NOACTIVATE 0x08000000u
#define SWP_NOSIZE 1
#define SWP_NOMOVE 2
#define SWP_NOACTIVATE 16
#define SWP_FRAMECHANGED 32
#define HWND_TOPMOST ((HWND)(intptr_t)-1)
#define WM_DESTROY 2
#define WM_PAINT 15
#define WM_CLOSE 16
#define WM_ERASEBKGND 20
#define WM_MOUSEACTIVATE 33
#define WM_COMMAND 273
#define WM_LBUTTONDOWN 513
#define WM_LBUTTONUP 514
#define WM_MOUSEMOVE 512
#define WM_CAPTURECHANGED 533
#define WM_SETFONT 48
#define EM_SETLIMITTEXT 197
#define BM_GETCHECK 240
#define EN_CHANGE 0x300
#define BS_AUTOCHECKBOX 3
#define DT_CENTER 1
#define DT_VCENTER 4
#define DT_SINGLELINE 32
#define DT_NOPREFIX 2048
#endif
