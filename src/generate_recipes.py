"""Validate cookbook JSON and produce a compiled read-only C registry (offline)."""
import json, pathlib, decimal, unicodedata, sys
from urllib.parse import quote
from effects_data import fields as effect_fields, FILTER_NAMES
p=pathlib.Path(__file__).resolve().parent
D=json.loads((p.parent/'data/recipes.json').read_text(),parse_float=decimal.Decimal)
methods=['Unknown']+[x['method'] for x in D['methods']]
ranks=['Unknown','Novice','F','E','D','C','B','A','9','8','7','6']
statuses=['server_reported','server_partial','historical_ratio','historical_book_partial','historical_name','post_cutoff_candidate','later_content','server_custom_missing','server_item_unconfirmed']
labels=['MabiPro reported','MabiPro ratio; method inferred','Classic documented ratio','Classic book: incomplete/range','Older dish; later ratio','Post-cutoff candidate','Later / unusual outcome','MabiPro custom; ratio missing','MabiPro item; recipe unconfirmed']
def clean(v):
 s=str(v or '').replace('–','-').replace('—','-').replace('’',"'").replace('“','"').replace('”','"').replace('…','...')
 return unicodedata.normalize('NFKD',s).encode('ascii','replace').decode('ascii')
def q(v):return json.dumps(clean(v),ensure_ascii=True)
def tenths(v):
 if v is None:return -1
 a=decimal.Decimal(v)*10
 if a!=a.to_integral_value():raise ValueError(f'Unsupported precision: {v}')
 return int(a)
records=[]; ids=set(); effects=[]
for r in D['recipes']:
 assert r['id'] not in ids;ids.add(r['id']); st=statuses.index(r['verification_status']);mi=methods.index(r['method'] or 'Unknown');ri=ranks.index(r['required_rank'] or 'Unknown'); ing=r['ingredients'];assert len(ing)<=3
 assert r['default_import_eligible']==(st==0 and r['ratio_complete'])
 vals=[tenths(x['percentage']) for x in ing]; vals += [0]*(3-len(vals))
 if r['ratio_complete']:
  assert all(0<=v<=1000 for v in vals) and sum(vals)==1000
  assert vals==[tenths(v) for v in r['ruler_percentages']]
  total=0
  for x,v in zip(ing,vals):total+=v;assert total==tenths(x['cumulative_stop_percentage'])
 else: vals=[-1]*3
 names=[x['name'] for x in ing]+['']*(3-len(ing));
 detail=r['notes']
 if r['percentage_ranges']:
  detail+=' Ranges: '+', '.join(f'{x["min"]}-{x["max"]}%' for x in r['percentage_ranges'])+'.'
 if not r['ratio_complete'] and ing:
  detail+=' Known shares: '+', '.join(x['name']+' '+(str(x['percentage'])+'%' if x['percentage'] is not None else 'unknown') for x in ing)+'.'
 records.append((r,mi,ri,st,names,vals,detail))
 effects.append(effect_fields(r))
# Fixed-size string struct avoids imported allocators and pointer relocation tables.
fields={'name':max(len(clean(r['name'])) for r,*_ in records)+1,'variant':max(len(clean(r['variant'])) for r,*_ in records)+1,'id':max(len(r['id']) for r,*_ in records)+1,'ingredient':max(len(clean(n)) for _,_,_,_,ns,_,_ in records for n in ns)+1,'notes':max(len(clean(detail)) for *_,detail in records)+1,'source':max(len(clean(' | '.join(quote(u,safe='://?=&%#_-.') for u in r['source_links']))) for r,*_ in records)+1}
effect_sizes=[max(len(clean(e[i])) for e in effects)+1 for i in range(3)]
fields.update(dict(zip(('effect_summary','effect_detail','effect_search'),effect_sizes)))
lines=['/* Generated from data/recipes.json; do not edit manually. */','#ifndef RECIPES_DATA_H','#define RECIPES_DATA_H',f'#define RECIPE_COUNT {len(records)}',f'#define METHOD_COUNT {len(methods)}',f'#define RANK_COUNT {len(ranks)}',f'#define STATUS_COUNT {len(statuses)}',f'#define EFFECT_FILTER_COUNT {len(FILTER_NAMES)}', 'typedef struct { '+''.join(f'char {k}[{v}]; ' if k!='ingredient' else f'char ingredient[3][{v}]; ' for k,v in fields.items())+'unsigned int effect_mask; short pct[3]; unsigned char method,rank,status,complete,eligible; } Recipe;']
for key,arr in [('method_names',methods),('rank_names',ranks),('status_names',labels),('effect_filter_names',FILTER_NAMES)]:
 lines.append(f'static const char {key}[][{max(map(len,arr))+1}]={{'+','.join(q(v) for v in arr)+'};')
lines.append('static const Recipe recipes[RECIPE_COUNT]={')
for (r,mi,ri,st,ns,vs,detail),ef in zip(records,effects):
 lines.append('{'+','.join([q(r['name']),q(r['variant']),q(r['id']),'{'+','.join(q(n) for n in ns)+'}',q(detail),q(' | '.join(quote(u,safe='://?=&%#_-.') for u in r['source_links'])),q(ef[0]),q(ef[1]),q(ef[2]),str(ef[3]),'{'+','.join(map(str,vs))+'}',str(mi),str(ri),str(st),str(int(r['ratio_complete'])),str(int(r['default_import_eligible']))])+'},')
lines.extend(['};','#endif','']); (p/'recipes_data.h').write_text('\n'.join(lines),encoding='ascii')
print(f'Validated {len(records)} records; {sum(r[0]["ratio_complete"] for r in records)} complete, {sum(r[0]["default_import_eligible"] for r in records)} default eligible.')
