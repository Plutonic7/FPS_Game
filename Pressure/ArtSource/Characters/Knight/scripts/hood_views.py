"""Neutral studio views of the saved hooded Fordkeeper."""
from pathlib import Path
import argparse,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import fordkeeper_render as fr,fordkeeper_hood as h
fr.MODEL=h.H_FILE
fr.DIR=h.H_DIR
fr.DRAFT=h.SCRATCH
CUTS=fr.CUTS
CUTS.update({
 'portrait':(1,27,-4,(1728,1664),87,1.192,{'helm','hood','pauldron'},None),
 'helm':(1,-30,-2,(1750,1400),103,1.186,{'helm','hood'},None),
 'visor':(1,0,-4,(1728,1440),106,1.163,{'helm','hood'},None),
 'rear_hood':(1,159,6,(1728,1440),98,1.20,{'helm','hood'},None),
 'turn':(14,55,2,(1728,1440),97,1.204,{'helm','hood'},None)})
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--views',nargs='+',default=list(CUTS),choices=list(CUTS))
    p.add_argument('--scale',type=float,default=1.)
    p.add_argument('--samples',type=int,default=54)
    p.add_argument('--draft',action='store_true')
    p.add_argument('--resume',action='store_true')
    p.set_defaults(suffix='',original=False)
    fr.render(p.parse_args(sys.argv[sys.argv.index('--')+1:]if '--' in sys.argv else []))
