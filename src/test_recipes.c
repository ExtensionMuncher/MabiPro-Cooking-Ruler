#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "model.h"
#include "recipe_model.h"
int main(void){
    int complete=0,eligible=0,unknown=0,rank_count[RANK_COUNT]={0},method_count[METHOD_COUNT]={0};
    assert(RECIPE_COUNT>=258);
    for(int i=0;i<RECIPE_COUNT;i++){
        const Recipe *r=&recipes[i];
        assert(r->rank<RANK_COUNT&&r->method<METHOD_COUNT&&r->status<STATUS_COUNT);
        assert(r->name[0]&&r->source[0]&&r->id[0]);
        assert(!r->eligible||(r->complete&&r->status==0));
        assert(recipe_loadable(r)==r->complete);
        assert(evidence_level(r)==(!r->complete?3:r->status<=1?0:r->status==2?1:2));
        assert(recipe_matches(r,r->name,r->method,r->rank,r->status));
        if(r->complete){assert(valid(r->pct[0],r->pct[1],r->pct[2]));int last=0;for(int j=0;j<3;j++){last+=r->pct[j];assert(last<=1000);}assert(last==1000);}
        complete+=r->complete;eligible+=r->eligible;unknown+=r->rank==0;rank_count[r->rank]++;method_count[r->method]++;
        for(int j=0;j<i;j++)assert(strcmp(r->id,recipes[j].id));
    }
    assert(complete>=241&&eligible==7&&unknown>=8);
    for(int i=0;i<RANK_COUNT;i++)assert(rank_count[i]>0);
    for(int i=0;i<METHOD_COUNT;i++)assert(method_count[i]>0);
    assert(contains_case("Fried Onion","fRiEd"));
    assert(!contains_case("Fried Onion","Pasta"));
    assert(recipe_matches(&recipes[0],"garlic",-1,-1,-1));
    assert(!recipe_matches(&recipes[0],"garlic",-1,0,-1));
    assert(rank_matches(1,2)&&rank_matches(2,2)&&!rank_matches(3,2));
    assert(!rank_matches(0,2)&&rank_matches(0,0)&&!rank_matches(1,0));
    int mixing=0;
    for(int i=0;i<RECIPE_COUNT;i++)mixing+=recipe_matches(&recipes[i],"",1,2,-1);
    assert(mixing>=77);
    assert(recipe_matches(&recipes[0],"  gArLic  fried   ",-1,-1,-1));
    assert(recipe_matches(&recipes[0],"onion-garlic",-1,-1,-1));
    assert(!recipe_matches(&recipes[0],"onion banana",-1,-1,-1));
    assert(recipe_matches_mode(&recipes[0],"",-1,8,-1,1));
    assert(!recipe_matches_mode(&recipes[0],"",-1,9,-1,1));
    puts("PASS: all stable IDs, all rank/method categories, at least 241 complete and 7 default-eligible recipes, exact tenths, filter and evidence policies.");
}
