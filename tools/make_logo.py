"""Делает kernel/logo_data.h из обведённого наброска логотипа."""
from PIL import Image, ImageDraw
def spline(p, steps=20):           # сглаживание; первая точка (кончик) остаётся острой
    pts=[p[0]]+p+[p[0],p[0]]
    out=[]
    for i in range(1,len(pts)-2):
        p0,p1,p2,p3=pts[i-1:i+3]
        for s in range(steps):
            t=s/steps
            out.append(tuple(.5*(2*p1[k]+(p2[k]-p0[k])*t+(2*p0[k]-5*p1[k]+4*p2[k]-p3[k])*t*t+(3*p1[k]-p0[k]-3*p2[k]+p3[k])*t**3) for k in (0,1)))
    return out
big=[(448,1105),(427,1180),(394,1255),(360,1335),(342,1415),(354,1485),(392,1524),(422,1537),(474,1537),(504,1524),(542,1485),(554,1415),(536,1335),(502,1255),(469,1180)]
small=[(596,1120),(680,1162),(738,1225),(754,1285),(720,1325),(660,1344),(615,1315),(603,1250),(598,1180)]
def logo(n, color=True):
    S=n*16; x0,y0,side=300,1085,480
    tr=lambda p:[((x-x0)/side*S,(y-y0)/side*S) for x,y in p]
    mask=lambda poly:Image.new('L',(S,S)) if False else None
    def m(p):
        im=Image.new('L',(S,S)); ImageDraw.Draw(im).polygon(tr(spline(p)),fill=255)
        return im.resize((n,n),Image.BOX).point(lambda v:255 if v>127 else 0)
    out=Image.new('RGBA',(n,n)); w=max(1,round(n/32))
    for p in (big,small):
        a=m(p).load(); on=lambda x,y:0<=x<n and 0<=y<n and a[x,y]
        for y in range(n):
            for x in range(n):
                if on(x,y): out.putpixel((x,y),(75,0,190,255))
                elif any(on(x+i,y+j) for i in range(-w,w+1) for j in range(-w,w+1) if i*i+j*j<=w*w+1): out.putpixel((x,y),(16,8,40,255))
    d=ImageDraw.Draw(out)
    sh=lambda pts:d.line([((x-x0)/side*n,(y-y0)/side*n) for x,y in pts],fill=(179,157,255,255),width=w)
    sh([(382,1465),(374,1415),(381,1360),(399,1312)]); sh([(628,1260),(628,1205)])
    return out

def emit(n):
    im = logo(n); colors = {(16,8,40,255):1, (75,0,190,255):2, (179,157,255,255):3}
    rows = ['    ' + ','.join(str(colors.get(im.getpixel((x, y)), 0)) for x in range(n)) + ',' for y in range(n)]
    return 'static const uint8_t LOGO_%d[%d * %d] = {\n%s\n};\n' % (n, n, n, '\n'.join(rows))
head = '// Сгенерировано tools/make_logo.py: две капли по наброску автора\n#pragma once\n#include <stdint.h>\n\n'
head += 'static const uint32_t LOGO_COLORS[4] = {0, 0x100828, 0x4B00BE, 0xB39DFF};   // 0 = прозрачный\n\n'
open('kernel/logo_data.h', 'w').write(head + emit(48) + '\n' + emit(24))
