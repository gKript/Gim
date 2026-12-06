#!/usr/bin/env python3
"""
train_v3.py - GRU language model on the corpus v3 (PyTorch, CUDA), same equations as SYNC/FORMATO_PESI_GRU.md:
    z  = sigmoid(Wz x + Uz h + bz)
    r  = sigmoid(Wr x + Ur h + br)
    hc = tanh(Wh x + Uh (r * h) + bh)
    h  = (1 - z) * h + z * hc
    out = Wo h + bo  (softmax over the subword vocabulary)

Data: Pool/corpus_v3/corpus_v3.jsonl and the SentencePiece model Pool/corpus_v3/spm_it_<V>.model.
Each message is  <bos> pieces <eos>; a dialogue is the concatenation of its messages, cut to MAX_LEN tokens.
The last HOLDOUT dialogues are the held-out set (the same split as vocab_v3.py).
Checkpoints: Pool/gru_v3/<run>/epoch_<n>.pt, with the log in log.txt. Resumable with --resume.

Usage (from the Gim folder, with the virtual environment that has torch and sentencepiece):
    python scripts/train_v3.py --run r1 --epochs 10
"""
import argparse
import json
import math
import os
import random
import time

import sentencepiece as spm
import torch
import torch.nn as nn
import torch.nn.functional as F

HERE = os.path.dirname(os.path.abspath(__file__))
POOL = os.path.join(HERE, "..", "..", "Pool")
CORPUS = os.path.join(POOL, "corpus_v3", "corpus_v3.jsonl")
HOLDOUT = 500
PAD, UNK, BOS, EOS = 0, 1, 2, 3
MAX_LEN = 256


class GRU(nn.Module):
    def __init__(self, vocab, dim, hidden):
        super().__init__()
        self.E = nn.Embedding(vocab, dim)
        self.Wz = nn.Linear(dim, hidden)            # bias = bz
        self.Uz = nn.Linear(hidden, hidden, bias=False)
        self.Wr = nn.Linear(dim, hidden)            # bias = br
        self.Ur = nn.Linear(hidden, hidden, bias=False)
        self.Wh = nn.Linear(dim, hidden)            # bias = bh
        self.Uh = nn.Linear(hidden, hidden, bias=False)
        self.Wo = nn.Linear(hidden, vocab)          # bias = bo
        self.hidden = hidden

    def forward(self, tokens, targets):
        """tokens, targets: (B, T) long. Returns the summed loss and the number of predicted tokens."""
        B, T = tokens.shape
        h = tokens.new_zeros(B, self.hidden, dtype=torch.float32)
        x_all = self.E(tokens)                       # (B, T, D)
        loss = tokens.new_zeros(1, dtype=torch.float32)
        count = 0
        for t in range(T):
            x = x_all[:, t, :]
            z = torch.sigmoid(self.Wz(x) + self.Uz(h))
            r = torch.sigmoid(self.Wr(x) + self.Ur(h))
            hc = torch.tanh(self.Wh(x) + self.Uh(r * h))
            h = (1 - z) * h + z * hc
            tgt = targets[:, t]
            mask = tgt != PAD
            if mask.any():
                logits = self.Wo(h)
                loss = loss + F.cross_entropy(logits[mask], tgt[mask], reduction="sum")
                count += int(mask.sum())
        return loss, count


def load_dialogues(sp, path):
    """Returns (token lists, answer flags) of all dialogues; the last HOLDOUT ones are returned apart.
    A flag is 1 for the tokens of an assistant message (its BOS, pieces and EOS), 0 for the user's ones."""
    with open(path, encoding="utf-8") as f:
        rows = f.readlines()
    seqs, flags = [], []
    for line in rows:
        o = json.loads(line)
        ids, fl = [], []
        for m in o["messages"]:
            part = [BOS] + sp.encode(m["content"]) + [EOS]
            ids.extend(part)
            fl.extend([1 if m["role"] == "assistant" else 0] * len(part))
        seqs.append(ids[:MAX_LEN])
        flags.append(fl[:MAX_LEN])
    return list(zip(seqs[:-HOLDOUT], flags[:-HOLDOUT])), list(zip(seqs[-HOLDOUT:], flags[-HOLDOUT:]))


def batchify(items, device, answers_only):
    """Pads a list of (token list, answer flags): returns inputs (B,T) and targets (B,T); the target is the next
    token, and with answers_only a target that belongs to a user message is PAD (not learned)."""
    T = max(len(s) for s, _ in items) - 1
    inp = torch.full((len(items), T), PAD, dtype=torch.long)
    tgt = torch.full((len(items), T), PAD, dtype=torch.long)
    for i, (s, fl) in enumerate(items):
        n = len(s) - 1
        inp[i, :n] = torch.tensor(s[:-1], dtype=torch.long)
        t = torch.tensor(s[1:], dtype=torch.long)
        if answers_only:
            keep = torch.tensor(fl[1:], dtype=torch.bool)
            t = torch.where(keep, t, torch.full_like(t, PAD))
        tgt[i, :n] = t
    return inp.to(device), tgt.to(device)


