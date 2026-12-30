"""Source-separated presentation and filter index. Unknown is never zero."""
STATS=['HP','MP','Stamina','STR','INT','DEX','WILL','LUCK','Defense']
ALL_STATS=STATS+['Max damage','Magic attack','Protection','Magic defense','Magic protection']
FILTER_NAMES=['Boost '+s for s in STATS]+['Any temporary penalty','Any reported effects','Unknown effects']+['Gradual '+s for s in STATS[:8]]
def sign(n):return f'{n:+d}'
def show(v):
 if v is None:return 'Unknown'
 return ', '.join(f'{s.replace("_"," ").title() if s in ("weight","upper_body","lower_body") else s} {sign(n)}' for s,n in v.items()) if v else 'None listed'
def rangeval(v):
 if isinstance(v,int):return sign(v)
 a,b=v['min'],v['max'];return sign(a) if a==b else sign(a)+'..'+sign(b)
def table(q):
 stats=[s for s in ALL_STATS if any(s in v for v in q.values())]
 if not stats:return ['No numerical quality data.']
 stars=sorted(q,reverse=True)
 return [f'{"Stat":<15}'+''.join(f'{s+" star":>13}' for s in stars),'  '+'-'*(13+13*len(stars))]+[f'{s:<15}'+''.join(f'{rangeval(q[star][s]) if s in q[star] else "—":>13}' for star in stars) for s in stats]
