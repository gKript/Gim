#!/usr/bin/env python3
"""
corpus_v3.py - builds the Italian dialogue corpus for the GRU assistant, as generic as possible.

Input (in the Pool folder next to the Gim project, relative path, nothing absolute):
  train.jsonl                    alpaca-cleaned-italian, with task_domain (used to balance the domains)
  italian_conversations_xxl.jsonl everyday Italian conversations (no domain: they become the group "conversazione")
  pippa*.jsonl                   English role play: NOT read

Output (Pool/corpus_v3/):
  corpus_v3.jsonl                one dialogue per line: {"domain": str, "messages": [{"role", "content"}, ...]}
  rapporto.txt                   every step with its counts (what was dropped, why, and the final domain shares)

Steps:
  1 read          every dialogue, with its source and its domain
  2 normalise     Unicode NFC, spaces collapsed, no control characters
  3 message rules length, no URL / e-mail / HTML / code / markup, letters only from Latin scripts, no shouting,
                  no runs of the same word
  4 dialogue rules at least 2 turns, the roles alternate user/assistant, no empty turn
  5 language      Italian by stop-word counts (Italian words must beat English words clearly)
  6 duplicates    a dialogue whose normalised text was already seen is dropped
  7 balance       each domain is capped at CAP_SHARE of the corpus, so no single subject dominates

The balance is by domain label, not by reading the content: it limits the subjects of the source labels only.
Standard library only.
"""
import collections
import hashlib
import json
import os
import random
import re
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)                       # the Gim folder
POOL = os.path.join(ROOT, "..", "Pool")            # the shared Pool folder, next to Gim
OUT = os.path.join(POOL, "corpus_v3")

CAP_SHARE = 0.20          # no domain above 20% of the dialogues kept
# domains that are about a subject (grammar exercises, science and technology): a smaller cap
CAP_BY_DOMAIN = {"lingua": 0.10, "stem": 0.10}
MIN_MSG = 2               # characters of a message
MAX_MSG = 2000            # characters of a message (the answers of train.jsonl are long: p90 is 1364)
MAX_TURNS = 12            # turns of a dialogue (longer ones are cut before the rules)
SEED = 20261130

IT_WORDS = set("""
il lo la i gli le un uno una di a da in con su per tra fra e ed o od ma se che chi cui non più anche come quando
dove perché perche cosa questo questa questi queste quello quella quelli quelle ci mi ti si ne lo gli ho hai ha abbiamo
avete hanno sono sei è siamo siete essere avere fare molto poco tutto tutti ogni altro altri altra stesso sempre mai
ancora già grazie ciao buongiorno buonasera per favore sì no forse bene male qui qua lì là oggi domani ieri adesso
mio mia tuo tua suo sua nostro nostra loro voi noi io tu lui lei me te lui
""".split())

EN_WORDS = set("""
the and is are was were be been have has had do does did of to in on at by for with from this that these those it its
you your he she they them we our not no yes what when where why how which who will would can could should there here
an as if or but so because about into than then just also very
""".split())

# a letter from the Latin alphabet, with the accents used in Italian and in European languages
LATIN_LETTER = re.compile(r"[A-Za-zÀ-ÖØ-öø-ÿ]")
URL = re.compile(r"https?://|www\.|\S+@\S+\.\S+", re.I)
HTML = re.compile(r"</?[a-zA-Z][^>]*>")
MARKUP = re.compile(r"```|\{\{|\}\}|\[\[|\]\]|<\|")   # code fences and templates; markdown emphasis is removed, not dropped
MD_MARK = re.compile(r"\*\*|__|^#{1,6}\s*", re.M)
CONTROL = re.compile(r"[\x00-\x08\x0b\x0c\x0e-\x1f\x7f\x80-\x9f​-‏﻿]")
RUN = re.compile(r"\b(\w+)(?:\s+\1\b){3,}", re.I)


class Report:
    def __init__(self):
        self.lines = []
        self.counts = collections.Counter()

    def add(self, key, n=1):
        self.counts[key] += n

    def say(self, text):
        self.lines.append(text)

    def text(self):
        return "\n".join(self.lines) + "\n"


def normalise(s):
    s = unicodedata.normalize("NFC", s)
    s = CONTROL.sub(" ", s)
    s = MD_MARK.sub("", s)
    s = s.replace("\r", " ").replace("\n", " ").replace("\t", " ")
    s = re.sub(r"[  ]+", " ", s).strip()
    return s


def message_ok(text, rep):
    if len(text) < MIN_MSG:
        rep.add("messaggio troppo corto"); return False
    if len(text) > MAX_MSG:
        rep.add("messaggio troppo lungo"); return False
    if URL.search(text):
        rep.add("url o e-mail"); return False
    if HTML.search(text):
        rep.add("html"); return False
    if MARKUP.search(text):
        rep.add("markup o codice"); return False
    letters = [c for c in text if not c.isspace()]
    if not letters:
        rep.add("messaggio vuoto"); return False
    latin = sum(1 for c in letters if LATIN_LETTER.match(c) or c.isdigit() or c in ".,;:!?'\"()-/%&€$")
    if latin / len(letters) < 0.97:
        rep.add("caratteri non latini"); return False
    upper = sum(1 for c in text if c.isupper())
    alpha = sum(1 for c in text if c.isalpha())
    if alpha >= 20 and upper / alpha > 0.6:
        rep.add("maiuscole (urla)"); return False
    if RUN.search(text):
        rep.add("parola ripetuta"); return False
    return True


