"""Verify the gallery, review board, part list, fitted Blender file and every linked PNG."""
from pathlib import Path
import sys,re,json,struct
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from hood_views import CUTS
from fordkeeper_hood import H_DIR,H_FILE,MODEL
from verify_pose_galleries import verify,digest
import bpy
if __name__=='__main__':
    assert bpy.app.background
    data=json.loads((H_DIR/'fit.json').read_text(encoding='utf-8'))
    assert data['blend_sha256']==digest(H_FILE) and data['previous_sha256']==digest(MODEL)
    assert len(data['frames'])==16
    assert all(not item['hood']['contacts'] and not item['hood']['panel_self_intersections'] for item in data['frames'].values())
    for ref in re.findall(r'\]\(([^)]+)\)',(H_DIR/'README.md').read_text(encoding='utf-8')):
        assert (H_DIR/ref).is_file(),ref
    with (H_DIR/'overview.png').open('rb')as f:
        assert struct.unpack('>II',f.read(24)[16:24])==(2140,1228)
    verify(H_DIR,{k:spec[3]for k,spec in CUTS.items()})
    print('Hood and B.02 checksums match. All 16 frame reports and linked files present.')
