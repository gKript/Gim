#!/usr/bin/env python3
"""
corpus_dc.py - builds the experimental corpus: corpus v3 plus dialogues from DeepMount00/due-chiacchiere.

The clean corpus is Pool/corpus_v3/corpus_v3.jsonl, unchanged. This script writes a SEPARATE corpus with the same
rules (it imports the functions of corpus_v3.py), so the two can be compared and the second one dropped if the
licence of due-chiacchiere is not clarified.

Input:
  Pool/corpus_v3/corpus_v3.jsonl     the clean corpus (domain, source, messages)
  Pool/due-chiacchiere/ita_conversations_*.jsonl   messages (with a system prompt), topic, sub_topic

Output (Pool/corpus_dc/):
  corpus_dc.jsonl   one dialogue per line, same format as corpus_v3. ORDER MATTERS: the last HOLDOUT lines are the
                    held-out set of train_v3.py and vocab_v3.py, so the due-chiacchiere dialogues come first and the
                    last 500 clean dialogues come last. The validation set is therefore the same as the clean corpus.
  rapporto.txt      every step with its counts

Steps for due-chiacchiere:
  1 read          the system prompt is dropped (it is the same in every record)
  2 rules         the same message and dialogue rules as corpus_v3.py (length, markup, alternation, language)
  3 vulgarity     dialogues with swearing are dropped (a choice, counted in the report)
  4 duplicates    against the clean corpus too
  5 balance       DC_PER_TOPIC dialogues per topic (40 topics), taken at random with SEED

The vocabulary is NOT retrained: the experiment uses spm_it_8000.model of the clean corpus, so that the only
difference between the two runs is the data.
Standard library only, and the helpers of corpus_v3.py.
"""
import collections
import glob
import json
import os
import random
import re
import sys

import corpus_v3 as base

POOL = base.POOL
DC_DIR = os.path.join(POOL, "due-chiacchiere")
CLEAN = os.path.join(POOL, "corpus_v3", "corpus_v3.jsonl")
OUT = os.path.join(POOL, "corpus_dc")
HOLDOUT = 500              # the same split as vocab_v3.py and train_v3.py
DC_PER_TOPIC = 1000        # 40 topics: at most 40,000 dialogues from due-chiacchiere
SEED = base.SEED

# swearing: the roots only, lower case, matched at the start of a word
VULGAR = re.compile(r"\b(cazz|merd|minchi|stronz|coglion|fottut|vaffan|puttan|troi|bastard|maroni|figa)")


def read_clean():
    rows = []
    with open(CLEAN, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line:
                rows.append(json.loads(line))
    return rows


def main():
    rep = base.Report()
    rep.say("Corpus DC: corpus v3 pulito piu' dialoghi di due-chiacchiere (corpus separato)")
    rep.say("")

    clean = read_clean()
    rep.say("corpus v3 pulito: %d dialoghi (non modificato)" % len(clean))
    seen = set(base.fingerprint(r["messages"]) for r in clean)

    # 1-4 due-chiacchiere
    by_topic = collections.defaultdict(list)
    files = sorted(glob.glob(os.path.join(DC_DIR, "ita_conversations_*.jsonl")))
    rep.say("file di due-chiacchiere: %d" % len(files))
    for path in files:
        with open(path, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                rep.add("dc: letti")
                try:
                    o = json.loads(line)
                except ValueError:
                    rep.add("dc: riga non valida")
                    continue
                raw = [m for m in o.get("messages", []) if m.get("role") != "system"]
                rep.add("dc: system tolto", 1)
                topic = base.normalise(str(o.get("topic", ""))) or "non indicato"
                msgs = base.clean_dialogue(raw, rep)
                if msgs is None:
                    continue
                text = " ".join(m["content"] for m in msgs)
                if VULGAR.search(text.lower()):
                    rep.add("dc: parolacce")
                    continue
                if not base.language_ok(text):
                    rep.add("dc: non italiano (stop-word)")
                    continue
                fp = base.fingerprint(msgs)
                if fp in seen:
                    rep.add("dc: duplicato")
                    continue
                seen.add(fp)
                by_topic[topic].append(msgs)

    rep.say("")
    rep.say("dialoghi validi per argomento: %d argomenti" % len(by_topic))
    random.seed(SEED)
    chosen = []
    for topic in sorted(by_topic):
        items = by_topic[topic]
        random.shuffle(items)
        take = items[:DC_PER_TOPIC]
        if len(items) > DC_PER_TOPIC:
            rep.add("dc: tolti per bilanciamento", len(items) - DC_PER_TOPIC)
        for msgs in take:
            chosen.append(("dc:" + topic, msgs))
        rep.say("   %-40s disponibili %6d  tenuti %5d" % (topic[:40], len(items), len(take)))
    rep.say("dialoghi da due-chiacchiere nel corpus: %d" % len(chosen))

    # ordering: due-chiacchiere first, then the clean corpus without its held-out part, then the held-out part
    random.shuffle(chosen)
    head = [{"domain": d, "source": "dc", "messages": m} for d, m in chosen]
    body = clean[:-HOLDOUT]
    tail = clean[-HOLDOUT:]
    rows = head + body + tail

    os.makedirs(OUT, exist_ok=True)
    out_path = os.path.join(OUT, "corpus_dc.jsonl")
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        for r in rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")

    rep.say("")
    rep.say("RISULTATO: %d dialoghi in %s" % (len(rows), out_path))
    rep.say("   di cui due-chiacchiere: %d, corpus v3: %d" % (len(head), len(body) + len(tail)))
    rep.say("   validazione (ultimi %d): identica al corpus v3" % HOLDOUT)
    rep.say("")
    rep.say("scarti e conteggi:")
    for key, n in rep.counts.most_common():
        rep.say("   %-40s %8d" % (key, n))
    with open(os.path.join(OUT, "rapporto.txt"), "w", encoding="utf-8") as f:
        f.write(rep.text())
    sys.stdout.write(rep.text())


if __name__ == "__main__":
    main()
