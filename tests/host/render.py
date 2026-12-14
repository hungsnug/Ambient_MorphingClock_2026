import sys
from PIL import Image, ImageDraw, ImageFilter
S=10  # pixels per LED
def frame_img(bright, data):
    img=Image.new('RGB',(64*S+20,32*S+20),(12,12,14)); d=ImageDraw.Draw(img)
    k=(bright/255)**0.45
    glow=Image.new('RGB',img.size,(0,0,0)); g=ImageDraw.Draw(glow)
    for i in range(2048):
        v=int(data[i*4:i*4+4],16); x,y=i%64,i//64
        r=((v>>11)&31)*255//31; gr=((v>>5)&63)*255//63; b=(v&31)*255//31
        cx,cy=10+x*S+S//2,10+y*S+S//2
        if v:
            c=(int(r*k),int(gr*k),int(b*k)); d.ellipse([cx-4,cy-4,cx+4,cy+4],fill=c); g.ellipse([cx-5,cy-5,cx+5,cy+5],fill=c)
        else: d.ellipse([cx-3,cy-3,cx+3,cy+3],fill=(28,28,32))
    glow=glow.filter(ImageFilter.GaussianBlur(5))
    return Image.blend(img, Image.composite(glow,img,glow.convert('L').point(lambda p: 255 if p>0 else 0)), 0.35) if False else Image.eval(Image.merge('RGB',[Image.eval(a,lambda p:p) for a in img.split()]),lambda p:p).__class__.blend(img,glow,0.0) if False else _add(img,glow)
def _add(a,b):
    from PIL import ImageChops
    return ImageChops.add(a, ImageChops.multiply(b, Image.new('RGB',b.size,(150,150,150))))
seqs={}
for line in open('frames.txt'):
    tag,br,data=line.split(); seqs.setdefault(tag,[]).append((int(br),data))
for tag,fr in seqs.items():
    imgs=[frame_img(b,d) for b,d in fr]
    if len(imgs)>1:
        dur=60 if tag in('timeup',) else 30
        imgs[0].save(f'img/{tag}.gif',save_all=True,append_images=imgs[1:],duration=dur*2,loop=0)  # 2x slow motion
        imgs[len(imgs)//2].save(f'img/{tag}_mid.png')
    imgs[-1].save(f'img/{tag}.png')
print({k:len(v) for k,v in seqs.items()})
