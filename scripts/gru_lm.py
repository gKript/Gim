"""GRU language model in numpy: forward, backpropagation through time, generation, and a gradient check.

Model (one token at a time, the hidden state h is the memory of the conversation):
  x    = E[token]                       embedding, V x D
  z    = sigmoid(Wz x + Uz h + bz)      update gate
  r    = sigmoid(Wr x + Ur h + br)      reset gate
  hc   = tanh(Wh x + Uh (r * h) + bh)   candidate
  h'   = (1 - z) * h + z * hc           new state
  logits = Wo h' + bo                   V scores; softmax gives the next-token probabilities

Training (next-token prediction): the input is tokens[:-1], the target is tokens[1:], loss = sum of -log p(target).

Self test:  python gru_lm.py --selftest
  checks the gradients against finite differences (float64) and that a tiny model learns a short sequence.
"""
import sys
import numpy as np


def init_params(V, D, H, seed=1, scale=0.1, dtype=np.float64):
    """Random parameters. V = vocabulary size, D = embedding size, H = hidden size."""
    rng = np.random.default_rng(seed)
    def m(rows, cols):
        return (rng.standard_normal((rows, cols)) * scale).astype(dtype)
    return {
        "E": m(V, D),
        "Wz": m(H, D), "Uz": m(H, H), "bz": np.zeros(H, dtype),
        "Wr": m(H, D), "Ur": m(H, H), "br": np.zeros(H, dtype),
        "Wh": m(H, D), "Uh": m(H, H), "bh": np.zeros(H, dtype),
        "Wo": m(V, H), "bo": np.zeros(V, dtype),
    }


def sigmoid(x):
    return 1.0 / (1.0 + np.exp(-x))


def step(p, h, token):
    """One step: returns the new state and the logits. Used by generation (no cache)."""
    x = p["E"][token]
    z = sigmoid(p["Wz"] @ x + p["Uz"] @ h + p["bz"])
    r = sigmoid(p["Wr"] @ x + p["Ur"] @ h + p["br"])
    hc = np.tanh(p["Wh"] @ x + p["Uh"] @ (r * h) + p["bh"])
    h_new = (1.0 - z) * h + z * hc
    logits = p["Wo"] @ h_new + p["bo"]
    return h_new, logits


def softmax(logits):
    e = np.exp(logits - logits.max())
    return e / e.sum()


def loss_and_grads(p, tokens):
    """Loss (sum of -log p) and gradients for one sequence of tokens (at least 2 tokens)."""
    H = p["bz"].shape[0]
    T = len(tokens) - 1
    grads = {k: np.zeros_like(v) for k, v in p.items()}
    # forward, keeping what the backward pass needs
    h = np.zeros(H, dtype=p["E"].dtype)
    cache = []
    loss = 0.0
    for t in range(T):
        x = p["E"][tokens[t]]
        z = sigmoid(p["Wz"] @ x + p["Uz"] @ h + p["bz"])
        r = sigmoid(p["Wr"] @ x + p["Ur"] @ h + p["br"])
        hc = np.tanh(p["Wh"] @ x + p["Uh"] @ (r * h) + p["bh"])
        h_new = (1.0 - z) * h + z * hc
        logits = p["Wo"] @ h_new + p["bo"]
        probs = softmax(logits)
        loss += -np.log(probs[tokens[t + 1]] + 1e-300)
        cache.append((tokens[t], h, z, r, hc, h_new, probs))
        h = h_new
    # backward through time
    dh_next = np.zeros(H, dtype=p["E"].dtype)
    for t in reversed(range(T)):
        tok, h_prev, z, r, hc, h_new, probs = cache[t]
        target = tokens[t + 1]
        dlogits = probs.copy()
        dlogits[target] -= 1.0
        grads["Wo"] += np.outer(dlogits, h_new)
        grads["bo"] += dlogits
        dh = p["Wo"].T @ dlogits + dh_next
        x = p["E"][tok]
        # h_new = (1 - z) h_prev + z hc
        dz = dh * (hc - h_prev)
        dhc = dh * z
        dh_prev = dh * (1.0 - z)
        # hc = tanh(a_hc)
        da_hc = dhc * (1.0 - hc * hc)
        grads["Wh"] += np.outer(da_hc, x)
        grads["Uh"] += np.outer(da_hc, r * h_prev)
        grads["bh"] += da_hc
        d_rh = p["Uh"].T @ da_hc             # gradient of (r * h_prev)
        dr = d_rh * h_prev
        dh_prev = dh_prev + d_rh * r
        dx = p["Wh"].T @ da_hc
        # z = sigmoid(a_z)
        da_z = dz * z * (1.0 - z)
        grads["Wz"] += np.outer(da_z, x)
        grads["Uz"] += np.outer(da_z, h_prev)
        grads["bz"] += da_z
        dh_prev = dh_prev + p["Uz"].T @ da_z
        dx = dx + p["Wz"].T @ da_z
        # r = sigmoid(a_r)
        da_r = dr * r * (1.0 - r)
        grads["Wr"] += np.outer(da_r, x)
        grads["Ur"] += np.outer(da_r, h_prev)
        grads["br"] += da_r
        dh_prev = dh_prev + p["Ur"].T @ da_r
        dx = dx + p["Wr"].T @ da_r
        grads["E"][tok] += dx
        dh_next = dh_prev
    return loss, grads


