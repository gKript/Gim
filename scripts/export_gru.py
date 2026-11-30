"""Exports the weights of the GRU (npz from train_gru.py) to the binary format read by gim_assistant (C++).

File layout (all integers little-endian, all reals float32 little-endian):
  magic      4 bytes  "GKGR"
  version    uint32   1
  V          uint32   vocabulary size (rows of E and Wo)
  D          uint32   embedding size (columns of E, Wz, Wr, Wh)
  H          uint32   hidden size
  tensors    in the order of TENSORS: each one is  rows uint32, cols uint32, then rows*cols float32 (row by row).
             A bias is a vector: rows = its length, cols = 1.
  trailer    32 bytes SHA-256 of everything before it (checked by the C++ reader with gim_sha256_obj).

Usage:  python export_gru.py <epoch.npz> <out.gkgr>
The file is read back and compared with the npz, value by value, before the function returns.
"""
import hashlib, struct, sys
import numpy as np

MAGIC = b"GKGR"
VERSION = 1
TENSORS = ["E", "Wz", "Uz", "bz", "Wr", "Ur", "br", "Wh", "Uh", "bh", "Wo", "bo"]


def shape_of(name, p, V, D, H):
    a = p[name]
    return a.shape[0], (a.shape[1] if a.ndim == 2 else 1)


def export(npz_path, out_path):
    p = dict(np.load(npz_path))
    V, D = p["E"].shape
    H = p["bz"].shape[0]
    body = bytearray()
    body += MAGIC + struct.pack("<IIII", VERSION, V, D, H)
    for name in TENSORS:
        a = p[name].astype("<f4")
        rows, cols = (a.shape[0], a.shape[1]) if a.ndim == 2 else (a.shape[0], 1)
        body += struct.pack("<II", rows, cols)
        body += a.reshape(-1).tobytes()
    digest = hashlib.sha256(bytes(body)).digest()
    with open(out_path, "wb") as f:
        f.write(bytes(body) + digest)
    return V, D, H, len(body) + len(digest)


def read_back(path):
    """Reads a .gkgr file as the C++ reader does, and checks the trailer. Returns the tensors."""
    data = open(path, "rb").read()
    body, digest = data[:-32], data[-32:]
    assert hashlib.sha256(body).digest() == digest, "SHA-256 does not match"
    assert body[:4] == MAGIC, "magic"
    version, V, D, H = struct.unpack("<IIII", body[4:20])
    assert version == VERSION, "version"
    pos = 20
    out = {}
    for name in TENSORS:
        rows, cols = struct.unpack("<II", body[pos:pos + 8])
        pos += 8
        n = rows * cols
        a = np.frombuffer(body, dtype="<f4", count=n, offset=pos).reshape(rows, cols) if cols > 1 else \
            np.frombuffer(body, dtype="<f4", count=n, offset=pos).reshape(rows)
        out[name] = a.copy()
        pos += 4 * n
    assert pos == len(body), "extra bytes"
    return V, D, H, out


def main():
    npz_path, out_path = sys.argv[1], sys.argv[2]
    V, D, H, size = export(npz_path, out_path)
    rv, rd, rh, back = read_back(out_path)
    assert (rv, rd, rh) == (V, D, H), "sizes differ"
    orig = np.load(npz_path)
    for name in TENSORS:
        a = orig[name].astype(np.float32)
        b = back[name].reshape(a.shape)
        assert np.array_equal(a, b), "tensor %s differs" % name
    print("written %s: %d bytes, V=%d D=%d H=%d, %d tensors, read back and equal to the npz" %
          (out_path, size, V, D, H, len(TENSORS)))


if __name__ == "__main__":
    main()
