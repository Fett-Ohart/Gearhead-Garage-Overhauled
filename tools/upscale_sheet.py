from PIL import Image, ImageDraw, ImageFont
import os
crops=['workshop','signin','auction','title']
cols=[('Original (blocky 4x)',None),('Smooth 4x (plain)',None),('A: Photo (x4plus)','realesrgan-x4plus'),('B: Anime (x4plus-anime)','realesrgan-x4plus-anime'),('C: Anime video (animevideov3)','realesr-animevideov3')]
try: font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',22)
except: font=ImageFont.load_default()
W=420
rows=[]
for c in crops:
    o=Image.open(f'crops/{c}.png').convert('RGB')
    ims=[o.resize((o.width*4,o.height*4),Image.NEAREST),o.resize((o.width*4,o.height*4),Image.LANCZOS)]
    for _,m in cols[2:]: ims.append(Image.open(f'out/{m}/{c}.png').convert('RGB'))
    s=W/ims[0].width
    ims=[i.resize((W,int(i.height*s)),Image.LANCZOS) for i in ims]
    rows.append(ims)
pad=10;hdr=40
H=hdr+sum(r[0].height+pad for r in rows)
sheet=Image.new('RGB',(len(cols)*(W+pad)+pad,H+pad),(30,30,30))
d=ImageDraw.Draw(sheet)
for i,(t,_) in enumerate(cols): d.text((pad+i*(W+pad),10),t,fill=(240,240,240),font=font)
y=hdr
for r in rows:
    for i,im in enumerate(r): sheet.paste(im,(pad+i*(W+pad),y))
    y+=r[0].height+pad
sheet.save('/tmp/up/sheet.png')
print(sheet.size)
