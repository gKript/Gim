#!/usr/bin/env python3
"""
export_tr.py - writes the Transformer of train_tr.py as a .gktr file (read by gim_assistant in C++), and checks it by
reading it back. Also writes a reference of the logits for the C++ test.

File layout (little-endian; reals float32):
  magic      4 bytes  "GKTR"
  version    uint32   1
  V          uint32   vocabulary size
  D          uint32   model size
  L          uint32   number of layers
  HEADS      uint32   number of heads (D / HEADS is the head size)
  FF         uint32   size of the MLP hidden layer
  MAXLEN     uint32   longest sequence (positions)
  tensors    in the order of tensor_names(L): each one is rows uint32, cols uint32, then rows*cols float32 (row by
             row, the row of a Linear is the output). A vector has cols = 1.
  trailer    32 bytes SHA-256 of everything before it.

Usage:  python scripts/export_tr.py <run dir> <epoch>
Writes <run dir>/epoch_<n>.gktr and <run dir>/epoch_<n>_ref.txt (reference logits, see the C++ test).
"""
import hashlib
import os
import struct
import sys

import numpy as np
import torch
import sentencepiece as spm

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import train_tr  # the model
import train_v3 as data

MAGIC = b"GKTR"
VERSION = 1


def tensor_names(L):
    names = ["E", "P"]
    for l in range(L):
        names += ["l%d.ln1g" % l, "l%d.ln1b" % l,
                  "l%d.Wq" % l, "l%d.bq" % l, "l%d.Wk" % l, "l%d.bk" % l,
                  "l%d.Wv" % l, "l%d.bv" % l, "l%d.Wo" % l, "l%d.bo" % l,
                  "l%d.ln2g" % l, "l%d.ln2b" % l,
                  "l%d.W1" % l, "l%d.b1" % l, "l%d.W2" % l, "l%d.b2" % l]
    names += ["lnfg", "lnfb", "Wout", "bout"]
    return names


def tensors_of(model):
    """The tensors of the model, as float32 arrays, in the order of tensor_names."""
    s = {k: v.detach().cpu().numpy().astype(np.float32) for k, v in model.state_dict().items()}
    out = {"E": s["E.weight"], "P": s["P.weight"]}
    for l in range(len(model.blocks)):
        p = "blocks.%d." % l
        out["l%d.ln1g" % l] = s[p + "ln1.weight"]
        out["l%d.ln1b" % l] = s[p + "ln1.bias"]
        out["l%d.Wq" % l] = s[p + "Wq.weight"]
        out["l%d.bq" % l] = s[p + "Wq.bias"]
        out["l%d.Wk" % l] = s[p + "Wk.weight"]
        out["l%d.bk" % l] = s[p + "Wk.bias"]
        out["l%d.Wv" % l] = s[p + "Wv.weight"]
        out["l%d.bv" % l] = s[p + "Wv.bias"]
        out["l%d.Wo" % l] = s[p + "Wo.weight"]
        out["l%d.bo" % l] = s[p + "Wo.bias"]
        out["l%d.ln2g" % l] = s[p + "ln2.weight"]
        out["l%d.ln2b" % l] = s[p + "ln2.bias"]
        out["l%d.W1" % l] = s[p + "W1.weight"]
        out["l%d.b1" % l] = s[p + "W1.bias"]
        out["l%d.W2" % l] = s[p + "W2.weight"]
        out["l%d.b2" % l] = s[p + "W2.bias"]
    out["lnfg"] = s["ln_f.weight"]
    out["lnfb"] = s["ln_f.bias"]
    out["Wout"] = s["Wout.weight"]
    out["bout"] = s["Wout.bias"]
    return out


def write(path, cfg, tensors):
    body = bytearray()
    body += MAGIC + struct.pack("<IIIIIII", VERSION, cfg["vocab"], cfg["dim"], cfg["layers"],
                                cfg["heads"], cfg["ff"], cfg["maxlen"])
    for name in tensor_names(cfg["layers"]):
        a = tensors[name].astype("<f4")
        rows = a.shape[0]
        cols = a.shape[1] if a.ndim == 2 else 1
        body += struct.pack("<II", rows, cols)
        body += a.reshape(-1).tobytes()
    digest = hashlib.sha256(bytes(body)).digest()
    with open(path, "wb") as f:
        f.write(bytes(body) + digest)
    return len(body) + len(digest)


def read_back(path, cfg):
    data_bytes = open(path, "rb").read()
    body, digest = data_bytes[:-32], data_bytes[-32:]
    assert hashlib.sha256(body).digest() == digest, "SHA-256 does not match"
    assert body[:4] == MAGIC, "magic"
    version, V, D, L, H, FF, M = struct.unpack("<IIIIIII", body[4:32])
    assert version == VERSION, "version"
    assert (V, D, L, H, FF, M) == (cfg["vocab"], cfg["dim"], cfg["layers"], cfg["heads"], cfg["ff"], cfg["maxlen"])
    pos = 32
    out = {}
    for name in tensor_names(L):
        rows, cols = struct.unpack("<II", body[pos:pos + 8])
        pos += 8
        n = rows * cols
        a = np.frombuffer(body, dtype="<f4", count=n, offset=pos)
        out[name] = a.copy().reshape(rows, cols) if cols > 1 else a.copy()
        pos += 4 * n
    assert pos == len(body), "extra bytes"
    return out


def reference(model, sp, device, path):
    """The logits of the last position for a few prefixes, as the C++ test expects them."""
    cases = ["Ciao, come stai oggi?", "Qual è la capitale d'Italia?"]
    model.eval()
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for text in cases:
            ids = [data.BOS] + sp.encode(text) + [data.EOS]
            with torch.no_grad():
                inp = torch.tensor([ids], dtype=torch.long, device=device)
                tgt = torch.zeros_like(inp)
                pos = torch.arange(inp.shape[1], device=device)
                x = model.E(inp) + model.P(pos)[None, :, :]
                for blk in model.blocks:
                    x = blk(x)
                logits = model.Wout(model.ln_f(x))[0, -1].cpu().numpy()
            f.write("%s\t%s\n" % (text, " ".join(str(int(t)) for t in ids)))
            f.write(" ".join("%.6g" % v for v in logits) + "\n")


def main():
    run_dir, epoch = sys.argv[1], int(sys.argv[2])
    ck = torch.load(os.path.join(run_dir, "epoch_%d.pt" % epoch), map_location="cpu", weights_only=False)
    cfg = ck["config"]
    model = train_tr.TransformerLM(cfg["vocab"], cfg["dim"], cfg["layers"], cfg["heads"], cfg["ff"], cfg["maxlen"])
    model.load_state_dict(ck["model"])
    model.eval()
    tensors = tensors_of(model)
    out = os.path.join(run_dir, "epoch_%d.gktr" % epoch)
    size = write(out, cfg, tensors)
    back = read_back(out, cfg)
    for name in tensor_names(cfg["layers"]):
        assert np.array_equal(back[name].reshape(-1), tensors[name].reshape(-1)), "tensor %s differs" % name
    print("written %s: %d bytes, read back and equal to the checkpoint" % (out, size))
    sp = spm.SentencePieceProcessor(model_file=os.path.join(data.POOL, "corpus_v3", "spm_it_%d.model" % cfg["vocab"]))
    ref = os.path.join(run_dir, "epoch_%d_ref.txt" % epoch)
    reference(model, sp, "cpu", ref)
    print("written %s" % ref)


if __name__ == "__main__":
    main()
