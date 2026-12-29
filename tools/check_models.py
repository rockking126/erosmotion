#!/usr/bin/env python3
"""Check binary STL sizes and 3MF package geometry without external dependencies."""
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NS = {"m": "http://schemas.microsoft.com/3dmanufacturing/core/2015/02"}


def check_stl(path):
    data = path.read_bytes()
    if len(data) < 84:
        raise ValueError(f"{path}: missing binary STL header")
    count = struct.unpack_from("<I", data, 80)[0]
    if not count or len(data) != 84 + 50 * count:
        raise ValueError(f"{path}: invalid binary STL length")
    return count


def check_3mf(path):
    with zipfile.ZipFile(path) as archive:
        if archive.testzip():
            raise ValueError(f"{path}: damaged ZIP member")
        root = ET.fromstring(archive.read("3D/3dmodel.model"))
    meshes = root.findall(".//m:mesh", NS)
    if not meshes:
        raise ValueError(f"{path}: no meshes")
    for mesh in meshes:
        vertices = mesh.findall("m:vertices/m:vertex", NS)
        triangles = mesh.findall("m:triangles/m:triangle", NS)
        if not vertices or not triangles:
            raise ValueError(f"{path}: empty mesh")
        for tri in triangles:
            if any(not 0 <= int(tri.attrib[k]) < len(vertices) for k in ("v1", "v2", "v3")):
                raise ValueError(f"{path}: invalid vertex index")
    return len(meshes)


def main():
    for path in sorted(ROOT.rglob("*.stl")):
        print(f"{path.relative_to(ROOT)}: {check_stl(path)} triangles")
    for path in sorted(ROOT.rglob("*.3mf")):
        print(f"{path.relative_to(ROOT)}: {check_3mf(path)} meshes")
    print("File structure checks passed. Physical fit and strength are not checked.")


if __name__ == "__main__":
    main()
