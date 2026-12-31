"""Pack our own silent, contiguous AVC tracks as local script data for file:// use."""
from base64 import b64encode
import json
from pathlib import Path
from struct import unpack_from
import sys

def encode(file, count):
    b = file.read_bytes()

    def word(offset):
        return unpack_from(">I", b, offset)[0]

    def table(tag, skip):
        off = b.rindex(tag) + skip
        return list(unpack_from(f">{word(off)}I", b, off + 4))

    sizes = table(b"stsz", 12)
    keys = [i - 1 for i in table(b"stss", 8)]
    start = table(b"stco", 8)[0]
    end = start + sum(sizes)
    avcc = b.rindex(b"avcC")
    config = b[avcc+4:avcc+word(avcc-4)-4]
    if (len(sizes) != count or not keys or keys[0] != 0 or b"soun" in b[end:]
            or b"ctts" in b[end:] or end != b.rindex(b"moov")-4):
        raise ValueError("Expected one silent track in decode order")
    return dict(sizes=sizes, keys=keys, config=list(config)), b[start:end]


def main(folder, dest):
    dest.mkdir(exist_ok=True, parents=True)
    info, payload = {}, bytearray()
    for name, count in [('plate', 2352), ('intro', 505)]:
        info[name], data = encode(folder / (name + '.mp4'), count)
        info[name]['offset'] = len(payload)
        payload.extend(data)
    step = 576000
    parts = []
    for start in range(0, len(payload), step):
        filename = f'part{len(parts):02d}.js'
        chunk = b64encode(payload[start:start+step]).decode('ascii')
        (dest / filename).write_text('motionParts.push("' + chunk + '");\n')
        parts.append(filename)
    info.update(parts=parts, length=len(payload))
    (dest / 'tracks.js').write_text('const motionTracks = ' + json.dumps(info) + ';\n')
    print(len(parts), 'parts,', len(payload), 'AVC bytes')


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
