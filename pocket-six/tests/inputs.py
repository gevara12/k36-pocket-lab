"""Build test-only inputs independently of the shipping binaries."""
import json
from pathlib import Path
import sys
import warehouse
import mirror

with Path(sys.argv[1]).open("w") as f:
    print("#pragma once\n#include <vector>\nnamespace test {",file=f)
    print("inline const char* const pushes[]={",file=f)
    for path in warehouse.solutions:
        print(json.dumps(path)+",",file=f)
    print("};\ninline const std::vector<int> turns[]={",file=f)
    for mirrors in mirror.solutions:
        print("{"+",".join(map(str,mirrors))+"},",file=f)
    print("};\n}",file=f)
