#!/usr/bin/env python3
"""Extract selected historical 3MF meshes as individual static-fit STL files."""
from pathlib import Path
import math
import struct
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NS = {"m": "http://schemas.microsoft.com/3dmanufacturing/core/2015/02"}
SELECTION = {
    "V011_01_Frame_and_Hoods.3mf": ("03_Encoder_Hood_",),
    "V012_Plate02.3mf": ("02_Shroud_", "04_Carrier_", "05_Yoke", "06_OpenSleeve", "08_Belt_Jaw_"),
    "V015_Plate03.3mf": ("A_PCD22_PIN48_R_STATIC", "B_MAG52_", "D_IDLER_", "E_SHIM_"),
}


def write_stl(path, vertices, triangles):
    """Preserve the plate orientation and translate each mesh to the origin."""
    low = [min(v[i] for v in vertices) for i in range(3)]
    points = [tuple(v[i] - low[i] for i in range(3)) for v in vertices]
    with path.open("wb") as out:
        out.write(b"Historical static fit mesh".ljust(80, b" "))
        out.write(struct.pack("<I", len(triangles)))
        for tri in triangles:
            a, b, c = (points[i] for i in tri)
            u = [b[i] - a[i] for i in range(3)]
            v = [c[i] - a[i] for i in range(3)]
            normal = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
            length = math.sqrt(sum(n*n for n in normal))
            normal = tuple(n/length for n in normal) if length else (0., 0., 0.)
            out.write(struct.pack("<12fH", *normal, *a, *b, *c, 0))


def main():
    target = ROOT / "models" / "reference"
    target.mkdir(parents=True, exist_ok=True)
    for plate, prefixes in SELECTION.items():
        with zipfile.ZipFile(ROOT / "archive" / "plates" / plate) as archive:
            model = ET.fromstring(archive.read("3D/3dmodel.model"))
        for obj in model.findall(".//m:object", NS):
            name = obj.get("name", "")
            if not name.startswith(prefixes):
                continue
            vertices = [tuple(float(v.attrib[k]) for k in ("x", "y", "z"))
                        for v in obj.findall(".//m:vertex", NS)]
            triangles = [tuple(int(t.attrib[k]) for k in ("v1", "v2", "v3"))
                         for t in obj.findall(".//m:triangle", NS)]
            if not vertices or not triangles:
                raise ValueError(f"Empty mesh: {name}")
            dest = target / f"{plate.split('_')[0]}_{name}.stl"
            write_stl(dest, vertices, triangles)
            print(dest.relative_to(ROOT))


if __name__ == "__main__":
    main()
