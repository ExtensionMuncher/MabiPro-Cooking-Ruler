#ifndef UPDATE_WIN_H
#define UPDATE_WIN_H
#include "win.h"
typedef uint16_t WCHAR;
typedef HANDLE HINTERNET;
typedef struct {DWORD cb;WCHAR *reserved,*desktop,*title;DWORD x,y,xSize,ySize,xChars,yChars,fill,flags;uint16_t show,reserved2;unsigned char *reservedPtr;HANDLE stdin_,stdout_,stderr_;} Startup;
typedef struct {HANDLE process,thread;DWORD processId,threadId;} ProcessInfo;
API(HINTERNET,WinHttpOpen,(const WCHAR*,DWORD,const WCHAR*,const WCHAR*,DWORD));
API(BOOL,WinHttpSetTimeouts,(HINTERNET,int,int,int,int));
API(HINTERNET,WinHttpConnect,(HINTERNET,const WCHAR*,uint16_t,DWORD));
API(HINTERNET,WinHttpOpenRequest,(HINTERNET,const WCHAR*,const WCHAR*,const WCHAR*,const WCHAR*,const WCHAR*const*,DWORD));
API(BOOL,WinHttpSetOption,(HINTERNET,DWORD,void*,DWORD));
API(BOOL,WinHttpSendRequest,(HINTERNET,const WCHAR*,DWORD,void*,DWORD,DWORD,uintptr_t));
API(BOOL,WinHttpReceiveResponse,(HINTERNET,void*));
API(BOOL,WinHttpQueryHeaders,(HINTERNET,DWORD,const WCHAR*,void*,DWORD*,DWORD*));
API(BOOL,WinHttpReadData,(HINTERNET,void*,DWORD,DWORD*));
API(BOOL,WinHttpCloseHandle,(HINTERNET));
API(HANDLE,CreateThread,(void*,uintptr_t,DWORD(*)(void*),void*,DWORD,DWORD*));
API(BOOL,CloseHandle,(HANDLE));
API(BOOL,PostMessageA,(HWND,UINT,WPARAM,LPARAM));
API(DWORD,GetModuleFileNameW,(HINSTANCE,WCHAR*,DWORD));
API(WCHAR*,GetCommandLineW,(void));
API(WCHAR**,CommandLineToArgvW,(const WCHAR*,int*));
API(HANDLE,LocalFree,(HANDLE));
API(DWORD,GetCurrentProcessId,(void));
API(DWORD,GetLastError,(void));
API(HANDLE,CreateFileW,(const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE));
API(BOOL,ReadFile,(HANDLE,void*,DWORD,DWORD*,void*));
API(BOOL,WriteFile,(HANDLE,const void*,DWORD,DWORD*,void*));
API(BOOL,FlushFileBuffers,(HANDLE));
API(BOOL,DeleteFileW,(const WCHAR*));
API(BOOL,CopyFileW,(const WCHAR*,const WCHAR*,BOOL));
API(BOOL,CreateProcessW,(const WCHAR*,WCHAR*,void*,void*,BOOL,DWORD,void*,const WCHAR*,Startup*,ProcessInfo*));
API(HANDLE,OpenProcess,(DWORD,BOOL,DWORD));
API(DWORD,WaitForSingleObject,(HANDLE,DWORD));
API(BOOL,ReplaceFileW,(const WCHAR*,const WCHAR*,const WCHAR*,DWORD,void*,void*));
API(BOOL,MoveFileExW,(const WCHAR*,const WCHAR*,DWORD));
API(DWORD,GetFileAttributesW,(const WCHAR*));
#define INVALID_HANDLE ((HANDLE)(intptr_t)-1)
#define WM_UPDATE_DONE 0x8001
#define ID_CHECK_UPDATE 211
#endif
