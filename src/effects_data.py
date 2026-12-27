"""Convert the structured source-separated food effects into display text and filter bits."""
from urllib.parse import quote
STATS=['HP','MP','Stamina','STR','INT','DEX','WILL','LUCK','Defense']
ALL_STATS=STATS+['Max damage','Magic attack','Protection','Magic defense','Magic protection']
FILTER_NAMES=['Boost '+s for s in STATS]+['Any temporary penalty','Any reported effects','Unknown effects']+['Gradual '+s for s in STATS[:8]]
def signed(n):return f'{n:+d}'
def shown(values):
 if values is None:return 'Unknown'
 if not values:return 'None listed'
 return ', '.join(f'{s} {signed(v)}' for s,v in values.items())
def show_ranges(values):
 if not values:return 'No numeric range'
 return ', '.join(f"{s} {signed(v['min'])}"+(f" to {signed(v['max'])}" if v['max']!=v['min'] else '') for s,v in values.items())
def source(u):return quote(u or '',safe=':/?=&%#_.-()')
def fields(r):
 e=r['food_effects']; c=e['classic']; j=e['japanese_reference']; t=e['taiwan_later_reference']; server=e['server_report']; qual=e['qualitative_reference']
 assert e['status'] in ['classic_reference','later_reference_only','unknown','server_reported_qualitative','historical_qualitative']
 assert not e['mabipro_runtime_verified']
 lines=[]; pos=set(); neg=False; gradual=set()
 def temp(v):
  nonlocal neg
  for s,n in (v or {}).items():
   assert isinstance(n,int)
   if n>0:pos.add(s)
   if n<0:neg=True
 def grad(v):
  for s,n in (v or {}).items():
   assert isinstance(n,int)
   if n>0 and s!='LUCK':gradual.add(s)
 if c:
  temp(c['perfect_quality']);grad(c['gradual'])
  lines += ['CLASSIC Taiwan guide (2005-2009; undated revision):','Perfect 5*: '+shown(c['perfect_quality']), 'Classic lower-quality ranges: Unknown',
            'Satiety: '+(str(c['satiety']) if c['satiety'] is not None else 'Unknown')+' | Classic duration: Unknown',
            'Gradual coefficients: '+shown(c['gradual']),'Body coefficients: '+shown(c['body']),'Source: '+source(c['source_url']),'']
 if j:
  lines+=['LATER Japanese wiki (undated numerical rows; not server verified):']
  for star,v in sorted(j['quality_ranges'].items(),reverse=True):
   assert star in ['1','2','3','4','5']
   for s,n in v.items():
    assert n['min']<=n['max']
    if n['max']>0:pos.add(s)
    if n['min']<0:neg=True
   lines.append(star+'*: '+show_ranges(v))
  lines+=['Satiety: '+(str(j['satiety']) if j['satiety'] is not None else 'Unknown')+' | Duration: Unknown', 'Gradual/body coefficients: Unknown in this reference','Source: '+source(j['source_url']),'']
 if t:
  temp(t['five_star']);grad(t['gradual'])
  lines+=['LATER Taiwan reference (not server verified):','5*: '+shown(t['five_star']),
          'Satiety: '+(str(t['satiety']) if t['satiety'] is not None else 'Unknown')+' | Duration: '+(str(t['duration_seconds'])+' sec' if t['duration_seconds'] is not None else 'Unknown'),
          'Gradual coefficients: '+shown(t['gradual']),'Body coefficients: '+shown(t['body'])]
  if t['source_url']:lines.append('Source: '+source(t['source_url']))
  if t['gradual_source_url']:lines.append('Gradual source: '+source(t['gradual_source_url']))
  lines.append('')
 if server:
  pos.update(server['positive_stats'])
  lines+=['MABIPRO player report (numeric values unknown):',server['observation'],'Source: '+source(server['source_url']),'']
 if qual:
  gradual.update(s for s,v in qual['gradual_direction'].items() if v=='increase')
  lines+=['Japanese qualitative reference:',qual['observation'],'Satiety: '+(str(qual['satiety']) if qual['satiety'] is not None else 'Unknown'),'Source: '+source(qual['source_url']),'']
 # Never display a lower-quality estimate as a fact. Keep primary summary provenance visible.
 if c and c['perfect_quality']:summary='Classic perfect: '+shown(c['perfect_quality'])
 elif server and server['positive_stats']:summary='MabiPro report: '+', '.join(s+' up' for s in server['positive_stats'])+' (amount unknown)'
 elif server and e['status']!='unknown':summary='MabiPro: qualitative report'
 elif j and j['quality_ranges']:summary='Later JP '+max(j['quality_ranges'])+'*: '+show_ranges(j['quality_ranges'][max(j['quality_ranges'])])
 elif t and t['five_star']:summary='Later TW 5*: '+shown(t['five_star'])
 elif qual:summary='Qualitative effects; numbers unknown'
 elif c or t:summary='Partial effects; temporary stats unknown'
 else:summary='Effects unknown'
 if not c and not j and not t:
  lines+=['Temporary numerical effects, quality ranges, duration, body changes and gradual coefficients: Unknown.']
 lines+=['Unknown fields are not zero. Gradual/body coefficients are not immediate stat points. A MabiPro player guide excludes gradual LUCK gains.','MabiPro gradual mechanics: https://mabi.pro/thread/5099-eating-for-gradual-stats']
 mask=sum(1<<i for i,s in enumerate(STATS) if s in pos)
 mask|=(1<<9) if neg else 0
 mask|=(1<<10) if e['status']!='unknown' else 1<<11
 mask|=sum(1<<(12+i) for i,s in enumerate(STATS[:8]) if s in gradual)
 # Explicit keywords support stat searches without matching every source's long URL.
 search=' '.join(sorted(pos|gradual))+' '+('penalty negative' if neg else '')+' '+('unknown effects' if e['status']=='unknown' else 'reported effects')
 aliases={'HP':'health life','MP':'mana magic','Stamina':'stamina','STR':'strength','INT':'intelligence','DEX':'dexterity','WILL':'willpower','LUCK':'luck','Defense':'defense'}
 search+=' '+ ' '.join(aliases.get(s,'') for s in sorted(pos|gradual))
 if gradual:search+=' gradual'
 return summary,'\r\n'.join(lines),search,mask
