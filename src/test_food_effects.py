"""Offline data validation; no claim of in-game verification."""
import json
from collections import Counter
from pathlib import Path
from effects_data import fields, ALL_STATS, FILTER_NAMES
db=json.loads((Path(__file__).resolve().parent.parent/'data/recipes.json').read_text())
records=db['recipes']
assert len(records)==258 and len({r['id'] for r in records})==258
counts=Counter()
def statmap(values):
    if values is not None:
        assert isinstance(values,dict)
        assert set(values)<=set(ALL_STATS)
        assert all(type(v) is int for v in values.values())
def url(v):
    assert v.startswith('https://')
for r in records:
    e=r['food_effects']
    counts[e['status']]+=1
    assert e['mabipro_runtime_verified'] is False
    c,j,t,s,q=(e[k] for k in ('classic','japanese_reference','taiwan_later_reference','server_report','qualitative_reference'))
    if c:
        url(c['source_url']);statmap(c['perfect_quality']);statmap(c['gradual'])
        assert c['duration_seconds'] is None
        counts['classic_perfect']+=bool(c['perfect_quality'])
        counts['classic_gradual']+=c['gradual'] is not None
    if j:
        url(j['source_url'])
        for star,vals in j['quality_ranges'].items():
            assert star in '12345'
            assert set(vals)<=set(ALL_STATS)
            for v in vals.values():
                assert set(v)=={'min','max'} and type(v['min']) is int and type(v['max']) is int and v['min']<=v['max']
        counts['jp_ranges']+=bool(j['quality_ranges'])
    if t:
        assert t['source_url'] or t['gradual_source_url']
        for u in (t['source_url'],t['gradual_source_url']):
            if u:url(u)
        statmap(t['five_star']);statmap(t['gradual'])
        d=t['duration_seconds']
        assert d is None or type(d) is int and d>0
        counts['later_duration']+=d is not None
    for v in (s,q):
        if v:url(v['source_url'])
    summary,detail,search,mask=fields(r)
    assert summary and detail and search and 0<=mask<2**len(FILTER_NAMES)
    assert not(mask&(1<<19)) # MabiPro guide explicitly excludes gradual luck
    if e['status']=='unknown':
        assert not any((c,j,t,q)) and (s is None or not s['positive_stats']) and summary=='Effects unknown' and mask==(1<<11)
assert dict(counts)==db['food_effects_metadata']['coverage'],(counts,db['food_effects_metadata']['coverage'])
assert records[0]['food_effects']['classic']['perfect_quality']=={'HP':10,'DEX':12}
assert records[0]['food_effects']['japanese_reference']['quality_ranges']['3']['DEX']=={'min':3,'max':7}
print('PASS: 258 food-effect records, source separation, coverage, signed values, quality ranges, unknowns and filter masks.')
