"""Blender review board for the hooded Fordkeeper."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from pose_sheets import Sheet,BRASS,MINT,CREAM,RULE
from fordkeeper_hood import H_DIR as H,SCRATCH

def review():
    s=Sheet(2140,1228,H/'overview.png')
    s.title(58,60,'PRESSURE   /   SELECTED CHARACTER',29,BRASS,'consola')
    s.title(58,152,'The Fordkeeper',103)
    s.title(2082,62,'B.03    /    HOOD STUDY',28,MINT,'consola','RIGHT')
    s.title(2082,144,'River green wool over blackened steel',40,CREAM,'georgiai','RIGHT')
    s.rect(58,189,2024,2,RULE)
    y=218
    height=900
    left=round(height*1728/1664)
    mid=round(height*1350/1920)
    right=2024-left-mid-32
    x=58
    s.photo(H,'portrait',x,y,left)
    s.title(x,y+height+55,'01    /    WOOL HOOD AND FOLDED VISOR',27,BRASS,'consola')
    x+=left+16
    s.photo(H,'three',x,y,mid)
    s.title(x,y+height+55,'02    /    FULL FIGURE',27,BRASS,'consola')
    x+=mid+16
    h0=s.photo(H,'visor',x,y,right)
    h1=s.photo(H,'rear_hood',x,y+h0+16,right)
    y2=y+h0+16+h1
    s.rect(x,y2+26,right,2,RULE)
    s.title(x,y2+92,'A single crown seam',35,CREAM)
    s.title(x,y2+143,'and a turned hem',35,CREAM)
    s.title(x,y+height+55,'03   /   FRONT AND BACK',27,BRASS,'consola')
    if '--small' in sys.argv:
        s.path=SCRATCH/'sheet.png'
        s.sc.render.resolution_percentage=40
        s.sc.cycles.samples=12
    s.render()
if __name__=='__main__':review()
