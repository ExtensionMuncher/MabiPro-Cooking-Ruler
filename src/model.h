#ifndef MODEL_H
#define MODEL_H
/* All percentages are tenths of a percent. No floating point rounding. */
static int parse_percent(const char *s) {
    int n=0, digits=0, tenth=0;
    while(*s==' ' || *s=='\t')s++;
    while(*s>='0' && *s<='9') { if(n>100)return -1; n=n*10+*s++-'0'; digits++; }
    if(*s=='.' || *s==',') { s++; if(*s>='0' && *s<='9'){tenth=*s++-'0';digits++;}else return -1; }
    while(*s==' ' || *s=='\t')s++;
    if(*s || !digits || n>100 || (n==100 && tenth))return -1;
    return n*10+tenth;
}
static int parse_width(const char *s) {
    int x=0, n=0;
    while(*s==' ' || *s=='\t')s++;
    while(*s>='0' && *s<='9'){if(x>2000)return -1; x=x*10+*s++-'0'; n++;}
    while(*s==' ' || *s=='\t')s++;
    return (*s || !n || x<50 || x>2000)?-1:x;
}
static int point_at(int width,int tenths) {return (width*tenths+500)/1000;}
static int valid(int a,int b,int c){return a>=0 && b>=0 && c>=0 && a<=1000 && b<=1000 && c<=1000 && a+b+c==1000;}
static char *number(char *p,int n) {
    char tmp[12];int i=0; do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n);
    while(i)*p++=tmp[--i];
    *p=0;return p;
}
static char *percent(char *p,int n) {
    p=number(p,n/10); if(n%10){*p++='.';*p++=(char)('0'+n%10);}
    *p++='%';*p=0;return p;
}
#endif
