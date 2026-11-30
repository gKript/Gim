#!/usr/bin/env python3
"""
controllo_regole.py - automatic checks of the Gim rules (see CLAUDE.md).

The rules written in CLAUDE.md are read by the model, but a model can forget them.
This script turns the mechanical rules into checks that always run:

  --hook-bash    Claude Code PreToolUse hook (Bash): blocks builds made without gkmake
                 ("cmake --build" and "ninja"). The model gets the reason and retries with gkmake.
  --hook-edit    Claude Code PostToolUse hook (Edit|Write): on a library file (src/, include/)
                 reports printf/cout/puts in the new text, the standard library (std::, fopen, malloc,
                 popen) used without a comment that gives the reason, and a new .cc/.h missing from Makefile.am.
  --hook-prompt  Claude Code UserPromptSubmit hook: at every message of the user, gives the model the
                 "Regole d'oro" of the project CLAUDE.md and the "Se sei Haiku" rules of the shared
                 CLAUDE.md (the folder above the project). The text is read from the files, so a change
                 of a rule is picked up at once. In a long session the rules stay fresh.
  --pre-commit   git pre-commit hook: the same checks on the staged files. Works for everybody,
                 also for commits made by hand.

Standard library only. The hook input arrives as JSON on stdin.
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NL = chr(10)

BUILD_TOOLS_BLOCKED = ("ninja", "ninja.exe")
MAKE_TOOLS_BLOCKED = ("make", "make.exe", "mingw32-make", "mingw32-make.exe", "xc8-cc", "xc8-cc.exe")   # build: only gkmake runs them
WRAPPERS = ("timeout", "nice", "env", "time", "command", "exec")
OUTPUT_CALLS = ("printf", "puts")          # standalone calls; sprintf, snprintf, fprintf are allowed
OUTPUT_STREAMS = ("std::cout", "std::cerr")
STD_CALLS = ("fopen", "malloc", "popen")   # standalone calls: Gim has gim_file_obj and gim_memory_obj
STD_NAMESPACE = "std::"
JUSTIFICATION_WORDS = ("standard library", "libreria standard")   # a comment with one of these explains the exception


# ------------------------------------------------------------------ helpers

def split_commands(command):
    """Splits a shell line into simple commands (on ; && || | and new lines)."""
    text = command
    for sep in ("&&", "||", ";", "|"):
        text = text.replace(sep, NL)
    return [part.strip() for part in text.split(NL) if part.strip()]


def first_program(tokens):
    """Returns (index, name) of the program a simple command runs, skipping VAR=x and wrappers."""
    i = 0
    while i < len(tokens):
        tok = tokens[i].strip("'" + '"')
        if "=" in tok and not tok.startswith("-") and tok.split("=", 1)[0].isidentifier():
            i += 1
            continue
        name = os.path.basename(tok).lower()
        if name in WRAPPERS:
            i += 1
            # skip the options and the duration of the wrapper (e.g. "timeout 280")
            while i < len(tokens) and (tokens[i].startswith("-") or tokens[i].replace(".", "").isdigit()):
                i += 1
            continue
        return i, name
    return -1, ""


def build_violation(command):
    """The reason why the command must be blocked, or None."""
    for simple in split_commands(command):
        tokens = simple.split()
        idx, name = first_program(tokens)
        if idx < 0:
            continue
        rest = tokens[idx + 1:]
        if name in BUILD_TOOLS_BLOCKED and "--version" not in rest:
            return "ninja"
        if name in MAKE_TOOLS_BLOCKED and "--version" not in rest:
            return name
        if name in ("cmake", "cmake.exe") and "--build" in rest:
            return "cmake --build"
    return None


def output_calls_in(text):
    """Lines of text that call printf/puts or write to std::cout/std::cerr (comments skipped)."""
    found = []
    for number, line in enumerate(text.splitlines(), 1):
        code = line.strip()
        if code.startswith("//") or code.startswith("*") or code.startswith("/*"):
            continue
        hit = False
        for stream in OUTPUT_STREAMS:
            if stream in code:
                hit = True
        for call in OUTPUT_CALLS:
            start = 0
            while True:
                pos = code.find(call, start)
                if pos < 0:
                    break
                before = code[pos - 1] if pos > 0 else " "
                after = code[pos + len(call):].lstrip()
                if not (before.isalnum() or before == "_") and after.startswith("("):
                    hit = True
                start = pos + len(call)
        if hit:
            found.append((number, code))
    return found


def is_comment(code):
    return code.startswith("//") or code.startswith("*") or code.startswith("/*")


def standalone_call(code, name):
    """True if code calls name( ... ) as a function of its own (not as part of a longer name)."""
    start = 0
    while True:
        pos = code.find(name, start)
        if pos < 0:
            return False
        before = code[pos - 1] if pos > 0 else " "
        after = code[pos + len(name):].lstrip()
        if not (before.isalnum() or before == "_") and after.startswith("("):
            return True
        start = pos + len(name)


def std_calls_in(text):
    """Lines of text that use the standard library (std::, fopen, malloc, popen), comments skipped."""
    found = []
    for number, line in enumerate(text.splitlines(), 1):
        code = line.strip()
        if is_comment(code):
            continue
        if STD_NAMESPACE in code or any(standalone_call(code, c) for c in STD_CALLS):
            found.append((number, code))
    return found


def file_justifies_std(path):
    """True if the file has a comment that explains why it uses the standard library."""
    try:
        with open(path, encoding="latin-1") as f:
            text = f.read().lower()
    except OSError:
        return False
    return any(word in text for word in JUSTIFICATION_WORDS)


def section(path, title, stop_prefixes):
    """The lines of a markdown file from the heading 'title' to the first line that starts with a stop prefix."""
    try:
        with open(path, encoding="utf-8") as f:
            lines = f.read().splitlines()
    except (OSError, UnicodeDecodeError):
        return ""
    out = []
    inside = False
    for line in lines:
        if not inside:
            if line.startswith(title):
                inside = True
                out.append(line)
            continue
        if any(line.startswith(p) for p in stop_prefixes):
            break
        out.append(line)
    return NL.join(out).strip()


def library_area(path):
    """'src' or 'include' if the file is a library .cc/.h of Gim, otherwise None."""
    try:
        rel = os.path.relpath(os.path.abspath(path), ROOT)
    except ValueError:          # another drive
        return None
    parts = rel.split(os.sep)
    if len(parts) != 2 or parts[0] not in ("src", "include"):
        return None
    if not (parts[1].endswith(".cc") or parts[1].endswith(".h")):
        return None
    return parts[0]


def missing_from_makefile(area, filename):
    makefile = os.path.join(ROOT, area, "Makefile.am")
    try:
        with open(makefile, encoding="latin-1") as f:
            text = f.read()
    except OSError:
        return False
    return filename not in text


# ------------------------------------------------------------------ hooks

def hook_bash(payload):
    command = (payload.get("tool_input") or {}).get("command") or ""
    what = build_violation(command)
    if what is None:
        return 0
    reason = ("Regola di Gim: la build si fa con gkmake (dalla cartella del progetto), non con "
              + what + ". Usa: gkmake  (opzioni: -c pulizia, -d documentazione). "
              "Se serve davvero " + what + ", spiega il motivo all'utente e chiedi conferma.")
    print(json.dumps({
        "hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": "deny",
            "permissionDecisionReason": reason,
        }
    }))
    return 0


def hook_edit(payload):
    tool_input = payload.get("tool_input") or {}
    path = tool_input.get("file_path") or ""
    area = library_area(path)
    if area is None:
        return 0
    problems = []
    filename = os.path.basename(path)
    if missing_from_makefile(area, filename):
        problems.append(filename + " non e' nella lista di " + area + "/Makefile.am: aggiungilo "
                        "(regola: i nuovi .cc/.h vanno anche in Makefile.am).")
    new_text = tool_input.get("new_string")
    if new_text is None:
        new_text = tool_input.get("content") or ""
    for number, code in output_calls_in(new_text):
        problems.append("promemoria: output diretto nel testo nuovo (riga " + str(number) + "): " + code[:100])
    if any("output diretto" in p for p in problems):
        problems.append("Se non e' voluto (es. una funzione di debug), usa il log di Gim: "
                        "gim_error->set(...) / Set(...) nella libreria, gimui_gim->error->app(...) nei tool di GimUI. "
                        "Se e' voluto, lascialo e dillo all'utente.")
    std_hits = std_calls_in(new_text)
    if std_hits and not file_justifies_std(path):
        number, code = std_hits[0]
        problems.append("promemoria: libreria standard nel testo nuovo (riga " + str(number) + "): " + code[:100]
                        + " -> regola 3: prima le classi di Gim (gim_file_obj, gim_memory_obj, gim_thread_obj...). "
                        "Se serve davvero, scrivi nel file un commento con il motivo, che contenga "
                        "'standard library' o 'libreria standard'.")
    if not problems:
        return 0
    print(json.dumps({"decision": "block", "reason": "Controllo regole Gim: " + " | ".join(problems)}))
    return 0


def hook_prompt(payload):
    """Gives the model the golden rules of the project and the Haiku rules, read from the CLAUDE.md files."""
    project_rules = section(os.path.join(ROOT, "CLAUDE.md"), "## Regole d'oro", ("## ", "**Controlli automatici"))
    haiku_rules = section(os.path.join(os.path.dirname(ROOT), "CLAUDE.md"), "## Se sei Haiku", ("## ",))
    parts = [p for p in (project_rules, haiku_rules) if p]
    if not parts:
        return 0
    text = ("Promemoria automatico delle regole (hook UserPromptSubmit, letto dai CLAUDE.md). "
            "Valgono per questa risposta: rispettale prima di agire." + NL + NL + (NL + NL).join(parts))
    print(json.dumps({
        "hookSpecificOutput": {
            "hookEventName": "UserPromptSubmit",
            "additionalContext": text,
        }
    }))
    return 0


# ------------------------------------------------------------------ git pre-commit

def git(*args):
    return subprocess.run(["git"] + list(args), cwd=ROOT, capture_output=True, text=True,
                          encoding="utf-8", errors="replace").stdout


def pre_commit():
    problems = []
    for path in git("diff", "--cached", "--name-only", "--diff-filter=A").splitlines():
        area = library_area(os.path.join(ROOT, path))
        if area and missing_from_makefile(area, os.path.basename(path)):
            problems.append(path + ": file nuovo, manca in " + area + "/Makefile.am")
    diff = git("diff", "--cached", "-U0", "--", "src", "include")
    current = ""
    added = []
    for line in diff.splitlines():
        if line.startswith("+++ "):
            current = line[6:] if line.startswith("+++ b/") else line[4:]
        elif line.startswith("+") and not line.startswith("+++"):
            added.append((current, line[1:]))
    for path, code in added:
        if library_area(os.path.join(ROOT, path)) and output_calls_in(code):
            problems.append(path + ": output diretto aggiunto -> " + code.strip()[:100])
    if not problems:
        return 0
    print("Controllo regole Gim: commit fermato." + NL)
    for p in problems:
        print("  - " + p)
    print(NL + "Correggi, oppure (solo se sei sicuro) committa con: git commit --no-verify")
    return 1


# ------------------------------------------------------------------ main

def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode == "--pre-commit":
        return pre_commit()
    try:
        payload = json.load(sys.stdin)
    except (ValueError, OSError):
        return 0            # a hook never stops the work because of its own input problem
    if mode == "--hook-bash":
        return hook_bash(payload)
    if mode == "--hook-edit":
        return hook_edit(payload)
    if mode == "--hook-prompt":
        return hook_prompt(payload)
    print("uso: controllo_regole.py --hook-bash | --hook-edit | --hook-prompt | --pre-commit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
