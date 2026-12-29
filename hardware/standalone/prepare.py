#!/usr/bin/env python3
"""Materialize Dream Synth OS from the pinned GPL upstream source; refuse drift."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def change(path, old, new, count=1):
    p=root/path
    s=p.read_text()
    if s.count(old)!=count:
        raise SystemExit(f"Unexpected upstream source: {path}: {old[:80]} ({s.count(old)} != {count})")
    p.write_text(s.replace(old,new))
def replace_brand(path):
    p=root/path
    s=p.read_text()
    for old,new in (("COMPUTE-","DREAMOS-"),("COMPUTE ","DREAMOS "),("COMPUTE|","DREAMOS|"),('"COMPUTE"','"DREAMOS"')):
        s=s.replace(old,new)
    p.write_text(s)
change("firmware/core/version.h", '#define COMPUTE_VERSION "0.9.6"', '#define COMPUTE_VERSION "0.5.1"')
change("firmware/usb/m6_service.h", '"COMPUTE|" COMPUTE_VERSION', '"DREAMOS|" COMPUTE_VERSION', 2)
change("firmware/core/compute.c", '"COMPUTE " COMPUTE_VERSION', '"DREAMOS " COMPUTE_VERSION', 2)
change("firmware/core/compute.c", 'sizeof("COMPUTE ")', 'sizeof("DREAMOS ")')
for file in ("tools/build.sh","tools/check_layout.py","tools/build_artifacts.py","tools/pxpkg.py","tests/package.py"):
    replace_brand(file)
change("web/pxpkg.js", 'entry.firmware!=="COMPUTE"', '!["COMPUTE","DREAMOS"].includes(entry.firmware)', 2)
change("web/firmware-info.js", 'product!=="COMPUTE"', '!["COMPUTE","DREAMOS"].includes(product)')
# The public device protocol ID describes the board and loader, not the OS brand.
# Preserve it, but require our independent brand/version at the installer boundary.
change("web/stock-plan.js", 'const target=factoryLibrary(clean,build.llfxAbi==="1.6");', '''let target=factoryLibrary(clean,build.llfxAbi==="1.6");
    if (build.factorySeed) {
      require(build.firmwareBrand==="DREAMOS" && !modern && u32(archive,8)===0x856014,
        "Unsupported Dream Synth OS factory target.");
      target=build.factorySeed(target);
    }''')
change("web/stock.js", '"Install COMPUTE "+build.version', '"Install "+(build.firmwareBrand==="DREAMOS"?"Dream Synth OS":"COMPUTE")+" "+build.version')
change("web/stock.js", 'check(info?.layout===build.layout && info.profile===build.profile &&', 'check((!build.firmwareBrand || info?.product===build.firmwareBrand) && info?.layout===build.layout && info.profile===build.profile &&', 2)
