"""Format the existing source-separated effect report as selectable Rich Edit RTF.
No new recipe data or inferred values. Color slots are supplied by the Win32 theme.
"""
import re

def escape(s):
    return s.replace('\\',r'\\').replace('{',r'\{').replace('}',r'\}')

def signed(s):
    # Color each signed number independently, even in ranges crossing zero.
    out=[]; p=0
    for m in re.finditer(r'(?<![A-Za-z0-9])[+-]\d+',s):
        out.append(escape(s[p:m.start()]).replace('..',r'\endash '))
        out.append(r'{\cf'+('1' if int(m[0])==0 else '3' if m[0][0]=='+' else '4')+r'\b '+escape(m[0])+'}')
        p=m.end()
    out.append(escape(s[p:]).replace('..',r'\endash '))
    return ''.join(out)

def paragraph(s,style='',color=1):
    return r'\pard\plain\f0\li180\ri180\sa70\fs22\cf'+str(color)+' '+style+s+r'\par'+'\n'

sections={
    'MABIPRO PLAYER REPORT':'MabiPro player report',
    'TEMPORARY STATS':'Temporary stats',
    'QUALITY COMPARISON':'Quality comparison',
    'SATIETY':'Satiety',
    'GRADUAL EFFECTS':'Gradual effects',
    'BODY CHANGES':'Body changes',
    'BUFF DURATION':'Buff duration',
}

def render_body(report):
    """Render the existing exact measurements, preserving all source distinctions."""
    lines=report.splitlines(); out=[]; i=0
    while i<len(lines):
        line=lines[i]; i+=1
        if not line:continue
        h,sep,sub=line.partition('  |  ')
        if h in sections:
            out.append(paragraph(escape(sections[h]),r'\sb180\sa55\b\fs26 ',1))
            if sep:out.append(paragraph(escape(sub),r'\fs19\sa100 ',2))
            continue
        if line.startswith('Stat') and ' star' in line and i<len(lines) and lines[i].strip().startswith('---'):
            stars=[line[15+j:15+j+13].strip() for j in range(0,len(line)-15,13)]
            assert stars and all(re.fullmatch(r'[1-5] star',s) for s in stars),line
            i+=1
            # Right-aligned, proportional-font tab stops; first column is the stat.
            step=min(2100, (7040-2600)//max(1,len(stars)-1))
            tabs=''.join(r'\tqr\tx'+str(2600+j*step) for j in range(len(stars)))
            def row(cells,header=False):
                contents=[escape(cells[0])] + [escape(c) if header else signed(c) for c in cells[1:]]
                style=tabs+r'\sa0\sb0\sl330\slmult0 '+(r'\b\fs20\brdrb\brdrs\brdrw10\brdrcf5\brsp20 ' if header else r'\fs22 ')
                return paragraph(r'\tab '.join(contents),style,2 if header else 1)
            out.append(row(['Stat']+stars,True))
            while i<len(lines) and lines[i]:
                rowline=lines[i]; cells=[rowline[:15].strip()]+[rowline[15+j*13:15+(j+1)*13].strip() for j in range(len(stars))]
                if len(rowline)!=15+13*len(stars) or not all(re.fullmatch(r'(?:[+-]\d+(?:\.\.[+-]\d+)?|—|-)',x) for x in cells[1:]):break
                out.append(row(cells));i+=1
            out.append(paragraph('',r'\fs8\sa60 '))
            continue
        # Make source captions quieter than measurements; reports stay intact.
        if line.startswith(('Classic archive ','Classic Taiwan guide','Classic Taiwan (','Later Taiwan reference','Later Japanese reference','Later Taiwan 5-star','Dated ')) and (':' not in line or line.startswith('Dated ')):
            out.append(paragraph(escape(line),r'\fs20\sa50 ',2))
        elif line.startswith(('Blank values are unknown','MabiPro duration unknown','MabiPro player guide excludes','Lower-quality numerical ranges:')):
            out.append(paragraph(signed(line),r'\fs20 ',2))
        else:out.append(paragraph(signed(line)))
    return ''.join(out)
