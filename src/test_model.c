#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "model.h"
int main(void){
    assert(parse_percent("40")==400);
    assert(parse_percent("33.3")==333);
    assert(parse_percent(" 33,4 ")==334);
    assert(parse_percent(".5")==5);
    assert(parse_percent("100.0")==1000);
    assert(parse_percent("100.1")==-1);
    assert(parse_percent("1.23")==-1);
    assert(parse_percent("-2")==-1);
    assert(parse_percent("")==-1);
    assert(parse_percent("1.")==-1);
    assert(parse_percent("999999")==-1);
    assert(parse_width("230")==230);
    assert(parse_width("49")==-1 && parse_width("2001")==-1);
    assert(parse_width("230.5")==-1 && parse_width("2000")==2000);
    assert(valid(333,333,334)&&!valid(333,333,333)&&valid(0,1000,0));
    assert(point_at(230,400)==92 && point_at(230,700)==161);
    assert(point_at(230,450)==104 && point_at(230,800)==184);
    assert(point_at(230,1000)==230 && point_at(230,0)==0);
    char buf[12];percent(buf,333);assert(strcmp(buf,"33.3%")==0);
    percent(buf,1000);assert(strcmp(buf,"100%")==0);
    for(int w=50;w<=2000;w++){
        int last=0;for(int p=0;p<=1000;p++){int now=point_at(w,p);assert(now>=last && now<=w);last=now;}assert(last==w);
    }
    puts("PASS: decimal parsing, invalid input, total, formatting, cumulative marker math and monotonicity (1,952,951 width/percentage combinations).");
}