def evaluate(model, items, device, batch, answers_only):
    model.eval()
    total, count = 0.0, 0
    with torch.no_grad():
        for i in range(0, len(items), batch):
            inp, tgt = batchify(items[i:i + batch], device, answers_only)
            loss, n = model(inp, tgt)
            total += float(loss)
            count += n
    model.train()
    return total / max(1, count)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--run", required=True)
    ap.add_argument("--vocab", type=int, default=8000)
    ap.add_argument("--dim", type=int, default=192)
    ap.add_argument("--hidden", type=int, default=512)
    ap.add_argument("--epochs", type=int, default=10)
    ap.add_argument("--batch", type=int, default=64)
    ap.add_argument("--lr", type=float, default=2e-3)
    ap.add_argument("--limit", type=int, default=0, help="use only the first N training dialogues (tests)")
    ap.add_argument("--resume", action="store_true")
    ap.add_argument("--init", default="", help="checkpoint whose weights start the training (fine-tuning)")
    ap.add_argument("--answers-only", action="store_true", help="learn only the assistant messages")
    args = ap.parse_args()

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    torch.backends.cuda.matmul.allow_tf32 = True
    run_dir = os.path.join(POOL, "gru_v3", args.run)
    os.makedirs(run_dir, exist_ok=True)
    log = open(os.path.join(run_dir, "log.txt"), "a", encoding="utf-8")

    def say(text):
        print(text, flush=True)
        log.write(text + "\n")
        log.flush()

    sp = spm.SentencePieceProcessor(model_file=os.path.join(POOL, "corpus_v3", "spm_it_%d.model" % args.vocab))
    train, held = load_dialogues(sp, CORPUS)
    if args.limit:
        train = train[:args.limit]
    say("device %s, dialogues train %d, held-out %d, vocab %d, dim %d, hidden %d" %
        (device, len(train), len(held), args.vocab, args.dim, args.hidden))

    model = GRU(args.vocab, args.dim, args.hidden).to(device)
    if args.init:
        init = torch.load(args.init, map_location=device, weights_only=False)
        model.load_state_dict(init["model"])
        say("initialised from %s (epoch %d)" % (args.init, init["epoch"]))
        say("held-out loss of the start, answers only %s: %.4f" %
            (args.answers_only, evaluate(model, held, device, args.batch, args.answers_only)))
    opt = torch.optim.Adam(model.parameters(), lr=args.lr)
    start = 1
    if args.resume:
        ck = sorted(f for f in os.listdir(run_dir) if f.startswith("epoch_") and f.endswith(".pt"))
        if ck:
            state = torch.load(os.path.join(run_dir, ck[-1]), map_location=device)
            model.load_state_dict(state["model"])
            opt.load_state_dict(state["opt"])
            start = state["epoch"] + 1
            say("resumed from %s" % ck[-1])

    say("parameters: %d" % sum(p.numel() for p in model.parameters()))
    rng = random.Random(1)
    for epoch in range(start, args.epochs + 1):
        t0 = time.time()
        order = list(range(len(train)))
        rng.shuffle(order)
        run_loss, run_n = 0.0, 0
        for b, i in enumerate(range(0, len(order), args.batch)):
            items = [train[j] for j in order[i:i + args.batch]]
            inp, tgt = batchify(items, device, args.answers_only)
            loss, n = model(inp, tgt)
            if n == 0:
                continue
            opt.zero_grad(set_to_none=True)
            (loss / n).backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            opt.step()
            run_loss += float(loss)
            run_n += n
            if (b + 1) % 100 == 0:
                say("epoch %d, batch %d, train loss %.4f per token, %.0f s" %
                    (epoch, b + 1, run_loss / max(1, run_n), time.time() - t0))
        held_loss = evaluate(model, held, device, args.batch, args.answers_only)
        say("epoch %d done in %.0f s: train loss %.4f, held-out loss %.4f (perplexity %.1f)" %
            (epoch, time.time() - t0, run_loss / max(1, run_n), held_loss, math.exp(min(20, held_loss))))
        torch.save({"model": model.state_dict(), "opt": opt.state_dict(), "epoch": epoch,
                    "config": {"vocab": args.vocab, "dim": args.dim, "hidden": args.hidden}},
                   os.path.join(run_dir, "epoch_%d.pt" % epoch))
    log.close()


if __name__ == "__main__":
    main()