def language_ok(text):
    words = re.findall(r"[a-zàèéìíîòóùú']+", text.lower())
    it = sum(1 for w in words if w in IT_WORDS)
    en = sum(1 for w in words if w in EN_WORDS)
    return it >= 3 and it >= 3 * en


def fingerprint(messages):
    joined = " ".join(m["content"].lower() for m in messages)
    joined = re.sub(r"[^a-zàèéìíîòóùú0-9 ]+", "", joined)
    joined = re.sub(r"\s+", " ", joined).strip()
    return hashlib.sha1(joined.encode("utf-8")).hexdigest()


def clean_dialogue(raw_messages, rep):
    """Returns the normalised messages, or None if the dialogue must be dropped."""
    msgs = []
    for m in raw_messages[:MAX_TURNS]:
        role = normalise(str(m.get("role", "")))
        content = normalise(str(m.get("content", "")))
        if role not in ("user", "assistant"):
            rep.add("ruolo sconosciuto"); return None
        msgs.append({"role": role, "content": content})
    if len(msgs) < 2:
        rep.add("meno di due turni"); return None
    for i, m in enumerate(msgs):
        want = "user" if i % 2 == 0 else "assistant"
        if m["role"] != want:
            rep.add("ruoli non alternati"); return None
        if not m["content"]:
            rep.add("turno vuoto"); return None
        if not message_ok(m["content"], rep):
            return None
    return msgs


def read_jsonl(path):
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            try:
                yield json.loads(line)
            except ValueError:
                yield None


def main():
    rep = Report()
    rep.say("Corpus v3: conversazioni in italiano, il piu' generiche possibile")
    rep.say("sorgenti: train.jsonl (con dominio), italian_conversations_xxl.jsonl (senza dominio)")
    rep.say("")
    candidates = []   # (domain, messages)

    # 1 read
    train = os.path.join(POOL, "train.jsonl")
    xxl = os.path.join(POOL, "italian_conversations_xxl.jsonl")
    for o in read_jsonl(train):
        rep.add("letti: train.jsonl")
        if o is None:
            rep.add("riga non valida"); continue
        domain = normalise(str(o.get("task_domain", "")) or "non indicato")
        msgs = o.get("messages")
        if not isinstance(msgs, list):
            rep.add("train: senza messaggi"); continue
        candidates.append((domain, msgs, "train"))
    for o in read_jsonl(xxl):
        rep.add("letti: italian_conversations_xxl.jsonl")
        if o is None:
            rep.add("riga non valida"); continue
        msgs = o.get("conversation")
        if not isinstance(msgs, list):
            rep.add("xxl: senza conversazione"); continue
        candidates.append(("conversazione", msgs, "xxl"))
    rep.say("1 lette: %d dialoghi" % len(candidates))

    # 2-5 clean, language
    kept = []
    for domain, raw, source in candidates:
        msgs = clean_dialogue(raw, rep)
        if msgs is None:
            continue
        if not language_ok(" ".join(m["content"] for m in msgs)):
            rep.add("non italiano (stop-word)")
            continue
        kept.append((domain, msgs, source))
    rep.say("2-5 puliti e in italiano: %d dialoghi" % len(kept))

    # 6 duplicates
    seen = set()
    unique = []
    for domain, msgs, source in kept:
        fp = fingerprint(msgs)
        if fp in seen:
            rep.add("duplicato")
            continue
        seen.add(fp)
        unique.append((domain, msgs, source))
    rep.say("6 senza duplicati: %d dialoghi" % len(unique))

    # 7 balance: cap each domain at CAP_SHARE of the final corpus
    random.seed(SEED)
    by_domain = collections.defaultdict(list)
    for item in unique:
        by_domain[item[0]].append(item)
    total = len(unique)
    final = []
    rep.say("7 bilanciamento: tetto per dominio = %.0f%% (lingua e stem: %.0f%%)" % (100 * CAP_SHARE, 100 * CAP_BY_DOMAIN["lingua"]))
    for domain in sorted(by_domain):
        items = by_domain[domain]
        random.shuffle(items)
        cap = int(CAP_BY_DOMAIN.get(domain, CAP_SHARE) * total)
        taken = items[:cap]
        dropped = len(items) - len(taken)
        if dropped:
            rep.add("tolto per bilanciamento (%s)" % domain, dropped)
        final.extend(taken)
        rep.say("   %-16s disponibili %6d  tenuti %6d" % (domain, len(items), len(taken)))
    # the cap is applied once: after the removal the total is smaller, so the shares are recomputed below
    random.shuffle(final)

    os.makedirs(OUT, exist_ok=True)
    out_path = os.path.join(OUT, "corpus_v3.jsonl")
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        for domain, msgs, source in final:
            f.write(json.dumps({"domain": domain, "source": source, "messages": msgs}, ensure_ascii=False) + "\n")

    rep.say("")
    rep.say("RISULTATO: %d dialoghi in %s" % (len(final), out_path))
    shares = collections.Counter(d for d, _, _ in final)
    rep.say("quote per dominio nel risultato:")
    for domain, n in shares.most_common():
        rep.say("   %-16s %6d  %5.1f%%" % (domain, n, 100.0 * n / max(1, len(final))))
    rep.say("")
    rep.say("scarti e conteggi:")
    for key, n in rep.counts.most_common():
        rep.say("   %-40s %8d" % (key, n))
    with open(os.path.join(OUT, "rapporto.txt"), "w", encoding="utf-8") as f:
        f.write(rep.text())
    sys.stdout.write(rep.text())


if __name__ == "__main__":
    main()
