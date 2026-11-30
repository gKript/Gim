"""Trains the GRU of gru_lm.py on the conversations of a JSONL file (offline, Python: see SYNC/HANDOFF.md, 3l).

  python train_gru.py --data <file.jsonl> --vocab <vocab_7000.txt> --out <folder> [--n 1000] [--epochs 3]

Words: the same rule as the vocabulary script (estrai_parole). A word not in the vocabulary is <UNK>.
Each message is wrapped as <BOS> words <EOS>; the conversation is the sequence of its messages, cut in chunks of at
most MAX_LEN tokens. The last HOLDOUT conversations are not used for training: their loss is printed after each epoch.
After each epoch the weights are saved in <folder>/epoch_<k>.npz (float32).
"""
import argparse, csv, json, os, re, sys, time
import numpy as np
import gru_lm as g

SPECIAL = ["<PAD>", "<UNK>", "<BOS>", "<EOS>"]
PAD, UNK, BOS, EOS = 0, 1, 2, 3
MAX_LEN = 256
HOLDOUT = 50


def estrai_parole(testo):
    """The same rule as the vocabulary script."""
    testo = testo.lower()
    testo = re.sub(r"([a-zàèéìòù]+')", r"\1 ", testo)
    parole = re.findall(r"[a-zàèéìòù']+", testo)
    return [p for p in parole if any(c.isalpha() for c in p)]


def load_vocab(path):
    with open(path, encoding="utf-8") as f:
        tokens = [line.rstrip("\n") for line in f]
    assert tokens[:4] == SPECIAL, "the first four tokens must be the special ones"
    return {t: i for i, t in enumerate(tokens)}


def conversation_ids(conv, vocab):
    ids = []
    for turno in conv:
        ids.append(BOS)
        for w in estrai_parole(turno["content"]):
            ids.append(vocab.get(w, UNK))
        ids.append(EOS)
    return ids


def chunks(ids):
    for i in range(0, len(ids) - 1, MAX_LEN):
        part = ids[i:i + MAX_LEN + 1]
        if len(part) >= 3:
            yield part


def read_conversations(path, n, vocab):
    convs = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            obj = json.loads(line)
            # two formats: "conversation" (the first dataset) and "messages" (the others, addestramento_v2.jsonl)
            convs.append(conversation_ids(obj["conversation"] if "conversation" in obj else obj["messages"], vocab))
            if len(convs) >= n:
                break
    return convs


def evaluate(p, seqs):
    total, count = 0.0, 0
    for seq in seqs:
        for part in chunks(seq):
            loss, _ = g.loss_and_grads(p, part)
            total += loss
            count += len(part) - 1
    return total / max(1, count)


def save(p, path):
    np.savez(path, **{k: v.astype(np.float32) for k, v in p.items()})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", required=True)
    ap.add_argument("--vocab", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--n", type=int, default=1000)
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--lr", type=float, default=0.002)
    ap.add_argument("--D", type=int, default=64)
    ap.add_argument("--H", type=int, default=128)
    ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)

    vocab = load_vocab(a.vocab)
    V = len(vocab)
    convs = read_conversations(a.data, a.n, vocab)
    train, held = convs[:-HOLDOUT], convs[-HOLDOUT:]
    print("vocabulary %d, conversations %d (train %d, held out %d)" % (V, len(convs), len(train), len(held)), flush=True)

    p = g.init_params(V, a.D, a.H, seed=a.seed, scale=0.05, dtype=np.float32)
    m = {k: np.zeros_like(v) for k, v in p.items()}
    v = {k: np.zeros_like(x) for k, x in p.items()}
    b1, b2, eps = 0.9, 0.999, 1e-8
    step = 0
    rng = np.random.default_rng(a.seed)
    print("held-out loss before training: %.3f per token" % evaluate(p, held), flush=True)

    for epoch in range(1, a.epochs + 1):
        t0 = time.time()
        order = rng.permutation(len(train))
        seen, loss_sum, tok_count = 0, 0.0, 0
        for ci in order:
            for part in chunks(train[ci]):
                loss, grads = g.loss_and_grads(p, part)
                T = len(part) - 1
                step += 1
                for k in p:
                    gk = grads[k] / T
                    m[k] = b1 * m[k] + (1 - b1) * gk
                    v[k] = b2 * v[k] + (1 - b2) * gk * gk
                    mh = m[k] / (1 - b1 ** step)
                    vh = v[k] / (1 - b2 ** step)
                    p[k] -= (a.lr * mh / (np.sqrt(vh) + eps)).astype(p[k].dtype)
                loss_sum += loss
                tok_count += T
            seen += 1
            if seen % 100 == 0:
                print("epoch %d, %d/%d conversations, loss %.3f per token, %.0f s" %
                      (epoch, seen, len(order), loss_sum / max(1, tok_count), time.time() - t0), flush=True)
        held_loss = evaluate(p, held)
        print("epoch %d done in %.0f s: train loss %.3f, held-out loss %.3f" %
              (epoch, time.time() - t0, loss_sum / max(1, tok_count), held_loss), flush=True)
        save(p, os.path.join(a.out, "epoch_%d.npz" % epoch))


if __name__ == "__main__":
    sys.exit(main())
