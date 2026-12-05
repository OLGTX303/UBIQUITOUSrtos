const fs = require('fs');
const path = require('path');
const {
  Document, Packer, Paragraph, TextRun, Table, TableRow, TableCell,
  Header, Footer, AlignmentType, LevelFormat, WidthType, BorderStyle,
  ShadingType, PageBreak, HeadingLevel, PageNumber, ExternalHyperlink
} = require('docx');

const root = path.resolve(__dirname, '..');
const source = fs.readFileSync(path.join(__dirname, 'report.md'), 'utf8');
const chunks = source.split('---PAGE---').filter(chunk => chunk.trim());
const children = [];
const NAVY = '17324D', TEAL = '168C8C', INK = '202A33', MUTED = '52606D';
const PAGE_WIDTH = 11906, PAGE_HEIGHT = 16838;
const MARGIN_LR = 964;
const CONTENT_WIDTH = PAGE_WIDTH - 2 * MARGIN_LR;

function inlineRuns(text, opts = {}) {
  const out = [];
  const re = /\[([^\]]+)\]\((https?:\/\/[^)]+)\)|\*\*([^*]+)\*\*|\*([^*]+)\*|`([^`]+)`/g;
  let cursor = 0, m;
  while ((m = re.exec(text))) {
    if (m.index > cursor) out.push(new TextRun({text: text.slice(cursor, m.index), ...opts}));
    if (m[1]) out.push(new ExternalHyperlink({link: m[2], children: [new TextRun({text: m[1], style: 'Hyperlink'})]}));
    else if (m[3]) out.push(new TextRun({text: m[3], bold: true, ...opts}));
    else if (m[4]) out.push(new TextRun({text: m[4], italics: true, ...opts}));
    else if (m[5]) out.push(new TextRun({text: m[5], font: 'Consolas', ...opts}));
    cursor = re.lastIndex;
  }
  if (cursor < text.length) out.push(new TextRun({text: text.slice(cursor), ...opts}));
  return out.length ? out : [new TextRun({text: '', ...opts})];
}
function para(text, extra = {}) {
  return new Paragraph({
    spacing: {after: 115, line: 286},
    widowControl: true,
    children: inlineRuns(text, {font: 'Arial', size: 20, color: INK}),
    ...extra
  });
}
function isSepRow(line) { return /^\|?[\s|:-]+\|?$/.test(line) && line.includes('-'); }
function cells(line) { return line.trim().replace(/^\|/, '').replace(/\|$/, '').split('|').map(x => x.trim()); }
function addTable(rows) {
  const data = rows.filter(r => !isSepRow(r)).map(cells);
  if (!data.length) return;
  const n = Math.max(...data.map(r => r.length));
  const widths = Array(n).fill(Math.floor(CONTENT_WIDTH / n));
  widths[n-1] += CONTENT_WIDTH - widths.reduce((a,b) => a+b, 0);
  const border = {style: BorderStyle.SINGLE, size: 1, color: 'C7D3DD'};
  const borders = {top:border,bottom:border,left:border,right:border,insideHorizontal:border,insideVertical:border};
  const tableRows = data.map((row,ri) => new TableRow({
    tableHeader: ri === 0,
    cantSplit: true,
    children: widths.map((w,ci) => new TableCell({
      width: {size:w,type:WidthType.DXA},
      borders,
      margins: {top:65,bottom:65,left:75,right:75},
      shading: ri === 0 ? {fill:NAVY,type:ShadingType.CLEAR} : undefined,
      children: [new Paragraph({spacing:{after:0,line:230},children:inlineRuns(row[ci] || '',{font:'Arial',size:ri===0?15:14,bold:ri===0,color:ri===0?'FFFFFF':INK})})]
    }))
  }));
  children.push(new Table({
    width:{size:CONTENT_WIDTH,type:WidthType.DXA}, columnWidths:widths, rows:tableRows,
    borders, layout:'fixed'
  }));
  children.push(new Paragraph({spacing:{after:100},children:[new TextRun('')]}));
}

chunks.forEach((raw, pageIndex) => {
  const lines = raw.split(/\r?\n/);
  let pending = [];
  const flush = () => {
    const text = pending.join(' ').replace(/\s+/g,' ').trim();
    if (text) children.push(para(text));
    pending = [];
  };
  for (let i=0;i<lines.length;i++) {
    const line = lines[i].trim();
    if (!line) { flush(); continue; }
    if (line.startsWith('|')) {
      flush(); const tableLines=[];
      while (i<lines.length && lines[i].trim().startsWith('|')) tableLines.push(lines[i++].trim());
      i--; addTable(tableLines); continue;
    }
    if (/^#{1,3}\s/.test(line)) {
      flush(); const level=(line.match(/^#+/)[0].length); const text=line.replace(/^#+\s*/,'');
      if (pageIndex===0 && level===1) {
        children.push(new Paragraph({alignment:AlignmentType.CENTER,spacing:{before:420,after:220},children:inlineRuns(text,{font:'Arial',size:22,bold:true,color:TEAL})}));
      } else if (pageIndex===0 && level===2 && children.length < 3) {
        children.push(new Paragraph({alignment:AlignmentType.CENTER,spacing:{before:160,after:320},children:inlineRuns(text,{font:'Arial',size:40,bold:true,color:NAVY})}));
      } else if (pageIndex===0 && level===3) {
        children.push(new Paragraph({alignment:AlignmentType.CENTER,spacing:{after:300},children:inlineRuns(text,{font:'Arial',size:24,color:MUTED})}));
      } else {
        children.push(new Paragraph({heading:level===1?HeadingLevel.HEADING_1:level===2?HeadingLevel.HEADING_2:HeadingLevel.HEADING_3,keepNext:true,children:inlineRuns(text,{font:'Arial',bold:true,color:level===1?NAVY:TEAL})}));
      }
      continue;
    }
    if (/^[-*]\s+/.test(line)) {
      flush(); children.push(new Paragraph({numbering:{reference:'bullets',level:0},spacing:{after:75,line:270},children:inlineRuns(line.replace(/^[-*]\s+/,''),{font:'Arial',size:20,color:INK})})); continue;
    }
    const ordered=line.match(/^\d+[.)]\s+(.*)$/);
    if (ordered) {
      flush(); children.push(new Paragraph({numbering:{reference:'numbers',level:0},spacing:{after:75,line:270},children:inlineRuns(ordered[1],{font:'Arial',size:20,color:INK})})); continue;
    }
    if (/^---+$/.test(line)) { flush(); continue; }
    pending.push(line);
  }
  flush();
  if (pageIndex < chunks.length-1) children.push(new Paragraph({children:[new PageBreak()]}));
});

const header = new Header({children:[new Paragraph({
  border:{bottom:{style:BorderStyle.SINGLE,size:4,color:'D6E0E8',space:5}},
  tabStops:[{type:'right',position:9978}],
  children:[new TextRun({text:'SCSE 3143  |  UBIQUITOUS COMPUTING',font:'Arial',size:16,bold:true,color:NAVY}),new TextRun({text:'\tGREENHOUSE UWB • QNX SIL',font:'Arial',size:15,color:MUTED})]
})]});
const footer = new Footer({children:[new Paragraph({
  border:{top:{style:BorderStyle.SINGLE,size:4,color:'D6E0E8',space:5}},
  alignment:AlignmentType.RIGHT,
  children:[new TextRun({text:'Group review draft  •  Page ',font:'Arial',size:15,color:MUTED}),new TextRun({children:[PageNumber.CURRENT],font:'Arial',size:15,color:MUTED})]
})]});

const doc = new Document({
  creator:'SCSE 3143 project group',
  title:'Real-Time Greenhouse Robot Positioning — QNX SIL',
  subject:'UWB greenhouse robot localization and QNX Neutrino SIL concurrency study',
  description:'Word version of the technical report group review draft.',
  styles:{
    default:{document:{run:{font:'Arial',size:20,color:INK},paragraph:{spacing:{after:115,line:286}}}},
    paragraphStyles:[
      {id:'Heading1',name:'Heading 1',basedOn:'Normal',next:'Normal',quickFormat:true,run:{font:'Arial',size:30,bold:true,color:NAVY},paragraph:{spacing:{before:240,after:135},outlineLevel:0,keepNext:true}},
      {id:'Heading2',name:'Heading 2',basedOn:'Normal',next:'Normal',quickFormat:true,run:{font:'Arial',size:23,bold:true,color:TEAL},paragraph:{spacing:{before:170,after:95},outlineLevel:1,keepNext:true}},
      {id:'Heading3',name:'Heading 3',basedOn:'Normal',next:'Normal',quickFormat:true,run:{font:'Arial',size:21,bold:true,color:TEAL},paragraph:{spacing:{before:130,after:80},outlineLevel:2,keepNext:true}}
    ],
  },
  numbering:{config:[
    {reference:'bullets',levels:[{level:0,format:LevelFormat.BULLET,text:'•',alignment:AlignmentType.LEFT,style:{paragraph:{indent:{left:650,hanging:300}}}}]},
    {reference:'numbers',levels:[{level:0,format:LevelFormat.DECIMAL,text:'%1.',alignment:AlignmentType.LEFT,style:{paragraph:{indent:{left:650,hanging:300}}}}]},
  ]},
  sections:[{
    properties:{
      page:{size:{width:PAGE_WIDTH,height:PAGE_HEIGHT},margin:{top:1050,right:MARGIN_LR,bottom:1000,left:MARGIN_LR}},
      titlePage:true,
    },
    headers:{default:header},footers:{default:footer},children
  }]
});
Packer.toBuffer(doc).then(buf=>{
  const out=path.join(__dirname,'technical_report_draft.docx');
  fs.writeFileSync(out,buf);
  console.log(out,buf.length,'bytes');
}).catch(e=>{console.error(e);process.exit(1);});

