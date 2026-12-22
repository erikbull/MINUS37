"""Restore the split Warehouse mesh for a fresh checkout."""
from pathlib import Path
import hashlib
import tempfile

root = Path(__file__).resolve().parents[1]
name = 'Ind_Fac_Container_Drum_Metal_Worn_01'
target = root / 'Content/Scene_Warehouse/Assets/MS/3D' / name / ('SM_' + name + '.uasset')
parts = root / 'Art/Warehouse'
if not target.exists():
    data = b''.join((parts / f'drum.part{i}').read_bytes() for i in range(2))
    if hashlib.sha256(data).hexdigest() != (parts / 'drum.sha256').read_text().strip():
        raise ValueError('Damaged Warehouse drum parts')
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as tmp:
        tmp.write(data)
    Path(tmp.name).rename(target)
