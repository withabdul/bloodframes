import sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import newTable
from fontTools.ttLib.tables import otTables as ot
O=sys.argv[1]
def box(x0,y0,x1,y1):
    p=TTGlyphPen(None);p.moveTo((x0,y0));p.lineTo((x0,y1));p.lineTo((x1,y1));p.lineTo((x1,y0));p.closePath();return p.glyph()
def base(name,extra):
    names=['.notdef','space']+extra+['full','left','right']
    f=FontBuilder(1000,isTTF=True);f.setupGlyphOrder(names)
    f.setupCharacterMap({0x20:'space',**{0x41+i:n for i,n in enumerate(extra)}})
    g={n:TTGlyphPen(None).glyph() for n in names}
    g['full']=box(0,0,1000,1000);g['left']=box(0,0,500,1000);g['right']=box(500,0,1000,1000)
    f.setupGlyf(g);f.setupHorizontalMetrics({n:(1000,500 if n=='right' else 0) for n in names});f.setupHorizontalHeader(ascent=1000,descent=0)
    f.setupNameTable({'familyName':name,'styleName':'Regular'});f.setupOS2(sTypoAscender=1000,sTypoDescender=0);f.setupPost();return f
RED,GREEN,HALF=(1,0,0,1),(0,1,0,1),(0,0,1,.5)
f=base('Tiny Layers',['A']);f.setupCOLR({'A':[('left',0),('right',0xFFFF)]});f.setupCPAL([[RED,GREEN]]);f.save(O+'/tiny-colr0.ttf')
F=ot.PaintFormat
solid=lambda i,a=1.0:{'Format':F.PaintSolid,'PaletteIndex':i,'Alpha':a}
gl=lambda g,p:{'Format':F.PaintGlyph,'Glyph':g,'Paint':p}
comp=lambda m,s,b:{'Format':F.PaintComposite,'CompositeMode':m,'SourcePaint':s,'BackdropPaint':b}
line=lambda *s:{'Extend':'pad','ColorStop':[{'StopOffset':o,'PaletteIndex':i,'Alpha':1.0} for o,i in s]}
C={
'A':gl('full',{'Format':F.PaintLinearGradient,'ColorLine':line((0,0),(1,1)),'x0':0,'y0':0,'x1':1000,'y1':0,'x2':0,'y2':1000}),
'B':comp('src_in',gl('full',solid(0)),gl('left',solid(1))),
'C':comp('src_out',gl('full',solid(0)),gl('left',solid(1))),
'D':gl('full',{'Format':F.PaintSweepGradient,'ColorLine':line((0,0),(.5,0),(.5,1),(1,1)),'centerX':500,'centerY':500,'startAngle':0,'endAngle':360}),
'E':{'Format':F.PaintTransform,'Transform':(0,1,-1,0,1000,0),'Paint':gl('left',solid(0))},
'F':gl('full',{'Format':F.PaintRadialGradient,'ColorLine':line((0,0),(.5,0),(.5,1),(1,1)),'x0':500,'y0':500,'r0':0,'x1':500,'y1':500,'r1':1000}),
'G':comp('src_in',gl('full',solid(0)),solid(1,.5)),
'H':gl('full',solid(0xFFFF)),
}
f=base('Tiny Paint',list(C));f.setupCOLR(C,version=1);f.setupCPAL([[RED,GREEN]]);f.save(O+'/tiny-colr1.ttf')
f=base('Tiny Pictures',['A']);t=newTable('CBDT');t.data=bytes(4);f.font['CBDT']=t
from fontTools.ttLib.tables.DefaultTable import DefaultTable
d=DefaultTable('CBDT');d.data=bytes([0,3,0,0]);f.font['CBDT']=d;f.save(O+'/tiny-cbdt.ttf')
