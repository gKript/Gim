#!/usr/bin/env python3
"""
export_v3.py - writes the trained GRU (train_v3.py checkpoint) as the .gkgr file that gim_assistant reads, and the
subword vocabulary as a plain text file, so that the C++ side does not need SentencePiece.

  <run dir>/epoch_<n>.pt   ->  <run dir>/epoch_<n>.gkgr   (format of export_gru.py, checked by reading it back)
                           ->  <run dir>/vocab_<V>.txt    (one line per piece: id TAB score TAB piece, sentencepiece order)

The tensors are the ones of SYNC/FORMATO_PESI_GRU.md: Wz (H x D) with bias bz, Uz (H x H), and so on. The bias of
each gate is the bias of its input layer (train_v3.py has no separate bias on the state layer).

Usage (virtual environment with torch, numpy, sentencepiece):
    python scripts/export_v3.py <run dir> <epoch number>
"""
import os
import sys
import tempfile

import numpy as np
import torch
import sentencepiece as spm

HERE = os.path.dirname(os.path.abspath(__file__))
POOL = os.path.join(HERE, "..", "..", "Pool")
sys.path.insert(0, HERE)
import export_gru  # the writer and the checker of the .gkgr format


def weights_of(state):
    """Maps the state dict of train_v3.GRU to the names of the .gkgr format."""
    def w(name):
        return state[name + ".weight"].detach().cpu().numpy().astype(np.float32)

    def b(name):
        return state[name + ".bias"].detach().cpu().numpy().astype(np.float32)

    return {
        "E": state["E.weight"].detach().cpu().numpy().astype(np.float32),
        "Wz": w("Wz"), "Uz": w("Uz"), "bz": b("Wz"),
        "Wr": w("Wr"), "Ur": w("Ur"), "br": b("Wr"),
        "Wh": w("Wh"), "Uh": w("Uh"), "bh": b("Wh"),
        "Wo": w("Wo"), "bo": b("Wo"),
    }


def main():
    run_dir, epoch = sys.argv[1], int(sys.argv[2])
    ck_path = os.path.join(run_dir, "epoch_%d.pt" % epoch)
    ck = torch.load(ck_path, map_location="cpu", weights_only=False)
    cfg = ck["config"]
    tensors = weights_of(ck["model"])
    V, D = tensors["E"].shape
    H = tensors["bz"].shape[0]
    assert (V, D, H) == (cfg["vocab"], cfg["dim"], cfg["hidden"]), "config and tensors differ"

    # the writer of export_gru takes a .npz file: write one, then export it
    with tempfile.TemporaryDirectory() as tmp:
        npz = os.path.join(tmp, "weights.npz")
        np.savez(npz, **tensors)
        out_gkgr = os.path.join(run_dir, "epoch_%d.gkgr" % epoch)
        ev, ed, eh, size = export_gru.export(npz, out_gkgr)
        rv, rd, rh, back = export_gru.read_back(out_gkgr)
        assert (rv, rd, rh) == (V, D, H), "sizes differ after reading back"
        for name in export_gru.TENSORS:
            assert np.array_equal(tensors[name].reshape(-1), back[name].reshape(-1)), "tensor %s differs" % name
    print("written %s: %d bytes, V=%d D=%d H=%d, read back and equal to the checkpoint" % (out_gkgr, size, V, D, H))

    # the vocabulary: the sentencepiece model of this size, in plain text
    sp = spm.SentencePieceProcessor(model_file=os.path.join(POOL, "corpus_v3", "spm_it_%d.model" % V))
    vocab_path = os.path.join(run_dir, "vocab_%d.txt" % V)
    with open(vocab_path, "w", encoding="utf-8", newline="\n") as f:
        for i in range(sp.get_piece_size()):
            f.write("%d\t%.6f\t%s\n" % (i, sp.get_score(i), sp.id_to_piece(i)))
    print("written %s: %d pieces" % (vocab_path, sp.get_piece_size()))


if __name__ == "__main__":
    main()