def generate(p, prompt, eos, max_len=60, temperature=1.0, top_k=20, rng=None):
    """Samples a continuation after the prompt (a list of token ids). Stops at eos or max_len."""
    rng = rng or np.random.default_rng(0)
    H = p["bz"].shape[0]
    h = np.zeros(H, dtype=p["E"].dtype)
    logits = None
    for tok in prompt:
        h, logits = step(p, h, tok)
    out = []
    for _ in range(max_len):
        if logits is None:
            break
        scaled = logits / max(temperature, 1e-6)
        if top_k and top_k < len(scaled):
            cut = np.partition(scaled, -top_k)[-top_k]
            scaled = np.where(scaled >= cut, scaled, -np.inf)
        probs = softmax(scaled)
        nxt = int(rng.choice(len(probs), p=probs))
        if nxt == eos:
            break
        out.append(nxt)
        h, logits = step(p, h, nxt)
    return out


def _flat(p):
    return [(k, idx) for k in p for idx in np.ndindex(p[k].shape)]


def gradient_check(seed=3, eps=1e-6):
    """Compares the analytic gradients with finite differences on a tiny model.
    Returns (worst absolute error, worst relative error). The absolute error is the one that counts: the finite
    difference has a noise of about 1e-9 on this loss, which is a large relative error on the tiny gradients."""
    p = init_params(V=12, D=4, H=5, seed=seed, scale=0.3)
    tokens = [1, 4, 7, 2, 9, 3]
    _, g = loss_and_grads(p, tokens)
    rng = np.random.default_rng(seed)
    worst = 0.0
    worst_abs = 0.0
    for k in p:
        flat = list(np.ndindex(p[k].shape))
        picks = flat if len(flat) <= 40 else [flat[i] for i in rng.choice(len(flat), 40, replace=False)]
        for idx in picks:
            old = p[k][idx]
            p[k][idx] = old + eps
            lp, _ = loss_and_grads(p, tokens)
            p[k][idx] = old - eps
            lm, _ = loss_and_grads(p, tokens)
            p[k][idx] = old
            num = (lp - lm) / (2 * eps)
            ana = g[k][idx]
            rel = abs(num - ana) / max(1e-8, abs(num) + abs(ana))
            worst = max(worst, rel)
            worst_abs = max(worst_abs, abs(num - ana))
    return worst_abs, worst


def _selftest():
    worst_abs, worst = gradient_check()
    print("gradient check: worst absolute error %.2e, worst relative error %.2e" % (worst_abs, worst))
    ok_grad = worst_abs < 1e-6

    # a tiny model must learn a short sequence: the loss goes down a lot
    p = init_params(V=8, D=6, H=10, seed=5, scale=0.2)
    seq = [1, 2, 3, 4, 5, 6, 7, 2, 3, 4, 5, 6, 7, 0]
    lr = 0.5
    first = None
    for it in range(300):
        loss, g = loss_and_grads(p, seq)
        if first is None:
            first = loss
        for k in p:
            p[k] -= lr * g[k] / (len(seq) - 1)
    last, _ = loss_and_grads(p, seq)
    print("tiny model, loss %.2f -> %.2f after 300 steps" % (first, last))
    ok_learn = last < 0.3 * first

    print("OK" if (ok_grad and ok_learn) else "FAILED")
    return 0 if (ok_grad and ok_learn) else 1


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--selftest":
        sys.exit(_selftest())
    print(__doc__)
