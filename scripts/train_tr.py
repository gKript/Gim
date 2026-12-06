#!/usr/bin/env python3
"""
train_tr.py - small causal Transformer language model (decoder only) on the corpus v3, next to the GRU of train_v3.py.
Same data, same tokens, same held-out split and the same answers-only rule (train_v3.load_dialogues / batchify).

Architecture (the C++ reader of gim_assistant implements exactly this):
  x_t = E[token_t] + P[t]
  for each layer:  x = x + Attn(LN1(x));  x = x + MLP(LN2(x))
  Attn: causal, H heads of size D/H, scores scaled by 1/sqrt(D/H), output projection Wo
  MLP:  W2 gelu_tanh(W1 y + b1) + b2
  out = Wout LN_f(x) + bout
LayerNorm eps = 1e-5. GELU is the tanh approximation.

Checkpoints: Pool/gru_v3/<run>/epoch_<n>.pt (same folder as the GRU runs, with "kind": "transformer").
Usage:  python scripts/train_tr.py --run t1 --epochs 10 --answers-only
"""
import argparse
import math
import os
import random
import sys
import time

import torch
import torch.nn as nn
import torch.nn.functional as F

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import train_v3 as data  # the corpus, the split, the answers-only targets (the same as the GRU)

POOL = data.POOL
PAD = data.PAD


