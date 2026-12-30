#ifndef UPDATE_MODEL_H
#define UPDATE_MODEL_H
#include <stdint.h>
#ifndef APP_VERSION
#define APP_VERSION "1.3"
#endif
static const char update_version_marker[] __attribute__((used))="MABIPROCOOKING_VERSION=v" APP_VERSION;
#define REPO "ExtensionMuncher/MabiPro-Cooking-Ruler"
#define UPDATE_LIMIT (16u*1024u*1024u)
typedef struct {char tag[32], digest[65], url[240]; uint32_t size;} ReleaseAsset;
static int streq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static char *strcat_u(char*d,const char*s){while(*s)*d++=*s++;*d=0;return d;}
static int digit_u(char x){return x>='0'&&x<='9';}
static int version_u(const char*s,uint32_t v[3]){
    if(*s=='v')s++;
    for(int i=0;i<3;i++)v[i]=0;
    for(int i=0;i<3;i++){
        if(!digit_u(*s))return 0;
        do{if(v[i]>9999)return 0;v[i]=v[i]*10+(unsigned)(*s++-'0');}while(digit_u(*s));
        if(!*s)return i>=1;
        if(*s++!='.')return 0;
    }
    return 0;
}
static int version_newer(const char*s,const char*current){
    uint32_t a[3],b[3];if(!version_u(s,a)||!version_u(current,b))return 0;
    for(int i=0;i<3;i++)if(a[i]!=b[i])return a[i]>b[i];
    return 0;
}
static int hex_u(int c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static int digest_valid(const char*s){for(int i=0;i<64;i++)if(hex_u((unsigned char)s[i])<0)return 0;return s[64]==0;}
/* Tiny bounded JSON reader: only direct members of the requested object
 * are considered; strings (including release notes) cannot spoof members. */
static const char *jspace(const char*p,const char*e){while(p<e&&(*p==' '||*p=='\t'||*p=='\n'||*p=='\r'))p++;return p;}
static const char *jstr(const char*p,const char*e){if(p>=e||*p++!='"')return 0;while(p<e){unsigned char c=*p++;if(c=='"')return p;if(c<32)return 0;if(c=='\\'){if(p>=e)return 0;p++;}}return 0;}
static const char *jskip(const char*p,const char*e,int depth){
    p=jspace(p,e);if(p>=e||depth>32)return 0;
    if(*p=='"')return jstr(p,e);
    if(*p=='{'||*p=='['){char end=*p=='{'?'}':']',obj=*p=='{';p=jspace(p+1,e);if(p<e&&*p==end)return p+1;
        for(;;){if(obj){p=jstr(p,e);if(!p)return 0;p=jspace(p,e);if(p>=e||*p++!=':')return 0;}
            p=jskip(p,e,depth+1);if(!p)return 0;p=jspace(p,e);if(p>=e)return 0;if(*p==end)return p+1;if(*p++!=',')return 0;p=jspace(p,e);}}
    const char*b=p;while(p<e&&*p!=' '&&*p!='\r'&&*p!='\n'&&*p!='\t'&&*p!=','&&*p!=']'&&*p!='}')p++;
    return p>b?p:0;
}
static int keyeq(const char*p,const char*q,const char*k){p++;while(p<q-1&&*k&&*p==*k){p++;k++;}return p==q-1&&!*k;}
static const char *jmember(const char*p,const char*e,const char*k){
    p=jspace(p,e);if(p>=e||*p++!='{')return 0;
    const char*found=0;
    for(;;){p=jspace(p,e);if(p>=e||*p=='}')return found;const char*q=jstr(p,e);if(!q)return 0;int yes=keyeq(p,q,k);p=jspace(q,e);if(p>=e||*p++!=':')return 0;p=jspace(p,e);if(yes){if(found)return 0;found=p;}p=jskip(p,e,0);if(!p)return 0;p=jspace(p,e);if(p>=e)return 0;if(*p=='}')return found;if(*p++!=',')return 0;}
}
static int jplain(const char*p,const char*e,char*out,int cap){if(!p||p>=e||*p++!='"')return 0;int n=0;while(p<e&&*p!='"'){if((unsigned char)*p<32||*p=='\\'||n>=cap-1)return 0;out[n++]=*p++;}if(p>=e)return 0;out[n]=0;return 1;}
static int juint(const char*p,const char*e,uint32_t*x){if(!p||p>=e||!digit_u(*p))return 0;uint32_t n=0;while(p<e&&digit_u(*p)){if(n>UPDATE_LIMIT/10u)return 0;n=n*10u+(unsigned)(*p++-'0');if(n>UPDATE_LIMIT)return 0;}p=jspace(p,e);if(p>=e||(*p!=','&&*p!='}'))return 0;*x=n;return n>0;}
static int jfalse(const char*p,const char*e){return p&&e-p>=5&&p[0]=='f'&&p[1]=='a'&&p[2]=='l'&&p[3]=='s'&&p[4]=='e'&&(e-p==5||p[5]==','||p[5]=='}'||p[5]==' '||p[5]=='\r'||p[5]=='\n'||p[5]=='\t');}
/* 1 = valid newer release; 0 = current/older valid stable tag; -1 = no safe update. */
static int parse_release(const char*s,uint32_t n,const char*current,ReleaseAsset*out){
    const char*e=s+n,*p=jspace(s,e),*end=jskip(p,e,0);uint32_t ver[3];char name[100],wanted[100],wantedurl[240],dig[72];
    if(!end||jspace(end,e)!=e||!jplain(jmember(p,e,"tag_name"),e,out->tag,sizeof out->tag)||
       out->tag[0]!='v'||!version_u(out->tag,ver)||!jfalse(jmember(p,e,"draft"),e)||!jfalse(jmember(p,e,"prerelease"),e))return -1;
    if(!version_newer(out->tag,current))return 0;
    char*x=strcat_u(wanted,"MabiProCooking_");x=strcat_u(x,out->tag);strcat_u(x,".exe");
    x=strcat_u(wantedurl,"https://github.com/" REPO "/releases/download/");x=strcat_u(x,out->tag);*x++='/';strcat_u(x,wanted);
    p=jmember(p,e,"assets");if(!p||*p++!='[')return -1;int matches=0;
    for(;;){p=jspace(p,e);if(p>=e)return -1;if(*p==']')break;const char*q=jskip(p,e,0);if(!q)return -1;
        if(jplain(jmember(p,q,"name"),q,name,sizeof name)&&streq(name,wanted)){
            if(++matches!=1||!jplain(jmember(p,q,"digest"),q,dig,sizeof dig)||dig[0]!='s'||dig[1]!='h'||dig[2]!='a'||dig[3]!='2'||dig[4]!='5'||dig[5]!='6'||dig[6]!=':'||!digest_valid(dig+7)||
               !jplain(jmember(p,q,"browser_download_url"),q,out->url,sizeof out->url)||!streq(out->url,wantedurl)||!juint(jmember(p,q,"size"),q,&out->size))return -1;
            strcat_u(out->digest,dig+7);
        }
        p=jspace(q,e);if(p>=e)return -1;if(*p==']')break;if(*p++!=',')return -1;
    }
    return matches==1?1:-1;
}
static uint32_t le32(const unsigned char*b){return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static int is_pe64_gui(const unsigned char*b,uint32_t n){
    if(n<256||b[0]!='M'||b[1]!='Z')return 0;
    uint32_t p=le32(b+60);
    if(p>n-94||p<64)return 0;
    return b[p]=='P'&&b[p+1]=='E'&&!b[p+2]&&!b[p+3]&&b[p+4]==0x64&&b[p+5]==0x86&&b[p+24]==0x0b&&b[p+25]==2&&b[p+92]==2&&b[p+93]==0;
}
static uint32_t rotr(uint32_t x,int n){return (x>>n)|(x<<(32-n));}
static void sha256_block(uint32_t h[8],const unsigned char*b){
    static const uint32_t k[64]={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t w[64];for(int i=0;i<16;i++)w[i]=(uint32_t)b[i*4]<<24|(uint32_t)b[i*4+1]<<16|(uint32_t)b[i*4+2]<<8|b[i*4+3];
    for(int i=16;i<64;i++){uint32_t x=w[i-15],y=w[i-2];w[i]=w[i-16]+(rotr(x,7)^rotr(x,18)^(x>>3))+w[i-7]+(rotr(y,17)^rotr(y,19)^(y>>10));}
    uint32_t a=h[0],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7],bb=h[1];
    for(int i=0;i<64;i++){uint32_t t=z+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i],u=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&bb)^(a&c)^(bb&c));z=g;g=f;f=e;e=d+t;d=c;c=bb;bb=a;a=t+u;}
    h[0]+=a;h[1]+=bb;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
}
static void sha256_hex(const unsigned char*b,uint32_t n,char out[65]){
    uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    uint32_t p=0;while(n-p>=64){sha256_block(h,b+p);p+=64;}
    unsigned char tail[128]={0};uint32_t rem=n-p;for(uint32_t i=0;i<rem;i++)tail[i]=b[p+i];tail[rem]=0x80;
    int len=rem<56?64:128;uint64_t bits=(uint64_t)n*8;
    for(int i=0;i<8;i++)tail[len-1-i]=(unsigned char)(bits>>(i*8));
    sha256_block(h,tail);if(len==128)sha256_block(h,tail+64);
    const char*hex="0123456789abcdef";for(int i=0;i<64;i++)out[i]=hex[(h[i/8]>>(28-(i%8)*4))&15];out[64]=0;
}
static int asset_version(const unsigned char*b,uint32_t n,const char*tag){
    char marker[80];char*p=strcat_u(marker,"MABIPROCOOKING_VERSION=");strcat_u(p,tag);
    unsigned len=0;while(marker[len])len++;if(n<=len)return 0;
    for(uint32_t i=0;i<n-len;i++){
        unsigned j=0;while(j<len&&b[i+j]==(unsigned char)marker[j])j++;
        if(j==len&&b[i+j]==0)return 1;
    }
    return 0;
}
static int verified_asset(const unsigned char*b,uint32_t n,const ReleaseAsset*r){
    if(n!=r->size||!is_pe64_gui(b,n)||!digest_valid(r->digest)||!asset_version(b,n,r->tag))return 0;
    char actual[65];sha256_hex(b,n,actual);
    for(int i=0;i<64;i++)if(hex_u(actual[i])!=hex_u(r->digest[i]))return 0;
    return 1;
}
#endif
