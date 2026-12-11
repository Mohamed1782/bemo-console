import sys,os;sys.path.insert(0,'.')
import cadquery as cq, case as c, trimesh, numpy as np, vtk
from vtk.util.numpy_support import numpy_to_vtk
import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
from matplotlib.patches import Polygon
import tempfile;T=tempfile.mkdtemp()
parts={"back":c.back_shell(),"front":c.front_shell(),"bezel":c.bezel()}
ko=c.keepouts()
def mesh(s,n):
    f=f"{T}/{n}.stl";cq.exporters.export(s,f,tolerance=0.02,angularTolerance=0.15);return trimesh.load(f)
M={k:mesh(v,k) for k,v in parts.items()};K={k:mesh(v,"ko_"+k) for k,v in ko.items()}
COL={"back":(0.93,0.93,0.9),"front":(0.12,0.72,0.62),"bezel":(0.1,0.52,0.46),
     "board":(0.1,0.45,0.2),"caps":(0.85,0.2,0.2),"display":(0.1,0.1,0.15),"battery":(0.95,0.75,0.1),"charger":(0.2,0.6,0.3),"buzzers":(0.1,0.1,0.1)}
def actor(m,col,opa=1.0,shift=(0,0,0)):
    pts=vtk.vtkPoints();pts.SetData(numpy_to_vtk(m.vertices.astype(float)))
    cells=vtk.vtkCellArray()
    for f in m.faces: cells.InsertNextCell(3,[int(i) for i in f])
    pd=vtk.vtkPolyData();pd.SetPoints(pts);pd.SetPolys(cells)
    n=vtk.vtkPolyDataNormals();n.SetInputData(pd);n.SetFeatureAngle(35);n.SplittingOn();n.Update()
    mp=vtk.vtkPolyDataMapper();mp.SetInputConnection(n.GetOutputPort())
    a=vtk.vtkActor();a.SetMapper(mp);p=a.GetProperty();p.SetColor(*col);p.SetOpacity(opa);p.SetSpecular(0.25);p.SetAmbient(0.25);p.SetDiffuse(0.8)
    a.SetPosition(*shift);return a
def shot(items,fn,az,el,size=(1400,1000),zoom=1.0):
    r=vtk.vtkRenderer();r.SetBackground(0.97,0.97,0.98)
    for it in items:r.AddActor(it)
    w=vtk.vtkRenderWindow();w.SetOffScreenRendering(1);w.AddRenderer(r);w.SetSize(*size);w.SetMultiSamples(8)
    cam=r.GetActiveCamera();r.ResetCamera();cam.Azimuth(az);cam.Elevation(el);cam.OrthogonalizeViewUp();r.ResetCamera();cam.Zoom(zoom)
    l=vtk.vtkLight();l.SetLightTypeToHeadlight();r.AddLight(l)
    w.Render();im=vtk.vtkWindowToImageFilter();im.SetInput(w);im.Update()
    wr=vtk.vtkPNGWriter();wr.SetFileName(fn);wr.SetInputConnection(im.GetOutputPort());wr.Write()
def shot_cam(items,fn,pos,fp,up,size=(1400,1000),par=None):
    r=vtk.vtkRenderer();r.SetBackground(0.97,0.97,0.98)
    for it in items:r.AddActor(it)
    w=vtk.vtkRenderWindow();w.SetOffScreenRendering(1);w.AddRenderer(r);w.SetSize(*size);w.SetMultiSamples(8)
    cam=r.GetActiveCamera();cam.SetPosition(*pos);cam.SetFocalPoint(*fp);cam.SetViewUp(*up)
    if par: cam.ParallelProjectionOn();cam.SetParallelScale(par)
    r.ResetCameraClippingRange();w.Render();im=vtk.vtkWindowToImageFilter();im.SetInput(w);im.Update()
    wr=vtk.vtkPNGWriter();wr.SetFileName(fn);wr.SetInputConnection(im.GetOutputPort());wr.Write()
# 1 assembled (with the board, display, caps, battery inside shown by x-ray later)
A=[actor(M[k],COL[k]) for k in M]
shot_cam(A,"preview/assembled_front.png",(-110,-190,170),(0,0,10),(0,0,1))
shot_cam(A,"preview/assembled_back.png",(110,190,-120),(0,0,10),(0,0,1))
# 2 exploded
EX=[actor(M["back"],COL["back"],shift=(0,0,-22)),actor(M["front"],COL["front"],shift=(0,0,18)),actor(M["bezel"],COL["bezel"],shift=(0,0,46))]
shot_cam(EX,"preview/exploded.png",(-170,-230,170),(0,0,22),(0,0,1))
# 3 x-ray of electronics in the closed case (front shell translucent)
X=[actor(M["front"],COL["front"],0.28),actor(M["back"],COL["back"],0.28),actor(M["bezel"],COL["bezel"],0.35)]+[actor(K[k],COL[k]) for k in K]
shot_cam(X,"preview/xray_fit.png",(-90,-150,190),(0,0,10),(0,0,1))
# 4 sections with matplotlib
def section(plane_o,plane_n,fn,hax,title,span):
    fig,ax=plt.subplots(figsize=(11,4.6),dpi=130)
    def draw(m,fc,alpha=1,ec='k',lw=0.6):
        s=m.section(plane_origin=plane_o,plane_normal=plane_n)
        if s is None:return
        p2,T=s.to_2D(to_2D=trimesh.geometry.plane_transform(plane_o,plane_n)) if False else (None,None)
        # project manually: horizontal axis hax (0=x,1=y), vertical = z
        for e in s.entities:
            pts=s.vertices[e.points]
            ax.add_patch(Polygon(np.c_[pts[:,hax],pts[:,2]],closed=True,fc=fc,ec=ec,lw=lw,alpha=alpha))
    for k in ("board","battery","charger","display","caps","buzzers"):
        draw(K[k],COL[k],0.85)
    for k in ("back","front","bezel"): draw(M[k],COL[k],0.55)
    ax.set_xlim(*span);ax.set_ylim(-1,c.Z_BEZ_TOP+3);ax.set_aspect('equal');ax.grid(alpha=.25)
    for z,l in ((c.Z_BB,"board bottom"),(c.Z_BT,"board top"),(c.Z_S,"split"),(c.Z_FACE,"face"),(c.Z_BEZ_TOP,"bezel top")):
        ax.axhline(z,color='#e11d48',lw=.6,ls='--');ax.text(span[1]-1,z+0.3,f"{l} z={z:.1f}",ha='right',fontsize=7,color='#e11d48')
    ax.set_title(title,fontsize=10);ax.set_xlabel("mm");fig.tight_layout();fig.savefig(fn);plt.close(fig)
# section through the display centre (plane x = display centre) -> axis y
dx=c.P(*c.DISP_C)[0]
section((dx,0,0),(1,0,0),"preview/section_display.png",1,f"Section through the display (x = {dx:.2f} mm), left = bottom of the console",(-55,55))
ddy=c.P(*c.DPAD_C)[1]
section((0,ddy,0),(0,1,0),"preview/section_dpad.png",0,f"Section through the D-pad row (y = {ddy:.2f} mm)",(-45,45))
print("ok")
