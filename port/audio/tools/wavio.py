import struct
import numpy as np


def write_wav_f32(path, pcm, rate):
    """pcm: (channels, n) float32."""
    ch, n = pcm.shape
    data = np.ascontiguousarray(pcm.T.astype('<f4')).tobytes()
    with open(path, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVE')
        f.write(b'fmt ' + struct.pack('<IHHIIHH', 16, 3, ch, rate, rate * ch * 4, ch * 4, 32))
        f.write(b'data' + struct.pack('<I', len(data)) + data)


def read_wav_f32(path):
    with open(path, 'rb') as f:
        b = f.read()
    p = 12; fmt = None
    while p < len(b):
        cid, sz = b[p:p + 4], struct.unpack_from('<I', b, p + 4)[0]
        if cid == b'fmt ':
            fmt = struct.unpack_from('<HHIIHH', b, p + 8)
        elif cid == b'data':
            tag, ch, rate = fmt[0], fmt[1], fmt[2]
            raw = b[p + 8:p + 8 + sz]
            a = np.frombuffer(raw, '<f4' if tag == 3 else '<i2').reshape(-1, ch).T
            return (a.astype(np.float32) / (1 if tag == 3 else 32768.0)), rate
        p += 8 + sz + (sz & 1)
    raise ValueError('no data')
