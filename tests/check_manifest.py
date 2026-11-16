"""Check the independently exported, language-neutral CORE-92/93 fixture."""
import json
from pathlib import Path
import subprocess
import sys
expected = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
actual = json.loads(subprocess.check_output([sys.argv[1]], text=True, encoding="utf-8"))
if actual != expected:
    raise SystemExit("C++ builtin manifest differs from the portable requirement fixture")
print("All builtin identities, types, owners, required flags, shapes and targets agree")
