#!/usr/bin/env python3
"""
vocab_v3.py - subword vocabulary (SentencePiece BPE) for the Italian dialogue corpus v3.

Reads Pool/corpus_v3/corpus_v3.jsonl (written by corpus_v3.py). The last HOLDOUT dialogues are kept out of the
vocabulary: they are the held-out set of the training (train_v3.py uses the same split).
Writes Pool/corpus_v3/spm_it_<size>.model and .vocab next to it.
Needs sentencepiece (the virtual environment of the GRU work), relative paths only.
"""
import json
import os
import sys

import sentencepiece as spm

HERE = os.path.dirname(os.path.abspath(__file__))
POOL = os.path.join(HERE, "..", "..", "Pool")
CORPUS = os.path.join(POOL, "corpus_v3", "corpus_v3.jsonl")
HOLDOUT = 500
SIZE = 8000


def split_lines(path):
    """Yields the text of every message of the training dialogues (all but the last HOLDOUT)."""
    with open(path, encoding="utf-8") as f:
        rows = f.readlines()
    train = rows[:-HOLDOUT]
    for line in train:
        o = json.loads(line)
        for m in o["messages"]:
            yield m["content"]


def main():
    size = int(sys.argv[1]) if len(sys.argv) > 1 else SIZE
    out_prefix = os.path.join(POOL, "corpus_v3", "spm_it_%d" % size)
    tmp = os.path.join(POOL, "corpus_v3", "spm_input.txt")
    n = 0
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        for text in split_lines(CORPUS):
            f.write(text + "\n")
            n += 1
    print("lines for the vocabulary:", n)
    spm.SentencePieceTrainer.train(
        input=tmp,
        model_prefix=out_prefix,
        vocab_size=size,
        model_type="bpe",
        character_coverage=1.0,        # every letter of Italian, with accents, must be in the alphabet
        byte_fallback=True,            # a character that is not in the alphabet is written as bytes, never lost
        pad_id=0, unk_id=1, bos_id=2, eos_id=3,
        user_defined_symbols=[],
        input_sentence_size=2000000,
        shuffle_input_sentence=True,
        normalization_rule_name="identity",   # no normalisation: the text stays as it was written
        train_extremely_large_corpus=False,
    )
    os.remove(tmp)
    print("written:", out_prefix + ".model")


if __name__ == "__main__":
    main()
