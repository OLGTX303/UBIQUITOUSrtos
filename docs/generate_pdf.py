from pathlib import Path
from xml.sax.saxutils import escape
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib.units import mm
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, PageBreak, Table, TableStyle
root=Path(r'D:\QNX\work\greenhouse_uwb_sil\docs')
source=(root/'report.md').read_text(encoding='utf-8')
out=root/'technical_report_draft.pdf'
ss=getSampleStyleSheet()
ss.add(ParagraphStyle(name='Cover',parent=ss['Title'],fontName='Helvetica-Bold',fontSize=25,leading=30,textColor=colors.HexColor('#17324D'),alignment=TA_CENTER,spaceAfter=18))
ss.add(ParagraphStyle(name='H1x',parent=ss['Heading1'],fontName='Helvetica-Bold',fontSize=16,leading=20,textColor=colors.HexColor('#17324D'),spaceAfter=10))
ss.add(ParagraphStyle(name='H2x',parent=ss['Heading2'],fontName='Helvetica-Bold',fontSize=11,leading=14,textColor=colors.HexColor('#168C8C'),spaceAfter=5))
ss.add(ParagraphStyle(name='Bx',parent=ss['BodyText'],fontName='Helvetica',fontSize=10.2,leading=14.4,spaceAfter=6,textColor=colors.HexColor('#202A33')))
ss.add(ParagraphStyle(name='Cellx',parent=ss['BodyText'],fontName='Helvetica',fontSize=8.0,leading=10.2))
ss.add(ParagraphStyle(name='CellHeadx',parent=ss['Cellx'],fontName='Helvetica-Bold',textColor=colors.white))
ss.add(ParagraphStyle(name='Smallx',parent=ss['BodyText'],fontName='Helvetica',fontSize=8.1,leading=10,spaceAfter=4))
def page(c,d):
 c.saveState();w,h=A4
 if d.page>1:
  c.setStrokeColor(colors.HexColor('#D6E0E8'));c.line(17*mm,h-14*mm,w-17*mm,h-14*mm)
  c.setFont('Helvetica',7.2);c.setFillColor(colors.HexColor('#52606D'));c.drawString(17*mm,9*mm,'Greenhouse UWB robot positioning | group review draft');c.drawRightString(w-17*mm,9*mm,str(d.page))
 c.restoreState()
def cell(x,style='Cellx'):return Paragraph(escape(x),ss[style])
story=[]
pages=source.split('---PAGE---')
for pi,raw in enumerate(pages):
 lines=[x.strip() for x in raw.strip().splitlines() if x.strip()]
 if not lines: continue
 i=0
 while i<len(lines):
  line=lines[i]
  if line.startswith('|'):
   block=[]
   while i<len(lines) and lines[i].startswith('|'):
    block.append([v.strip() for v in lines[i].strip('|').split('|')]);i+=1
   block=[r for r in block if not all(set(v)<=set('-: ') for v in r)]
   if block:
    width=(A4[0]-34*mm)/len(block[0]); rows=[]
    for ri,row in enumerate(block): rows.append([cell(v,'CellHeadx' if ri==0 else 'Cellx') for v in row])
    t=Table(rows,colWidths=[width]*len(block[0]),repeatRows=1)
    t.setStyle(TableStyle([('GRID',(0,0),(-1,-1),.35,colors.HexColor('#C7D3DD')),('BACKGROUND',(0,0),(-1,0),colors.HexColor('#17324D')),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,colors.HexColor('#EAF3F3')]),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),4),('RIGHTPADDING',(0,0),(-1,-1),4),('TOPPADDING',(0,0),(-1,-1),4),('BOTTOMPADDING',(0,0),(-1,-1),4)]))
    story += [Spacer(1,4),t,Spacer(1,7)]
   continue
  if line.startswith('# '):
   title=line[2:]
   style='Cover' if pi==0 else 'H1x'
   story.append(Paragraph(escape(title),ss[style]))
  elif line.startswith('## '): story.append(Paragraph(escape(line[3:]),ss['H2x']))
  elif line.startswith('- '): story.append(Paragraph('• '+escape(line[2:]),ss['Bx']))
  else: story.append(Paragraph(escape(line),ss['Bx']))
  i+=1
 if pi<len(pages)-1: story.append(PageBreak())
doc=SimpleDocTemplate(str(out),pagesize=A4,rightMargin=17*mm,leftMargin=17*mm,topMargin=20*mm,bottomMargin=17*mm,title='Real-Time Greenhouse Robot Positioning — QNX SIL',author='SCSE 3143 group draft')
doc.build(story,onFirstPage=page,onLaterPages=page)
print(out)