def fields(r):
 e=r['food_effects']; c=e.get('classic'); j=e.get('japanese_reference'); t=e.get('taiwan_later_reference'); server=e.get('server_report'); qual=e.get('qualitative_reference'); a=e.get('archived_references',[]); dated=e.get('dated_stat_reports',[])
 pos=set();neg=set();grad=set();lines=[];primary=None;primary_label=''
 def temp(v):
  for s,n in (v or {}).items():
   lo,hi=(n,n) if isinstance(n,int) else (n['min'],n['max'])
   if hi>0:pos.add(s)
   if lo<0:neg.add(s)
 def gradual(v):
  grad.update(s for s,n in (v or {}).items() if n>0 and s!='LUCK')
 # Reported classic archived English Mixing only (other methods have a contemporary stat-label warning).
 classics=[x for x in a if x['temporal_class']=='qualifying_capture' and x['values'].get('temporary_stats') and not x['values'].get('stat_label_warning')]
 kr=next((x for x in a if x['kind']=='food_effect_coefficients'),None)
 if classics:
  primary=classics[0]['values']['temporary_stats'];primary_label='Classic archive '+classics[0]['date'][:4]+' (reported maximum)'
 elif c and c.get('perfect_quality'):primary=c['perfect_quality'];primary_label='Classic Taiwan guide (revision undated)'
 elif t and t.get('five_star'):primary=t['five_star'];primary_label='Later Taiwan reference'
 elif j and j.get('quality_ranges'):
  primary=j['quality_ranges'][max(j['quality_ranges'])];primary_label='Later Japanese reference'
 if primary:temp(primary)
 up=', '.join(s+' '+rangeval(v) for s,v in (primary or {}).items() if (v if isinstance(v,int) else v['max'])>0)
 down=', '.join(s+' '+rangeval(v) for s,v in (primary or {}).items() if (v if isinstance(v,int) else v['min'])<0)
 if server:
  pos.update(server['positive_stats']);lines+=['MABIPRO PLAYER REPORT',server['observation'],'']
  if not up:up=', '.join(s+' up (amount unknown)' for s in server['positive_stats'])
 lines+=['TEMPORARY STATS',primary_label or 'No confirmed numeric temporary effects.']
 if primary:lines+=table({'5':primary})
 lines+=['']
 if c:
  temp(c['perfect_quality']);gradual(c['gradual'])
  if c['perfect_quality'] and c['perfect_quality']!=primary:lines+=['Classic Taiwan (undated revision)',*table({'5':c['perfect_quality']}),'']
 archived_q=next((x for x in a if x['kind']=='recipe_table' and x['values'].get('quality_ranges')),None)
 if archived_q:
  q=archived_q['values']['quality_ranges']
  for v in q.values():temp(v)
  lines+=['QUALITY COMPARISON  |  '+archived_q['date'][:4]+(' classic archive' if archived_q['temporal_class']=='qualifying_capture' else ' later archive'),*table(q),'']
 if j and j['quality_ranges']:
  for v in j['quality_ranges'].values():temp(v)
  if not archived_q or archived_q['values']['quality_ranges']!=j['quality_ranges']:lines+=['QUALITY COMPARISON  |  JP later / undated',*table(j['quality_ranges']),'']
 if not archived_q and not (j and j['quality_ranges']):lines+=['Lower-quality numerical ranges: Unknown.','']
 if t:
  temp(t['five_star']);gradual(t['gradual'])
  if t['five_star'] and t['five_star']!=primary and (not c or t['five_star']!=c['perfect_quality']):lines+=['Later Taiwan 5-star (not classic-confirmed)',*table({'5':t['five_star']}),'']
 for x in classics:
  v=x['values']['temporary_stats'];temp(v)
  if v!=primary:lines+=['Archived '+x['date'][:4]+' report: '+show(v)]
 seen_dated=set()
 for x in dated:
  key=(x['source_id'],x['date'],tuple(sorted(x['values'].items())))
  if key in seen_dated:continue
  seen_dated.add(key);temp(x['values']);lines+=['Dated '+x['date']+' report (quality unspecified):',show(x['values'])]
 lines+=['','SATIETY  |  fullness restored']
 if kr:lines+=['2010 Korean archive: '+str(kr['values']['satiety'])]
 for label,v in [('Classic Taiwan',c),('JP later',j),('TW later',t)]:
  if v and v.get('satiety') is not None and (not kr or v['satiety']!=kr['values']['satiety']):lines.append(label+': '+str(v['satiety']))
 if not any(x and x.get('satiety') is not None for x in (c,j,t)) and not kr:lines.append('Unknown')
 lines+=['','GRADUAL EFFECTS  |  coefficients, not immediate stats']
 if kr:
  kg=kr['values']['gradual_coefficients'];gradual(kg);lines+=['2010 Korean archive: '+show(kg)]
 if c and (not kr or c['gradual']!=kr['values']['gradual_coefficients']):lines+=['Classic Taiwan: '+show(c['gradual'])]
 if t and (not c or t['gradual']!=c['gradual']) and (not kr or t['gradual']!=kr['values']['gradual_coefficients']):lines+=['Later Taiwan: '+show(t['gradual'])]
 if qual:
  grad.update(s for s,v in qual['gradual_direction'].items() if v=='increase' and s!='LUCK');lines.append(qual['observation'])
 if not (kr or c or t or qual):lines.append('Unknown')
 if (kr and 'LUCK' in kr['values']['gradual_coefficients']) or (c and c['gradual'] and 'LUCK' in c['gradual']):lines+=['MabiPro player guide excludes gradual LUCK gains.']
 lines+=['','BODY CHANGES  |  coefficients']
 if kr:lines+=['2010 Korean archive: '+show(kr['values']['body_coefficients'])]
 if c and (not kr or c['body']!=kr['values']['body_coefficients']):lines+=['Classic Taiwan: '+show(c['body'])]
 if t and (not c or t['body']!=c['body']) and (not kr or t['body']!=kr['values']['body_coefficients']):lines+=['Later Taiwan: '+show(t['body'])]
 if not (kr or c or t):lines+=['Unknown']
 lines+=['','BUFF DURATION','MabiPro duration unknown; creator rank and sharing matter.','Rank 9: KR 2010 reports 20 min; JP 2011 / EN 2012 13:12.']
 if t and t['duration_seconds'] is not None:lines+=['Later TW table: '+str(t['duration_seconds']//60)+' min (not universal).']
 for x in a:
  if x['kind']=='dated_duration_measurement':
   v=x['values'];lines+=['Dated player report: '+str(v.get('duration_seconds',v.get('duration_seconds_approx')))+' sec, creator rank '+v['creator_rank']+'.']
 lines+=['','Blank values are unknown, not zero. Retail data is not a server test.']
 known=bool(primary or server or qual or kr or dated or archived_q or c or t or j)
 mask=sum(1<<i for i,s in enumerate(STATS) if s in pos)
 mask|=(1<<9) if neg else 0;mask|=(1<<10) if known else 1<<11;mask|=sum(1<<(12+i) for i,s in enumerate(STATS[:8]) if s in grad)
 aliases={'HP':'health life','MP':'mana magic','Stamina':'stamina','STR':'strength','INT':'intelligence','DEX':'dexterity','WILL':'willpower','LUCK':'luck','Defense':'defense'}
 search=' '.join(sorted(pos|neg|grad))+' '+('penalty negative' if neg else '')+' '+('reported effects' if known else 'unknown effects')+' '+' '.join(aliases.get(s,'') for s in sorted(pos|neg|grad))+(' gradual' if grad else '')
 summary=(up+(' / '+down if down else '')) if up else down or ('Partial effects' if known else 'Effects unknown')
 return summary,'\r\n'.join(lines),search,mask,up or 'No positive value reported',down or 'No negative value reported'
