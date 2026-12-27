#ifndef UPDATE_RUNTIME_H
#define UPDATE_RUNTIME_H
#include "update_win.h"
#include "update_model.h"
#define WPATH 1024
#define URLMAX 4096
static unsigned char update_bytes[UPDATE_LIMIT+1], update_meta[512*1024+1];
static ReleaseAsset offered;
static int update_busy,update_manual,skip_startup_check;
static HWND update_button;
static WCHAR target_file[WPATH], helper_file[WPATH], staged_file[WPATH], backup_file[WPATH];
static DWORD update_pid;
static int wlen_u(const WCHAR*s){int n=0;while(s[n])n++;return n;}
static WCHAR *wcat_u(WCHAR*d,const WCHAR*s){while(*s)*d++=*s++;*d=0;return d;}
static WCHAR *wasc(WCHAR*d,const char*s){while(*s)*d++=(unsigned char)*s++;*d=0;return d;}
static WCHAR *wnum(WCHAR*d,DWORD n){WCHAR rev[12];int k=0;do{rev[k++]=(WCHAR)('0'+n%10);n/=10;}while(n);while(k)*d++=rev[--k];*d=0;return d;}
static int weq(const WCHAR*a,const WCHAR*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int ascii_from_w(char*d,int cap,const WCHAR*s){int n=0;while(*s){if(*s>127||n>=cap-1)return 0;d[n++]=(char)*s++;}d[n]=0;return 1;}
static int wnumber(const WCHAR*s,DWORD*out){DWORD n=0;if(*s<'0'||*s>'9')return 0;while(*s){if(*s<'0'||*s>'9'||n>429496729u||(n==429496729u&&*s>'5'))return 0;n=n*10+(*s++-'0');}*out=n;return n!=0;}
static int module_path(WCHAR*s){DWORD n=W(GetModuleFileNameW)(0,s,WPATH);return n>0&&n<WPATH;}
static int make_paths(const WCHAR*target,DWORD pid){
    int n=wlen_u(target);if(n<5||n>200||!pid||target[n-4]!='.'||
       (target[n-3]!='e'&&target[n-3]!='E')||(target[n-2]!='x'&&target[n-2]!='X')||(target[n-1]!='e'&&target[n-1]!='E'))return 0;
    if(!((target[1]==':'&&target[2]=='\\')||(target[0]=='\\'&&target[1]=='\\')))return 0;
    for(int i=0;i<n;i++)if(target[i]=='"')return 0;
    WCHAR*p=wnum(wcat_u(wcat_u(helper_file,target),L".update-helper-"),pid);wcat_u(p,L".exe");
    p=wnum(wcat_u(wcat_u(staged_file,target),L".update-new-"),pid);wcat_u(p,L".exe");
    wnum(wcat_u(wcat_u(backup_file,target),L".previous-"),pid);
    return 1;
}
static int allowed_host(const char*h){return streq(h,"api.github.com")||streq(h,"github.com")||streq(h,"release-assets.githubusercontent.com")||streq(h,"objects.githubusercontent.com")||streq(h,"github-releases.githubusercontent.com");}
static int split_https(const char*u,WCHAR host[128],WCHAR path[URLMAX]){
    const char*prefix="https://";for(int i=0;i<8;i++)if(u[i]!=prefix[i])return 0;
    u+=8;char h[128];int n=0;
    while(*u&&*u!='/'){if(n>=127||(*u!='.'&&*u!='-'&& !(*u>='a'&&*u<='z')&&!digit_u(*u)))return 0;h[n++]=*u++;}
    h[n]=0;if(!allowed_host(h)||*u!='/')return 0;wasc(host,h);
    n=0;while(*u){unsigned char c=(unsigned char)*u++;if(c<33||c>126||c=='\\'||c=='#'||n>=URLMAX-1)return 0;path[n++]=c;}path[n]=0;return 1;
}
/* HTTPS only, no cookies/credentials, bounded response and timeouts. Redirects
   are explicitly checked against the GitHub asset CDN allowlist. */
static int http_fetch(const char*initial,unsigned char*out,DWORD cap,DWORD*got,int redirect){
    static WCHAR host[128],path[URLMAX],location[URLMAX];static char url[URLMAX];
    int n=0;while(initial[n]){if(n>=URLMAX-1)return 0;url[n]=initial[n];n++;}url[n]=0;
    HINTERNET sess=W(WinHttpOpen)(L"MabiProCooking",1,0,0,0);
    if(!sess)return 0;
    if(!W(WinHttpSetTimeouts)(sess,5000,5000,10000,12000)){W(WinHttpCloseHandle)(sess);return 0;}
    int ok=0;
    for(int hop=0;hop<5;hop++){
        if(!split_https(url,host,path))break;
        HINTERNET conn=W(WinHttpConnect)(sess,host,443,0);if(!conn)break;
        HINTERNET req=W(WinHttpOpenRequest)(conn,L"GET",path,0,0,0,0x00800000);
        if(!req){W(WinHttpCloseHandle)(conn);break;}
        DWORD policy=0,disable=1u|2u|4u; /* disable cookies, redirects, automatic authentication */
        DWORD status=0,len=sizeof status;
        int sent=W(WinHttpSetOption)(req,88,&policy,4)&&W(WinHttpSetOption)(req,63,&disable,4)&&
            W(WinHttpSendRequest)(req,redirect?L"Accept: application/octet-stream\r\n":L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n",(DWORD)-1,0,0,0,0)&&
            W(WinHttpReceiveResponse)(req,0)&&W(WinHttpQueryHeaders)(req,0x20000000u|19u,0,&status,&len,0);
        if(sent&&status==200){
            DWORD total=0,part=0;for(;;){if(total>=cap){break;}if(!W(WinHttpReadData)(req,out+total,cap-total,&part))break;if(part==0){*got=total;ok=1;break;}if(part>cap-total)break;total+=part;}
            W(WinHttpCloseHandle)(req);W(WinHttpCloseHandle)(conn);break;
        }
        len=sizeof location;
        int follow=sent&&redirect&&(status==301||status==302||status==303||status==307||status==308)&&W(WinHttpQueryHeaders)(req,33,0,location,&len,0)&&ascii_from_w(url,sizeof url,location);
        W(WinHttpCloseHandle)(req);W(WinHttpCloseHandle)(conn);if(!follow)break;
    }
    W(WinHttpCloseHandle)(sess);return ok;
}
static int write_stage(const WCHAR*name,const unsigned char*b,DWORD n){
    HANDLE f=W(CreateFileW)(name,0x40000000u,0,0,1,0x80,0);if(f==INVALID_HANDLE)return 0;
    DWORD done=0;int ok=W(WriteFile)(f,b,n,&done,0)&&done==n&&W(FlushFileBuffers)(f);
    W(CloseHandle)(f);if(!ok)W(DeleteFileW)(name);return ok;
}
static int read_stage(const WCHAR*name,ReleaseAsset*r){
    HANDLE f=W(CreateFileW)(name,0x80000000u,1,0,3,0x80,0);if(f==INVALID_HANDLE)return 0;
    DWORD total=0,n=0;int ok=0;
    while(total<UPDATE_LIMIT+1){if(!W(ReadFile)(f,update_bytes+total,UPDATE_LIMIT+1-total,&n,0))break;if(!n){ok=verified_asset(update_bytes,total,r);break;}if(n>UPDATE_LIMIT+1-total)break;total+=n;}
    W(CloseHandle)(f);return ok;
}
static int launch_exe(const WCHAR*exe,WCHAR*cmd){
    Startup si={0};ProcessInfo pi={0};si.cb=sizeof si;
    if(!W(CreateProcessW)(exe,cmd,0,0,0,0,0,0,&si,&pi))return 0;
    W(CloseHandle)(pi.thread);W(CloseHandle)(pi.process);return 1;
}
static int launch_helper(void){
    if(!W(CopyFileW)(target_file,helper_file,1))return 0;
    static WCHAR cmd[WPATH*3];WCHAR*p=wcat_u(cmd,L"\"");p=wcat_u(p,helper_file);p=wcat_u(p,L"\" --apply-update \"");p=wcat_u(p,target_file);p=wcat_u(p,L"\" ");p=wnum(p,update_pid);p=wcat_u(p,L" ");p=wasc(p,offered.digest);p=wcat_u(p,L" ");p=wnum(p,offered.size);p=wcat_u(p,L" ");wasc(p,offered.tag);
    if(!launch_exe(helper_file,cmd)){W(DeleteFileW)(helper_file);return 0;}
    return 1;
}
static int wait_parent(DWORD pid,DWORD ms){
    HANDLE parent=W(OpenProcess)(0x00100000,0,pid);
    if(!parent)return W(GetLastError)()==87; /* process already exited */
    DWORD w=W(WaitForSingleObject)(parent,ms);W(CloseHandle)(parent);return w==0;
}
static int restart_target(DWORD oldpid){
    static WCHAR cmd[WPATH*2];WCHAR*p=wcat_u(cmd,L"\"");p=wcat_u(p,target_file);p=wcat_u(p,L"\" --updated ");p=wnum(p,oldpid);p=wcat_u(p,L" ");wnum(p,W(GetCurrentProcessId)());
    return launch_exe(target_file,cmd);
}
/* Helper process is a copy of the old trusted program, not the network asset.
   It waits for the old process, rechecks the staged file and preserves a backup. */
static int apply_update(const WCHAR*target,DWORD pid,const char*digest,DWORD size,const char*tag){
    static WCHAR self[WPATH];ReleaseAsset r={0};uint32_t ver[3];if(!version_u(tag,ver)||!version_newer(tag,APP_VERSION)||!digest_valid(digest)||!size||size>UPDATE_LIMIT||!make_paths(target,pid)||!module_path(self)||!weq(self,helper_file))return 0;
    wcat_u(target_file,target);strcat_u(r.digest,digest);strcat_u(r.tag,tag);r.size=size;
    if(!wait_parent(pid,30000)||!read_stage(staged_file,&r)||W(GetFileAttributesW)(backup_file)!=0xffffffffu||W(GetFileAttributesW)(target_file)==0xffffffffu)return 0;
    if(!W(ReplaceFileW)(target_file,staged_file,backup_file,0,0,0)){
        if(W(GetFileAttributesW)(target_file)==0xffffffffu&&W(GetFileAttributesW)(backup_file)!=0xffffffffu)W(MoveFileExW)(backup_file,target_file,8);
        return 0;
    }
    if(restart_target(pid))return 1;
    /* Only roll back if the new process could not even be started. Otherwise
       retain the previous executable for manual recovery. */
    if(W(MoveFileExW)(backup_file,target_file,1|8))restart_target(pid);
    return 0;
}
static void updater_entry(void){
    int argc=0;WCHAR**argv=W(CommandLineToArgvW)(W(GetCommandLineW)(),&argc);
    if(!argv)return;
    if(argc>=2&&weq(argv[1],L"--apply-update")){
        DWORD pid=0,size=0;char digest[65],tag[32];int ok=argc==7&&wnumber(argv[3],&pid)&&ascii_from_w(digest,sizeof digest,argv[4])&&wnumber(argv[5],&size)&&ascii_from_w(tag,sizeof tag,argv[6])&&apply_update(argv[2],pid,digest,size,tag);
        W(LocalFree)(argv);if(!ok)W(MessageBoxA)(0,"The update could not be completed. Your previous executable or its .previous backup remains next to the application. Restart manually if needed.","MabiPro Cooking update",0x10);W(ExitProcess)(ok?0:1);
    }else if(argc==4&&weq(argv[1],L"--updated")){
        DWORD oldpid=0,helperpid=0;static WCHAR self[WPATH];
        if(wnumber(argv[2],&oldpid)&&wnumber(argv[3],&helperpid)&&module_path(self)&&make_paths(self,oldpid)&&wait_parent(helperpid,5000))W(DeleteFileW)(helper_file);
        skip_startup_check=1;
    }
    W(LocalFree)(argv);
}
static DWORD updater_worker(void*mode){
    DWORD n=0;int result=-1;
    if(!mode){
        if(http_fetch("https://api.github.com/repos/" REPO "/releases/latest",update_meta,sizeof update_meta,&n,0))result=parse_release((const char*)update_meta,n,APP_VERSION,&offered);
    }else{
        if(http_fetch(offered.url,update_bytes,UPDATE_LIMIT+1,&n,1)&&verified_asset(update_bytes,n,&offered)&&module_path(target_file)){
            update_pid=W(GetCurrentProcessId)();if(make_paths(target_file,update_pid)&&write_stage(staged_file,update_bytes,n))result=2;
        }
    }
    W(PostMessageA)(settings,WM_UPDATE_DONE,(WPARAM)(intptr_t)result,(LPARAM)(intptr_t)mode);return 0;
}
static int start_update_worker(int download){
    update_busy=download?2:1;W(EnableWindow)(update_button,0);W(SetWindowTextA)(update_button,download?"Downloading...":"Checking...");
    HANDLE t=W(CreateThread)(0,0,updater_worker,(void*)(intptr_t)download,0,0);
    if(t){W(CloseHandle)(t);return 1;}
    update_busy=0;W(EnableWindow)(update_button,1);W(SetWindowTextA)(update_button,"Check for updates");return 0;
}
static void check_updates(int manual){
    if(update_busy)return;
    update_manual=manual;
    if(!start_update_worker(0)&&manual)W(MessageBoxA)(settings,"Unable to start the update check.","MabiPro Cooking update",0x30);
}
static void update_done(int result,int download){
    update_busy=0;W(EnableWindow)(update_button,1);W(SetWindowTextA)(update_button,"Check for updates");
    if(download){
        if(result==2&&launch_helper()){W(ExitProcess)(0);return;}
        if(result==2)W(DeleteFileW)(staged_file);
        W(MessageBoxA)(settings,"The update could not be downloaded, verified, or started. Your current version has not been replaced.","MabiPro Cooking update",0x30);return;
    }
    if(result==1){
        char msg[256],*p=strcat_u(msg,"A new version of MabiPro Cooking is available (");p=strcat_u(p,offered.tag);strcat_u(p,").\r\n\r\nWould you like to update? The application will restart after installation.");
        if(W(MessageBoxA)(settings,msg,"MabiPro Cooking update",0x24)==6&&!start_update_worker(1))W(MessageBoxA)(settings,"Unable to start the download.","MabiPro Cooking update",0x30);
    }else if(update_manual)W(MessageBoxA)(settings,result==0?"You are running the latest version.":"No published update could be verified. Try again later.","MabiPro Cooking update",0x40);
}
#endif
