import sys;sys.path.insert(0,'.')
import cadquery as cq, case as c, trimesh, numpy as np, vtk, os
from vtk.util.numpy_support import numpy_to_vtk
from PIL import Image,ImageDraw,ImageFont
import tempfile;T=tempfile.mkdtemp()
def mesh(s,n):
    f=f"{T}/{n}.stl";cq.exporters.export(s,f,tolerance=0.02,angularTolerance=0.15);return trimesh.load(f)
shield={"back":mesh(c.back_shell(),"back"),"front":mesh(c.front_shell(),"front")}
small={"bezel":mesh(c.bezel(),"bezel")}
for k,v in c.inlay_parts().items(): small[k]=mesh(v.translate((0,0,c.Z_FACE-c.DECOR)),k)
# inlays were built at the origin of their own outline, so they are already in case x/y
def actor(m,col):
    pts=vtk.vtkPoints();pts.SetData(numpy_to_vtk(m.vertices.astype(float)))
    cells=vtk.vtkCellArray()
    for f in m.faces: cells.InsertNextCell(3,[int(i) for i in f])
    pd=vtk.vtkPolyData();pd.SetPoints(pts);pd.SetPolys(cells)
    n=vtk.vtkPolyDataNormals();n.SetInputData(pd);n.SetFeatureAngle(35);n.SplittingOn();n.Update()
    mp=vtk.vtkPolyDataMapper();mp.SetInputConnection(n.GetOutputPort())
    a=vtk.vtkActor();a.SetMapper(mp);p=a.GetProperty();p.SetColor(*col);p.SetSpecular(0.18);p.SetAmbient(0.3);p.SetDiffuse(0.85);return a
def shot(items,fn,pos,fp,up,size=(900,760)):
    r=vtk.vtkRenderer();r.SetBackground(0.965,0.97,0.98)
    for it in items:r.AddActor(it)
    w=vtk.vtkRenderWindow();w.SetOffScreenRendering(1);w.AddRenderer(r);w.SetSize(*size);w.SetMultiSamples(8)
    cam=r.GetActiveCamera();cam.SetPosition(*pos);cam.SetFocalPoint(*fp);cam.SetViewUp(*up);r.ResetCameraClippingRange()
    l=vtk.vtkLight();l.SetLightTypeToHeadlight();r.AddLight(l)
    w.Render();im=vtk.vtkWindowToImageFilter();im.SetInput(w);im.Update()
    wr=vtk.vtkPNGWriter();wr.SetFileName(fn);wr.SetInputConnection(im.GetOutputPort());wr.Write()
COMBOS=[("1  Classic BMO","MINT GREEN","OIL GREEN",(0.55,0.88,0.72),(0.10,0.33,0.36)),
        ("2  Retro Famicom","BONE WHITE","RED",(0.90,0.88,0.82),(0.84,0.09,0.17)),
        ("3  Night arcade","BLACK","CYAN",(0.10,0.10,0.12),(0.04,0.66,0.76))]
f=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",26);f2=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",20)
W,H=900,760;sheet=Image.new("RGB",(W*3,H*2+110),(246,247,250));d=ImageDraw.Draw(sheet)
for i,(name,s,sm,cs,cm) in enumerate(COMBOS):
    A=[actor(m,cs) for m in shield.values()]+[actor(m,cm) for m in small.values()]
    shot(A,f"{T}/p{i}a.png",(-95,-165,150),(0,2,14),(0,0,1))
    shot(A,f"{T}/p{i}b.png",(0,-4,260),(0,-4,14),(0,1,0))
    for j in (0,1): sheet.paste(Image.open(f"{T}/p{i}{'ab'[j]}.png"),(i*W,110+j*H))
    d.text((i*W+30,18),name,fill=(15,23,42),font=f)
    d.rectangle([i*W+30,62,i*W+58,90],fill=tuple(int(x*255) for x in cs),outline=(60,60,60));d.text((i*W+68,62),"Shield: "+s,fill=(60,70,90),font=f2)
    d.rectangle([i*W+400,62,i*W+428,90],fill=tuple(int(x*255) for x in cm),outline=(60,60,60));d.text((i*W+438,62),"Small: "+sm,fill=(60,70,90),font=f2)
sheet.save("preview/color_combos.png");print(sheet.size)
