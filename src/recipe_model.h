#ifndef RECIPE_MODEL_H
#define RECIPE_MODEL_H
#include "recipes_data.h"
static int lower_ascii(int c){return c>='A'&&c<='Z'?c+32:c;}
static int contains_case(const char *hay,const char *needle){
    if(!*needle)return 1;
    for(;*hay;hay++){const char *h=hay,*n=needle;while(*h&&*n&&lower_ascii((unsigned char)*h)==lower_ascii((unsigned char)*n)){h++;n++;}if(!*n)return 1;}
    return 0;
}
/* -1 includes all ranks. Index 0 explicitly selects Unknown; known
 * ranks ascend from Novice through 6. A player's rank unlocks all
 * known lower rank recipes, but never unknown requirements. */
static int rank_matches(int required,int player){
    if(player<0)return 1;
    if(player==0)return required==0;
    return required>0&&required<=player;
}
/* Split on punctuation/space, match all tokens against the recipe name
 * or individual ingredients; order, extra spaces and case do not matter. */
static int word_char(unsigned char c){return (c>='0'&&c<='9')||(lower_ascii(c)>='a'&&lower_ascii(c)<='z')||c>=128;}
static int search_matches(const Recipe *r,const char *search){
    char word[100];
    while(*search){
        while(*search&&!word_char((unsigned char)*search))search++;
        if(!*search)break;
        int n=0;
        while(*search&&word_char((unsigned char)*search)){if(n<99)word[n++]=*search;search++;}
        word[n]=0;int found=contains_case(r->name,word);
        for(int i=0;i<3&&!found;i++)found=contains_case(r->ingredient[i],word);
        if(!found)found=contains_case(r->effect_search,word);
        if(!found)return 0;
    }
    return 1;
}
static int recipe_matches_mode(const Recipe *r,const char *search,int method,int rank,int status,int exact){
    if((method>=0&&r->method!=method)||(rank>=0&&(exact?r->rank!=rank:!rank_matches(r->rank,rank)))||(status>=0&&r->status!=status))return 0;
    return search_matches(r,search);
}
static int recipe_matches(const Recipe *r,const char *search,int method,int rank,int status){
    return recipe_matches_mode(r,search,method,rank,status,0);
}
static int effect_matches(const Recipe *r,int filter){return filter<0||(filter<EFFECT_FILTER_COUNT&&(r->effect_mask & (1u<<filter))!=0);}
static int recipe_loadable(const Recipe *r){return r->complete&&valid(r->pct[0],r->pct[1],r->pct[2]);}
/* Evidence is a nonmodal advisory, never a statement of server exclusion. */
static int evidence_level(const Recipe *r){
    if(!r->complete)return 3;
    if(r->status==0||r->status==1)return 0;
    if(r->status==2)return 1;
    return 2;
}
#endif
