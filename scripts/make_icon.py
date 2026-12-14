from PIL import Image, ImageDraw
image = Image.new('RGBA', (256, 256))
draw = ImageDraw.Draw(image)
draw.rounded_rectangle((8, 8, 248, 248), radius=55, fill='#2366cf')
draw.polygon([(72, 45), (72, 201), (109, 168), (137, 218), (164, 203),
              (136, 155), (188, 155)], fill='white')
image.save('app.ico', sizes=[(16,16),(20,20),(24,24),(32,32),(48,48),(64,64),(256,256)])
