#!/usr/bin/env python3
"""Print a source file the way OPENSTEP's compiler sees it: the branches that
only exist off OPENSTEP (#else of #ifdef OPENSTEP, and #ifndef OPENSTEP) are
blanked, line numbers kept.  Used by lint_openstep.sh so macOS-only code is not
held to 1996 rules.  Usage: ostep_view.py OUTDIR FILE...  (writes OUTDIR/FILE)"""
import re, sys

def view(path):
    out, stack = [], []          # stack of (kind, keep) for nested conditionals
    for line in open(path, encoding="latin-1"):
        m = re.match(r'\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)', line)
        if m:
            d, arg = m.group(1), m.group(2).strip()
            if d in ("ifdef", "ifndef", "if"):
                is_os = arg.startswith("OPENSTEP") or arg.startswith("defined(OPENSTEP)")
                keep = True
                if is_os and d == "ifndef": keep = False
                if is_os and d == "if" and arg.startswith("!"): keep = False
                stack.append([is_os, keep])
            elif d == "else" and stack:
                if stack[-1][0]: stack[-1][1] = not stack[-1][1]
            elif d == "endif" and stack:
                stack.pop()
            out.append(line)
            continue
        out.append(line if all(k for _, k in stack) else "\n")
    return "".join(out)

import os
outdir = sys.argv[1]
for p in sys.argv[2:]:
    dest = os.path.join(outdir, p)
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    open(dest, "w", encoding="latin-1").write(view(p))
