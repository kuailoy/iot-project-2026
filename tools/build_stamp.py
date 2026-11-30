"""Give every FIRST_SETUP=1 build its own stamp (generated/BuildStamp.h).

PlatformIO pre-script. With -D FIRST_SETUP=1 the firmware forgets the saved
settings on its first start, once per upload (Settings.cpp compares the stamp
with the one saved in flash). The stamp is the build time, so uploading the
same code again starts the first setup again too.

With FIRST_SETUP=0 the stamp is empty and the file stays the same, so normal
builds don't recompile anything because of it.
"""

import re
import time
from pathlib import Path

Import("env")

flags = " ".join(env.GetProjectOption("build_flags", []))
first_setup = re.search(r"-D\s*FIRST_SETUP=1\b", flags) is not None
stamp = time.strftime("%Y%m%d-%H%M%S") if first_setup else ""

out_dir = Path(env.subst("$BUILD_DIR")) / "generated"
header = out_dir / "BuildStamp.h"
text = "\n".join([
    "// Made by tools/build_stamp.py, don't edit",
    "#pragma once",
    '#define BUILD_STAMP "{}"'.format(stamp),
    "",
])

out_dir.mkdir(parents=True, exist_ok=True)
if not header.exists() or header.read_text() != text:
    header.write_text(text)
if first_setup:
    print("FIRST_SETUP=1: this firmware starts with the first setup (stamp {})".format(stamp))

env.Append(CPPPATH=[str(out_dir)])
