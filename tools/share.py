"""Build the prompt kit from a fresh synthetic input and an explicit file list."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from zipfile import ZIP_STORED, ZipFile
import sys

root = Path(__file__).resolve().parent.parent
build = root / "build"
docs = root / "docs"
package = build / "fitness-prompt-kit.zip"

with TemporaryDirectory(dir=build) as temp:
    sandbox = Path(temp)
    run([sys.executable, root / "tools" / "sample.py"], cwd=sandbox, check=True)
    run([build / "Render", sandbox / "build" / "synthetic.zip", sandbox, "render"],
        check=True)
    video, = sandbox.glob("*/*-1080p.mp4")
    sources = {
        "00-离线复制提示词.html": docs / "prompt.html",
        "01-完整提示词.txt": docs / "prompt.txt",
        "02-模拟分镜.jpg": docs / "storyboard.jpg",
        "03-模拟样片-静音.mp4": video,
        "04-三环动效-无字无声.mp4": sandbox / "plate.mp4",
        "05-无身体数据片头.mp4": sandbox / "intro.mp4",
        "LICENSE": root / "LICENSE",
    }
    for name in ["plate", "intro"]:
        run([build / "Assets", name, sandbox / (name + ".mp4")], check=True)
    with ZipFile(sandbox / "kit.zip", "w", compression=ZIP_STORED) as out:
        for name, source in sources.items():
            out.write(source, name)
    with ZipFile(sandbox / "kit.zip") as archive:
        if archive.testzip() is not None or set(archive.namelist()) != set(sources):
            raise RuntimeError("Share kit verification failed")
    (sandbox / "kit.zip").replace(package)
print(package)
