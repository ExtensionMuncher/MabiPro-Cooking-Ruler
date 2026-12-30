"""Offline schema, source and numerical integrity checks."""
import json, re
from pathlib import Path
from collections import Counter
from effects_data import fields,ALL_STATS,FILTER_NAMES
db=json.loads((Path(__file__).resolve().parent.parent/'data/recipes.json').read_text())
r=db['recipes']; ids={x['id'] for x in r};assert len(ids)==len(r) and all(f'recipe-{i:04d}' in ids for i in range(1,259))
assert db['schema_version']=='1.3'
def statmap(v):
 if v is not None:
  assert isinstance(v,dict) and set(v)<=set(ALL_STATS)
  assert all(type(n) is int for n in v.values())
def ranges(q):
 for star,v in q.items():
  assert star in '12345' and set(v)<=set(ALL_STATS)
  for n in v.values():
   assert isinstance(n,dict) and type(n['min']) is int and type(n['max']) is int and n['min']<=n['max']
for x in r:
 assert not x['runtime_verified'] and not x['food_effects']['mabipro_runtime_verified']
 assert all(k in db['sources'] for k in x['source_ids'])
 assert all(k.get('source_id') in db['sources'] for k in x.get('historical_observations',[]))
 if x['ratio_complete']:
  total=0
  for i,ing in enumerate(x['ingredients'],1):
   assert ing['slot']==i and ing['name'] and ing['percentage']>=0
   total=round(total+ing['percentage'],1)
   assert total==ing['cumulative_stop_percentage']
  assert total==100 and sum(x['ruler_percentages'])==100 and x['stopping_percentages'][-1]==100
 e=x['food_effects'];c,j,t=e['classic'],e['japanese_reference'],e['taiwan_later_reference']
 if c:statmap(c['perfect_quality']);statmap(c['gradual']);assert c['duration_seconds'] is None
 if j:ranges(j['quality_ranges'])
 if t:statmap(t['five_star']);statmap(t['gradual']);assert t['duration_seconds'] is None or t['duration_seconds']>0
 for a in e.get('archived_references',[]):
  assert a['source_id'] in db['sources']
  v=a['values']
  if 'quality_ranges' in v:ranges(v['quality_ranges'])
  if 'temporary_stats' in v:ranges({'5':{k:{'min':n,'max':n} if isinstance(n,int) else n for k,n in v['temporary_stats'].items()}})
  if 'gradual_coefficients' in v:statmap(v['gradual_coefficients'])
 for d in e.get('dated_stat_reports',[]):statmap(d['values'])
 summary,detail,search,mask,up,down=fields(x)
 assert summary and detail and search and up and down and 0<=mask<2**len(FILTER_NAMES)
 assert not(mask&(1<<19))
 assert 'BUFF DURATION' in detail and 'SATIETY' in detail and 'GRADUAL EFFECTS' in detail
assert sum(x['default_import_eligible'] for x in r)==7
assert next(x for x in r if x['id']=='recipe-0069')['ingredients'][0]['name']=='Orange'
assert any(x['name']=='Screw Driver' and x['preferred_variant'] and x['ruler_percentages']==[75,20,5] for x in r)
assert any(x['name']=='Strawberry Jam Toast' and x['required_rank']=='F' and x['ruler_percentages']==[60,32,8] for x in r)
assert any(x['name']=='Egg Salad' and x['ruler_percentages']==[75,17,8] for x in r)
assert any(x['name']=='Grape Jam' and x['ruler_percentages']==[50,45,5] for x in r)
print(f'PASS: {len(r)} records, {sum(x["ratio_complete"] for x in r)} full ratios, all 258 baseline IDs, seven server-reported eligible ratios, validated effects/ranges/provenance, contextual duration.')
