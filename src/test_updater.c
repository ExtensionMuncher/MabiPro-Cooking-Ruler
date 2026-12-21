/* Offline update model and Win32 transaction simulation.
 * Does NOT run Windows or access GitHub. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "update_win.h"
static HWND settings=(HWND)1;
#include "update_runtime.h"
#define DEF(name,fn) __typeof__(W(name)) W(name)=fn
static unsigned char *fixture;static DWORD fixture_size;
static WCHAR current[WPATH];
static int stage_present,backup_present,target_present,replace_ok,launch_fails,launch_count,move_count,wait_ok,corrupt_stage,copy_ok=1;
static DWORD file_offset;
static int status_code=200,request_count,redirect_first,redirect_bad,read_fail;
static const unsigned char*http_body;static DWORD http_length,http_offset;
static DWORD mock_module(HINSTANCE h,WCHAR*p,DWORD n){(void)h;assert((DWORD)wlen_u(current)<n);wcat_u(p,current);return wlen_u(current);}
static HANDLE mock_open(DWORD access,BOOL inherit,DWORD pid){assert(access==0x100000&&!inherit&&pid==99);return (HANDLE)1;}
static DWORD mock_wait(HANDLE h,DWORD ms){assert(h==(HANDLE)1&&ms==30000);return wait_ok?0:258;}
static BOOL mock_close(HANDLE h){assert(h!=INVALID_HANDLE);return 1;}
static DWORD mock_error(void){return 87;}
static HANDLE mock_file(const WCHAR*p,DWORD access,DWORD share,void*sa,DWORD create,DWORD attrs,HANDLE tmpl){
    (void)share;(void)sa;(void)attrs;(void)tmpl;assert(weq(p,staged_file));
    if(access==0x80000000u){assert(create==3);if(!stage_present)return INVALID_HANDLE;file_offset=0;return (HANDLE)2;}
    assert(access==0x40000000u&&create==1);if(stage_present)return INVALID_HANDLE;stage_present=1;return (HANDLE)2;
}
static BOOL mock_read(HANDLE f,void*b,DWORD cap,DWORD*n,void*o){(void)o;assert(f==(HANDLE)2);DWORD rem=fixture_size-file_offset;if(rem>cap)rem=cap;if(rem>8192)rem=8192;memcpy(b,fixture+file_offset,rem);if(corrupt_stage&&file_offset==0&&rem)((unsigned char*)b)[0]^=1;file_offset+=rem;*n=rem;return 1;}
static BOOL mock_write(HANDLE f,const void*b,DWORD n,DWORD*done,void*o){(void)o;assert(f==(HANDLE)2&&n==fixture_size&&!memcmp(b,fixture,n));*done=n;return 1;}
static BOOL mock_flush(HANDLE f){assert(f==(HANDLE)2);return 1;}
static BOOL mock_delete(const WCHAR*p){if(weq(p,staged_file))stage_present=0;return 1;}
static DWORD mock_attributes(const WCHAR*p){return (weq(p,target_file)?target_present:weq(p,backup_file)?backup_present:0)?0x80:0xffffffffu;}
static BOOL mock_replace(const WCHAR*t,const WCHAR*s,const WCHAR*b,DWORD f,void*a,void*c){(void)a;(void)c;assert(!f&&weq(t,target_file)&&weq(s,staged_file)&&weq(b,backup_file));if(!replace_ok)return 0;assert(stage_present&&target_present&&!backup_present);backup_present=1;stage_present=0;return 1;}
static BOOL mock_move(const WCHAR*a,const WCHAR*b,DWORD flags){assert(weq(a,backup_file)&&weq(b,target_file)&&(flags&8));move_count++;backup_present=0;target_present=1;return 1;}
static BOOL mock_copy(const WCHAR*a,const WCHAR*b,BOOL fail){assert(weq(a,target_file)&&weq(b,helper_file)&&fail);return copy_ok;}
static BOOL mock_launch(const WCHAR*exe,WCHAR*cmd,void*a,void*b,BOOL c,DWORD d,void*e,const WCHAR*f,Startup*s,ProcessInfo*p){
    (void)a;(void)b;(void)d;(void)e;(void)f;assert(!c&&s->cb==104&&cmd[0]=='"'&&(weq(exe,target_file)||weq(exe,helper_file)));launch_count++;if(launch_fails){launch_fails--;return 0;}p->thread=(HANDLE)3;p->process=(HANDLE)4;return 1;
}
static DWORD mock_pid(void){return 100;}
static HINTERNET mock_httpopen(const WCHAR*a,DWORD b,const WCHAR*c,const WCHAR*d,DWORD e){(void)a;(void)c;(void)d;assert(b==1&&!e);request_count=0;return (HANDLE)1;}
static BOOL mock_timeout(HINTERNET h,int a,int b,int c,int d){assert(h&&a&&b&&c&&d);return 1;}
static HINTERNET mock_connect(HINTERNET h,const WCHAR*host,uint16_t port,DWORD x){assert(h&&port==443&&!x);assert(weq(host,L"api.github.com")||weq(host,L"github.com")||weq(host,L"release-assets.githubusercontent.com"));return (HANDLE)2;}
static HINTERNET mock_request(HINTERNET c,const WCHAR*v,const WCHAR*p,const WCHAR*a,const WCHAR*b,const WCHAR*const*d,DWORD flags){(void)a;(void)b;(void)d;assert(c&&weq(v,L"GET")&&p[0]=='/'&&flags==0x800000);request_count++;http_offset=0;return (HANDLE)3;}
static BOOL mock_option(HINTERNET r,DWORD opt,void*x,DWORD n){assert(r&&n==4);assert((opt==88&&*(DWORD*)x==0)||(opt==63&&*(DWORD*)x==7));return 1;}
static BOOL mock_send(HINTERNET r,const WCHAR*h,DWORD n,void*d,DWORD l,DWORD t,uintptr_t c){(void)h;assert(r&&n==(DWORD)-1&&!d&&!l&&!t&&!c);return 1;}
static BOOL mock_receive(HINTERNET r,void*z){assert(r&&!z);return 1;}
static BOOL mock_headers(HINTERNET r,DWORD q,const WCHAR*k,void*out,DWORD*n,DWORD*i){(void)k;(void)i;assert(r);if(q==(0x20000000u|19u)){assert(*n==4);*(DWORD*)out=redirect_first&&request_count==1?302:status_code;return 1;}assert(q==33);wcat_u(out,redirect_bad?L"https://example.com/evil":L"https://release-assets.githubusercontent.com/download/asset");return 1;}
static BOOL mock_httpread(HINTERNET r,void*b,DWORD cap,DWORD*n){assert(r);if(read_fail)return 0;DWORD l=http_length-http_offset;if(l>cap)l=cap;if(l>4096)l=4096;memcpy(b,http_body+http_offset,l);http_offset+=l;*n=l;return 1;}
static BOOL mock_httpclose(HINTERNET r){assert(r);return 1;}
DEF(GetModuleFileNameW,mock_module);DEF(OpenProcess,mock_open);DEF(WaitForSingleObject,mock_wait);DEF(CloseHandle,mock_close);DEF(GetLastError,mock_error);DEF(CreateFileW,mock_file);DEF(ReadFile,mock_read);DEF(WriteFile,mock_write);DEF(FlushFileBuffers,mock_flush);DEF(DeleteFileW,mock_delete);DEF(GetFileAttributesW,mock_attributes);DEF(ReplaceFileW,mock_replace);DEF(MoveFileExW,mock_move);DEF(CopyFileW,mock_copy);DEF(CreateProcessW,mock_launch);DEF(GetCurrentProcessId,mock_pid);
DEF(WinHttpOpen,mock_httpopen);DEF(WinHttpSetTimeouts,mock_timeout);DEF(WinHttpConnect,mock_connect);DEF(WinHttpOpenRequest,mock_request);DEF(WinHttpSetOption,mock_option);DEF(WinHttpSendRequest,mock_send);DEF(WinHttpReceiveResponse,mock_receive);DEF(WinHttpQueryHeaders,mock_headers);DEF(WinHttpReadData,mock_httpread);DEF(WinHttpCloseHandle,mock_httpclose);
static void reset(void){stage_present=target_present=replace_ok=wait_ok=copy_ok=1;backup_present=launch_fails=launch_count=move_count=corrupt_stage=0;make_paths(L"C:\\Games\\MabiPro Cooking.exe",99);wcat_u(current,helper_file);}
static void json(char*b,const char*tag,const char*digest,const char*url,int size,int draft,int pre){
    snprintf(b,2048,"{\"body\":\"fake tag_name: v99.0\",\"tag_name\":\"%s\",\"draft\":%s,\"prerelease\":%s,\"assets\":[{\"name\":\"MabiProCooking_%s.exe\",\"digest\":\"sha256:%s\",\"size\":%d,\"browser_download_url\":\"%s\"}]}",tag,draft?"true":"false",pre?"true":"false",tag,digest,size,url);
}
int main(int argc,char**argv){
    assert(argc==3);FILE*f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);fixture_size=ftell(f);rewind(f);fixture=malloc(fixture_size);assert(fread(fixture,1,fixture_size,f)==fixture_size);fclose(f);
    char digest[65],b[2048];sha256_hex((const unsigned char*)"abc",3,digest);assert(!strcmp(digest,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));sha256_hex(fixture,fixture_size,digest);assert(!strcmp(digest,argv[2]));
    assert(version_newer("v1.10","1.9")&&version_newer("v1.1.1","1.1")&&!version_newer("v1.1.0","1.1")&&!version_newer("v1.0","1.1")&&!version_newer("v1.2-beta","1.1"));
    const char*url="https://github.com/" REPO "/releases/download/v1.1/MabiProCooking_v1.1.exe";
    ReleaseAsset r={0};json(b,"v1.1",digest,url,fixture_size,0,0);assert(parse_release(b,strlen(b),"1.0",&r)==1&&verified_asset(fixture,fixture_size,&r));
    assert(parse_release(b,strlen(b),"1.2",&r)==0&&parse_release(b,strlen(b),"2.0",&r)==0);
    assert(parse_release(b,strlen(b)-1,"1.0",&r)==-1);
    json(b,"v1.1",digest,url,fixture_size,1,0);assert(parse_release(b,strlen(b),"1.0",&r)==-1);
    json(b,"v1.1",digest,url,fixture_size,0,1);assert(parse_release(b,strlen(b),"1.0",&r)==-1);
    json(b,"v1.1","",url,fixture_size,0,0);assert(parse_release(b,strlen(b),"1.0",&r)==-1);
    json(b,"v1.1",digest,"https://evil.example/asset.exe",fixture_size,0,0);assert(parse_release(b,strlen(b),"1.0",&r)==-1);
    json(b,"v1.1",digest,url,UPDATE_LIMIT+1,0,0);assert(parse_release(b,strlen(b),"1.0",&r)==-1);
    json(b,"v1.1",digest,url,fixture_size,0,0);assert(parse_release(b,strlen(b),"1.0",&r)==1);
    assert(!verified_asset(fixture,fixture_size-1,&r));assert(!asset_version(fixture,fixture_size,"v1.2"));fixture[100]^=1;assert(!verified_asset(fixture,fixture_size,&r));fixture[100]^=1;
    puts("PASS: semantic version order, stable release and exact asset matching, digest required, malformed/oversize/draft/prerelease rejection, PE and SHA-256 verification against independent hash.");
    DWORD n=0;http_body=(unsigned char*)b;http_length=strlen(b);assert(http_fetch("https://api.github.com/repos/" REPO "/releases/latest",update_meta,sizeof update_meta,&n,0)&&n==http_length);
    status_code=404;assert(!http_fetch("https://api.github.com/repos/" REPO "/releases/latest",update_meta,sizeof update_meta,&n,0));status_code=200;
    redirect_first=1;http_body=fixture;http_length=fixture_size;assert(http_fetch(url,update_bytes,UPDATE_LIMIT+1,&n,1)&&request_count==2&&verified_asset(update_bytes,n,&r));
    redirect_bad=1;assert(!http_fetch(url,update_bytes,UPDATE_LIMIT+1,&n,1)&&request_count==1);redirect_bad=0;redirect_first=0;
    read_fail=1;assert(!http_fetch(url,update_bytes,UPDATE_LIMIT+1,&n,1));read_fail=0;
    assert(!http_fetch(url,update_bytes,64,&n,1));
    assert(!http_fetch("http://github.com/foo",update_bytes,64,&n,1));
    puts("PASS: mock HTTPS release retrieval, GitHub CDN redirect, hostile redirect/HTTP/404/read failure/oversize rejection.");
    reset();assert(apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&backup_present&&!stage_present&&launch_count==1);
    reset();corrupt_stage=1;assert(!apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&stage_present&&!backup_present&&!launch_count);
    reset();wait_ok=0;assert(!apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&!launch_count);
    reset();replace_ok=0;assert(!apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&target_present&&!launch_count);
    reset();launch_fails=1;assert(!apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&target_present&&move_count==1&&launch_count==2);
    reset();wcat_u(current,L"C:\\other.exe");assert(!apply_update(L"C:\\Games\\MabiPro Cooking.exe",99,digest,fixture_size,"v1.1")&&!launch_count);
    reset();stage_present=0;assert(write_stage(staged_file,fixture,fixture_size)&&stage_present);assert(!write_stage(staged_file,fixture,fixture_size));
    wcat_u(target_file,L"C:\\Games\\MabiPro Cooking.exe");update_pid=99;offered=r;assert(launch_helper()&&launch_count==1);
    puts("PASS: mock verified replacement with backup/restart, corrupt file and parent timeout rejection, replacement failure, failed launch rollback, unauthorized helper path rejection, exclusive staging and helper launch.");
    free(fixture);return 0;
}
