#!/usr/bin/env python3
"""Build the Chinese print manuals with Pandoc and LibreOffice."""

from pathlib import Path
import re
import subprocess
import tempfile
from urllib.parse import quote
from zipfile import ZipFile
import posixpath

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "output" / "pdf"
GITHUB = "https://github.com/rockking126/erosmotion/blob/main/"

FILTER = """
function Image(image)
  if image.src:match("Wiring") then
    image.attributes.width = "155mm"
  else
    image.attributes.width = "105mm"
  end
  return image
end
function Table(tbl)
  if #tbl.colspecs == 2 then
    tbl.colspecs = {{tbl.colspecs[1][1], 0.28}, {tbl.colspecs[2][1], 0.72}}
  end
  return tbl
end
"""


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def reference_document(destination):
    original = destination.with_name("original.odt")
    with original.open("wb") as output:
        run("pandoc", "--print-default-data-file", "reference.odt", stdout=output)
    with ZipFile(original) as source, ZipFile(destination, "w") as target:
        for entry in source.infolist():
            data = source.read(entry.filename)
            if entry.filename == "styles.xml":
                text = data.decode("utf-8")
                text = text.replace('fo:page-width="8.5in"', 'fo:page-width="8.2677in"')
                text = text.replace('fo:page-height="11in"', 'fo:page-height="11.6929in"')
                for side in ("top", "bottom", "left", "right"):
                    text = text.replace(f'fo:margin-{side}="1in"', f'fo:margin-{side}="0.75in"')
                for name, size, color in (("Heading_20_1", "22pt", "#18384D"),
                                          ("Heading_20_2", "15pt", "#00796F")):
                    pattern = rf'<style:style\b[^>]*style:name="{name}"[\s\S]*?</style:style>'

                    def heading(match):
                        block = match.group()
                        block = re.sub(r' (?:fo|style):font-(?:size|style)(?:-asian|-complex)?="[^"]*"', "", block)
                        block = block.replace("<style:text-properties ", (
                            f'<style:text-properties fo:font-size="{size}" '
                            f'style:font-size-asian="{size}" fo:color="{color}" '
                            'fo:font-style="normal" style:font-style-asian="normal" '
                        ))
                        return block

                    text = re.sub(pattern, heading, text, count=1)
                data = text.encode("utf-8")
            target.writestr(entry, data)


def portable_links(text):
    def replace(match):
        label, path = match.groups()
        if "://" in path or path.startswith("#"):
            return match.group()
        is_directory = path.endswith("/")
        path = posixpath.normpath(posixpath.join("docs", path))
        base = GITHUB.replace("/blob/", "/tree/") if is_directory else GITHUB
        return f"[{label}]({base}{quote(path)})"

    return re.sub(r"(?<!!)\[([^\]]+)\]\(([^)]+)\)", replace, text)


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="erosmotion-manuals-") as temporary:
        work = Path(temporary)
        reference = work / "reference.odt"
        reference_document(reference)
        lua = work / "layout.lua"
        lua.write_text(FILTER, encoding="utf-8")
        documents = []
        for name in ("assembly", "operation"):
            source = ROOT / "docs" / f"{name}.zh.md"
            markdown = work / f"{name}.md"
            markdown.write_text(portable_links(source.read_text(encoding="utf-8")), encoding="utf-8")
            odt = work / f"{name}.odt"
            run("pandoc", str(markdown), "--resource-path", str(ROOT / "docs"),
                "--reference-doc", str(reference), "--lua-filter", str(lua), "-o", str(odt))
            documents.append(str(odt))
        run("soffice", f"-env:UserInstallation={(work / 'profile').as_uri()}",
            "--headless", "--convert-to", "pdf", "--outdir", str(work), *documents)
        for name in ("assembly", "operation"):
            (OUTPUT / f"V019_{name}_zh-CN.pdf").write_bytes((work / f"{name}.pdf").read_bytes())


if __name__ == "__main__":
    main()
