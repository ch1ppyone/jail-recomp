// Run from nativ/assets/jail. Package the ImageGen foreground for native launchers.
import AppKit
let here = URL(fileURLWithPath: FileManager.default.currentDirectoryPath)
let res = "../../../android/app/src/main/res/drawable-nodpi/"
let portrait = NSImage(contentsOf:here.appendingPathComponent("kaneki-source.png"))!
func color(_ hex:Int, _ alpha:Double=1) -> NSColor {
    NSColor(srgbRed:Double(hex>>16)/255,green:Double((hex>>8)&255)/255,blue:Double(hex&255)/255,alpha:alpha)
}
func render(_ size:Int,_ body:()->Void) -> NSBitmapImageRep {
    let bitmap=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:size,pixelsHigh:size,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:32)!
    NSGraphicsContext.saveGraphicsState()
    let ctx=NSGraphicsContext(bitmapImageRep:bitmap)!
    NSGraphicsContext.current=ctx
    ctx.imageInterpolation = .high
    let scale=Double(size)/1024
    ctx.cgContext.scaleBy(x:scale,y:scale)
    body()
    NSGraphicsContext.restoreGraphicsState()
    return bitmap
}
func save(_ image:NSBitmapImageRep,_ name:String) throws {
    try image.representation(using:.png,properties:[:])!.write(to:here.appendingPathComponent(name))
}
func drawPortrait(_ width:Double) {
    portrait.draw(in:NSRect(x:512-width*0.495,y:512-width*0.452,width:width,height:width),from:.zero,operation:.sourceOver,fraction:1)
}
func shape(_ w:Double, _ exponent:Double)->NSBezierPath {
    let p=NSBezierPath()
    func signed(_ x:Double)->Double { copysign(pow(abs(x),2/exponent),x) }
    for i in 0..<1200 {
        let t=Double(i)*Double.pi/600
        let point=NSPoint(x:512+signed(cos(t))*w/2,y:512+signed(sin(t))*w/2)
        if i==0 {p.move(to:point)} else {p.line(to:point)}
    }
    p.close()
    return p
}
func tile(_ w:Double,_ n:Double,_ mark:Double,_ shadow:Bool)->NSBitmapImageRep {
    render(2048){
        let p=w==1024 ? NSBezierPath(rect:NSRect(x:0,y:0,width:1024,height:1024)) : shape(w,n)
        if shadow {
            NSGraphicsContext.saveGraphicsState()
            let s=NSShadow()
            s.shadowColor=color(0,0.36)
            s.shadowBlurRadius=24
            s.shadowOffset=NSSize(width:0,height:-14)
            s.set()
            color(0x101018).setFill();p.fill()
            NSGraphicsContext.restoreGraphicsState()
        }
        p.addClip()
        NSGradient(colors:[color(0x146579),color(0x241e35),color(0x7b0826),color(0xec1635)])!.draw(in:p,angle:-18)
        let glow=NSGradient(starting:color(0xc00d27,0.42),ending:color(0x780620,0))!
        glow.draw(fromCenter:NSPoint(x:510,y:262),radius:0,toCenter:NSPoint(x:510,y:262),radius:w*0.43,options:[])
        if w<1024 {
            p.lineWidth=7;color(0xb9c5df,0.22).setStroke();p.stroke()
        }
        drawPortrait(mark)
    }
}
func scale(_ bitmap:NSBitmapImageRep,_ size:Int)->NSBitmapImageRep {
    let image=NSImage(cgImage:bitmap.cgImage!,size:NSSize(width:1024,height:1024))
    return render(size){image.draw(in:NSRect(x:0,y:0,width:1024,height:1024))}
}
let mac=tile(824,5.05,956,true),win=tile(936,5.25,1078,false)
try save(render(1024){drawPortrait(1188)},"JAIL.icon/Assets/Kaneki.png")
try save(scale(mac,1024),"icon-macos-1024.png")
try save(scale(mac,512),"icon-macos-512.png")
for n in [256,512,1024] { try save(scale(win,n),"icon-\(n).png") }
try save(scale(tile(1024,5,1188,false),512),"play-store.png")
try save(scale(tile(946,2,1100,false),512),res+"launcher_legacy.png")
let fg=render(432){drawPortrait(800)}
try save(fg,res+"launcher_foreground.png")
// A single-channel themed glyph preserves the pupil and the lid contours.
let mono=render(432){}
for y in 0..<432 {
    for x in 0..<432 {
        let off=y*fg.bytesPerRow+x*4
        let c=fg.bitmapData!.advanced(by:off),dst=mono.bitmapData!.advanced(by:off)
        let mask=UInt8(clamping:(Int(c[0])*2+Int(c[1])+Int(c[2]))/2 - 60)
        for k in 0...3 {dst[k]=mask}
    }
}
try save(mono,res+"launcher_monochrome.png")
let sizes=[16,20,24,28,30,32,36,40,44,48,60,64,72,80,96,128,256]
var header=Data(), payload=Data()
func put(_ n:Int,_ count:Int) {
    for i in 0..<count {header.append(UInt8(truncatingIfNeeded:n>>(i*8)))}
}
put(0,2);put(1,2);put(sizes.count,2)
for n in sizes {
    let png=scale(win,n).representation(using:.png,properties:[:])!
    put(n,1);put(n,1);put(0,2);put(1,2);put(32,2)
    put(png.count,4);put(6+16*sizes.count+payload.count,4)
    payload.append(png)
}
try (header+payload).write(to:here.appendingPathComponent("jail.ico"))
