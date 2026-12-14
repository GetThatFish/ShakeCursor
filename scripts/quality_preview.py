from PIL import Image, ImageDraw
from pathlib import Path
canvas=Image.new('RGB',(760,480),'#ededed')
d=ImageDraw.Draw(canvas)
for x,label,name in [(20,'BEFORE: 48 -> 144','old'),(400,'AFTER: 128 -> 144','new')]:
    raw=Path(f'work/quality-{name}.bgra').read_bytes()
    # Win32 cursor pixels are premultiplied BGRA.
    data=bytearray(raw)
    for i in range(0,len(data),4):
        a=data[i+3]
        if a:
            for c in range(3): data[i+c]=min(255,round(data[i+c]*255/a))
    img=Image.frombytes('RGBA',(144,144),bytes(data),'raw','BGRA')
    d.text((x,15),label,fill='black')
    canvas.paste(img,(x+80,40),img)
    zoom=img.resize((288,288),Image.Resampling.NEAREST)
    canvas.paste(zoom,(x+20,185),zoom)
canvas.save('outputs/ShakeCursor/清晰度对比.png')