class Block(nn.Module):
    def __init__(self, dim, heads, ff):
        super().__init__()
        self.heads = heads
        self.ln1 = nn.LayerNorm(dim, eps=1e-5)
        self.Wq = nn.Linear(dim, dim)
        self.Wk = nn.Linear(dim, dim)
        self.Wv = nn.Linear(dim, dim)
        self.Wo = nn.Linear(dim, dim)
        self.ln2 = nn.LayerNorm(dim, eps=1e-5)
        self.W1 = nn.Linear(dim, ff)
        self.W2 = nn.Linear(ff, dim)

    def forward(self, x):
        B, T, D = x.shape
        H = self.heads
        y = self.ln1(x)
        q = self.Wq(y).view(B, T, H, D // H).transpose(1, 2)
        k = self.Wk(y).view(B, T, H, D // H).transpose(1, 2)
        v = self.Wv(y).view(B, T, H, D // H).transpose(1, 2)
        att = (q @ k.transpose(-2, -1)) / math.sqrt(D // H)
        causal = torch.triu(torch.ones(T, T, dtype=torch.bool, device=x.device), diagonal=1)
        att = att.masked_fill(causal, float("-inf"))
        att = torch.softmax(att, dim=-1)
        o = (att @ v).transpose(1, 2).reshape(B, T, D)
        x = x + self.Wo(o)
        y = self.ln2(x)
        x = x + self.W2(F.gelu(self.W1(y), approximate="tanh"))
        return x


class TransformerLM(nn.Module):
    def __init__(self, vocab, dim, layers, heads, ff, maxlen):
        super().__init__()
        self.E = nn.Embedding(vocab, dim)
        self.P = nn.Embedding(maxlen, dim)
        self.blocks = nn.ModuleList([Block(dim, heads, ff) for _ in range(layers)])
        self.ln_f = nn.LayerNorm(dim, eps=1e-5)
        self.Wout = nn.Linear(dim, vocab)
        self.maxlen = maxlen

    def forward(self, tokens, targets):
        """Same contract as train_v3.GRU.forward: summed loss over the predicted tokens and their number."""
        B, T = tokens.shape
        pos = torch.arange(T, device=tokens.device)
        x = self.E(tokens) + self.P(pos)[None, :, :]
        for blk in self.blocks:
            x = blk(x)
        logits = self.Wout(self.ln_f(x))
        mask = targets != PAD
        n = int(mask.sum())
        if n == 0:
            return logits.sum() * 0.0, 0
        loss = F.cross_entropy(logits[mask], targets[mask], reduction="sum")
        return loss, n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--run", required=True)
    ap.add_argument("--vocab", type=int, default=8000)
    ap.add_argument("--dim", type=int, default=256)
    ap.add_argument("--layers", type=int, default=6)
    ap.add_argument("--heads", type=int, default=4)
    ap.add_argument("--ff", type=int, default=1024)
    ap.add_argument("--maxlen", type=int, default=256)
    ap.add_argument("--epochs", type=int, default=10)
    ap.add_argument("--batch", type=int, default=128)
    ap.add_argument("--lr", type=float, default=5e-4)
    ap.add_argument("--warmup", type=int, default=500, help="steps of linear warm-up before the cosine decay")
    ap.add_argument("--answers-only", action="store_true")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--resume", action="store_true")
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

    import sentencepiece as spm
    sp = spm.SentencePieceProcessor(model_file=os.path.join(POOL, "corpus_v3", "spm_it_%d.model" % args.vocab))
    train, held = data.load_dialogues(sp, data.CORPUS)
    # the transformer has a fixed length: the dialogues are cut to maxlen, as the GRU cuts them to MAX_LEN
    train = [(s[:args.maxlen], f[:args.maxlen]) for s, f in train]
    held = [(s[:args.maxlen], f[:args.maxlen]) for s, f in held]
    if args.limit:
        train = train[:args.limit]
    say("device %s, transformer: vocab %d, dim %d, layers %d, heads %d, ff %d, maxlen %d, answers-only %s" %
        (device, args.vocab, args.dim, args.layers, args.heads, args.ff, args.maxlen, args.answers_only))
    say("dialogues train %d, held-out %d" % (len(train), len(held)))

    model = TransformerLM(args.vocab, args.dim, args.layers, args.heads, args.ff, args.maxlen).to(device)
    say("parameters: %d" % sum(p.numel() for p in model.parameters()))
    opt = torch.optim.AdamW(model.parameters(), lr=args.lr, weight_decay=0.01, betas=(0.9, 0.95))
    start = 1
    if args.resume:
        ck = sorted((f for f in os.listdir(run_dir) if f.startswith("epoch_") and f.endswith(".pt")),
                    key=lambda f: int(f[6:-3]))
        if ck:
            state = torch.load(os.path.join(run_dir, ck[-1]), map_location=device, weights_only=False)
            model.load_state_dict(state["model"])
            opt.load_state_dict(state["opt"])
            start = state["epoch"] + 1
            say("resumed from %s" % ck[-1])

    steps_per_epoch = max(1, (len(train) + args.batch - 1) // args.batch)
    total_steps = steps_per_epoch * args.epochs
    step = (start - 1) * steps_per_epoch

    def lr_at(s):
        if s < args.warmup:
            return args.lr * (s + 1) / args.warmup
        p = (s - args.warmup) / max(1, total_steps - args.warmup)
        return args.lr * 0.5 * (1 + math.cos(math.pi * min(1.0, p)))

    rng = random.Random(7)
    for epoch in range(start, args.epochs + 1):
        t0 = time.time()
        order = list(range(len(train)))
        rng.shuffle(order)
        run_loss, run_n = 0.0, 0
        model.train()
        for b, i in enumerate(range(0, len(order), args.batch)):
            items = [train[j] for j in order[i:i + args.batch]]
            inp, tgt = data.batchify(items, device, args.answers_only)
            for g in opt.param_groups:
                g["lr"] = lr_at(step)
            loss, n = model(inp, tgt)
            if n == 0:
                continue
            opt.zero_grad(set_to_none=True)
            (loss / n).backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            opt.step()
            step += 1
            run_loss += float(loss.detach())
            run_n += n
            if (b + 1) % 100 == 0:
                say("epoch %d, batch %d, train loss %.4f per token, lr %.2e, %.0f s" %
                    (epoch, b + 1, run_loss / max(1, run_n), lr_at(step), time.time() - t0))
        held_loss = evaluate(model, held, device, args.batch, args.answers_only)
        say("epoch %d done in %.0f s: train loss %.4f, held-out loss %.4f (perplexity %.1f)" %
            (epoch, time.time() - t0, run_loss / max(1, run_n), held_loss, math.exp(min(20, held_loss))))
        torch.save({"model": model.state_dict(), "opt": opt.state_dict(), "epoch": epoch, "kind": "transformer",
                    "config": {"vocab": args.vocab, "dim": args.dim, "layers": args.layers, "heads": args.heads,
                               "ff": args.ff, "maxlen": args.maxlen}},
                   os.path.join(run_dir, "epoch_%d.pt" % epoch))
    log.close()


def evaluate(model, items, device, batch, answers_only):
    model.eval()
    total, count = 0.0, 0
    with torch.no_grad():
        for i in range(0, len(items), batch):
            inp, tgt = data.batchify(items[i:i + batch], device, answers_only)
            loss, n = model(inp, tgt)
            total += float(loss)
            count += n
    model.train()
    return total / max(1, count)


if __name__ == "__main__":
    main()
