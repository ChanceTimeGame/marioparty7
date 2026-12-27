#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GP7E01",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--no-asm",
    action="store_true",
    help="don't incorporate .s files from asm directory",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.progress = args.progress
# A plain `ninja` compiles every source, links and checks build.sha1. The objdiff report and the
# progress printout re-diff all 652 units (about 25 s of CPU per build), so they are a separate
# target: `ninja progress`.
config.progress_in_default = False
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-1"
config.compilers_tag = "20240706"
config.dtk_tag = "v1.3.0"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.0"
config.wibo_tag = "0.6.11"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
    f"--defsym VERSION_{config.version}",
]
# Modules whose original link kept everything: functions whose every call was inlined and
# unreferenced local statics (sqrtf's _half/_three) are still in the shipped REL.
config.rel_no_strip_partial = ["mdsel7dll", "mdparty7dll", "m786dll", "w01Dll", "bdresultdll", "m755dll", "mggachidll", "mgkachidll", "mgicedll", "mgdecadll", "mgmitsudll", "actmanDLL", "m701DLL", "m702DLL", "m703Dll", "m709DLL", "m725DLL", "m726DLL", "m727DLL", "m735DLL", "m739DLL", "m741DLL", "m748DLL", "m749DLL", "m750dll", "m751DLL", "m752DLL", "m753DLL", "m761DLL", "m762dll", "m777DLL", "m778Dll", "m780Dll", "m781DLL", "m783DLL", "m784DLL", "m789Dll", "m790dll", "w06Dll", "m722DLL", "m775dll", "m782DLL", "w10Dll", "m711DLL", "m756DLL", "resultsdll", "mgfreedll", "selmenuDll", "mdsing7dll", "mdmini7dll", "mdmic7dll", "w03Dll", "endingdll", "m723dll", "mdoption7dll"]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    # "-W all",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-O0,p",
    "-char unsigned",
    "-fp_contract off",
    "-sdata 0",
    "-sdata2 0",
    "-pool off",
    "-DMATH_EXPORT_CONST",
]

# Game flags
cflags_game = [
    *cflags_base,
    "-O0,p",
    "-char unsigned",
    "-fp_contract off",
]

# Game flags
cflags_board = [
    *cflags_base,
    "-O0,p",
    "-char unsigned",
    "-fp_contract off",
]

# Zlib flags
cflags_zlib = [
    *cflags_base,
    "-O0,p",
    "-fp_contract off",
]

# Game flags
cflags_libhu = [
    *cflags_base,
    "-O0,p",
    "-char unsigned",
    "-fp_contract off",
]

# Game flags
cflags_msm = [
    *cflags_base,
]
config.linker_version = "GC/2.6"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_base,
        "host": False,
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "host": True,
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "host": False,
        "progress_category": "sdk",  # str | List[str]
        "objects": [
            Object(NonMatching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
        ],
    },
    {
        "lib": "Game",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "host": False,
        "objects": [
            Object(Matching, "game/frand.c"),
            Object(Matching, "game/main.c"),
            Object(Matching, "game/pad.c"),
            Object(Matching, "game/dvd.c"),
            Object(Matching, "game/data.c"),
            Object(Matching, "game/decode.c"),
            Object(Matching, "game/font.c"),
            Object(Matching, "game/init.c"),
            Object(Matching, "game/jmp.c"),
            Object(Matching, "game/malloc.c"),
            Object(Matching, "game/memory.c"),
            Object(Matching, "game/printfunc.c"),
            Object(Matching, "game/process.c"),
            Object(Matching, "game/sprman.c"),
            Object(Matching, "game/sprput.c"),
            Object(Matching, "game/hsfload.c"),
            Object(Matching, "game/hsfdraw.c"),
            Object(Matching, "game/hsfmotion.c"),
            Object(Matching, "game/hsfman.c"),
            Object(Matching, "game/hsfex.c"),
            Object(Matching, "game/hsfanim.c"),
            Object(Matching, "game/perf.c"),
            Object(Matching, "game/objmain.c"),
            Object(Matching, "game/fault.c"),
            Object(Matching, "game/gamework.c"),
            Object(Matching, "game/objsysobj.c"),
            Object(Matching, "game/objdll.c"),
            Object(Matching, "game/audio.c"),
            Object(Matching, "game/EnvelopeExec.c"),
            Object(Matching, "game/gamemes.c"),
            Object(Matching, "game/esprite.c"),
            Object(Matching, "game/ovllist.c"),
            Object(Matching, "game/ClusterExec.c"),
            Object(Matching, "game/ShapeExec.c"),
            Object(Matching, "game/wipe.c"),
            Object(Matching, "game/window.c"),
            Object(Matching, "game/card.c"),
            Object(Matching, "game/armem.c"),
            Object(Matching, "game/charman.c"),
            Object(Matching, "game/mapspace.c"),
            Object(Matching, "game/THPSimple.c"),
            Object(Matching, "game/THPDraw.c"),
            Object(Matching, "game/thpmain.c"),
            Object(Matching, "game/mgdata.c"),
            Object(Matching, "game/flag.c"),
            Object(Matching, "game/objsub.c"),
            Object(Matching, "game/saveload.c"),
            Object(Matching, "game/sreset.c"),
            Object(Matching, "game/mgtimer.c"),
            Object(Matching, "game/mgscore.c"),
            Object(Matching, "game/seqman.c"),
            Object(Matching, "game/colman.c"),
            Object(Matching, "game/actman.c"),
            Object(Matching, "game/mggamemes.c"),
            Object(Matching, "game/mic.c"),
            Object(Matching, "game/kerent.c"),
        ],
    },
    {
        "lib": "zlib",
        "mw_version": config.linker_version,
        "cflags": cflags_zlib,
        "host": False,
        "objects": [
            Object(NonMatching, "zlib/adler32.c"),
            Object(NonMatching, "zlib/inflate.c"),
            Object(NonMatching, "zlib/infblock.c"),
            Object(NonMatching, "zlib/infcodes.c"),
            Object(NonMatching, "zlib/infutil.c"),
            Object(NonMatching, "zlib/inftrees.c"),
            Object(NonMatching, "zlib/inffast.c"),
            Object(NonMatching, "zlib/zutil.c"),
        ],
    },
    {
        "lib": "board",
        "mw_version": config.linker_version,
        "cflags": cflags_board,
        "host": False,
        "objects": [
            Object(Matching, "board/pausewatch.c"),
            Object(Matching, "board/main.c"),
            Object(Matching, "board/math.c"),
            Object(Matching, "board/camera.c"),
            Object(Matching, "board/player.c", extra_cflags=["-O3,p", "-opt", "nopeephole"]),
            Object(Matching, "board/modeleff.c"),
            Object(Matching, "board/model.c"),
            Object(Matching, "board/window.c"),
            Object(Matching, "board/audio.c"),
            Object(Matching, "board/comchoice.c"),
            Object(Matching, "board/scroll.c"),
            Object(Matching, "board/masu.c"),
            Object(Matching, "board/coin.c"),
            Object(Matching, "board/star.c"),
            Object(Matching, "board/padall.c"),
            Object(Matching, "board/sai.c", extra_cflags=["-O4,p", "-schedule off", "-opt", "nopeephole"]),
            Object(Matching, "board/status.c"),
            Object(Matching, "board/opening.c"),
            Object(Matching, "board/pause.c"),
            Object(Matching, "board/tutorial.c"),
            Object(Matching, "board/capselect.c"),
            Object(Matching, "board/capitem.c"),
            Object(Matching, "board/capmasu.c"),
            Object(Matching, "board/captrap.c"),
            Object(Matching, "board/capspecial.c"),
            Object(Matching, "board/capevent.c"),
            Object(Matching, "board/capsule.c"),
            Object(Matching, "board/capmain.c"),
            Object(Matching, "board/shopevent.c"),
            Object(Matching, "board/guide.c"),
            Object(Matching, "board/branch.c"),
            Object(Matching, "board/mgcall.c"),
            Object(Matching, "board/effectold.c"),
            Object(Matching, "board/effect.c", extra_cflags=["-O3,p", "-opt", "nopeephole"]),
            Object(Matching, "board/pauseconfig.c"),
            Object(Matching, "board/gate.c"),
            Object(Matching, "board/last5.c"),
            Object(Matching, "board/telop.c"),
            Object(Matching, "board/wipe.c"),
            Object(Matching, "board/single.c"),
            Object(Matching, "board/malloc.c"),
        ],
    },
    {
        "lib": "libhu",
        "mw_version": config.linker_version,
        "cflags": cflags_libhu,
        "host": False,
        "objects": [
            Object(Matching, "libhu/setvf.c"),
            Object(Matching, "libhu/subvf.c"),
        ],
    },
    {
        "lib": "msm",
        "mw_version": "GC/1.2.5",
        "cflags": cflags_msm,
        "host": False,
        "objects": [
            Object(Matching, "msm/msmsys.c"),
            Object(Matching, "msm/msmmem.c"),
            Object(Matching, "msm/msmfio.c"),
            Object(Matching, "msm/msmmus.c"),
            Object(Matching, "msm/msmse.c"),
            Object(Matching, "msm/msmstream.c"),
        ],
    },
    Rel(
        "m763dll",
        objects=[
            Object(Matching, "REL/m763dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m763dll/main.c"),
            Object(
                Matching,
                "REL/m763dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m723dll",
        objects=[
            Object(Matching, "REL/m723dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m723dll/main.c"),
            Object(Matching, "REL/m723dll/util.c"),
            Object(Matching, "REL/m723dll/camera.c"),
            Object(Matching, "REL/m723dll/coll.c"),
            Object(Matching, "REL/m723dll/water.c"),
            Object(Matching, "REL/m723dll/ship.c"),
            Object(Matching, "REL/m723dll/boat.c"),
            Object(Matching, "REL/m723dll/stage.c"),
            Object(Matching, "REL/m723dll/part.c"),
            Object(Matching, "REL/m723dll/back.c"),
            Object(Matching, "REL/m723dll/splash.c"),
            Object(Matching, "REL/m723dll/ptmf.c"),
            Object(
                Matching,
                "REL/m723dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m742Dll",
        objects=[
            Object(Matching, "REL/m742Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m742Dll/main.c"),
            Object(
                Matching,
                "REL/m742Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m743dll",
        objects=[
            Object(Matching, "REL/m743dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m743dll/main.c"),
            Object(
                Matching,
                "REL/m743dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m780Dll",
        objects=[
            Object(Matching, "REL/m780Dll/main.c"),
            Object(Matching, "REL/m780Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m780Dll/effect.c"),
            Object(
                Matching,
                "REL/m780Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "actmanDLL",
        objects=[
            Object(Matching, "REL/actmanDLL/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/actmanDLL/main.c"),
        ],
    ),
    Rel(
        "instdll",
        objects=[
            Object(Matching, "REL/instdll/main.c"),
            Object(Matching, "REL/instdll/mesgrp.c"),
            Object(
                Matching,
                "REL/instdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m778Dll",
        objects=[
            Object(Matching, "REL/m778Dll/main.c"),
            Object(Matching, "REL/executor.c"),
            Object(
                Matching,
                "REL/m778Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m776Dll",
        objects=[
            Object(NonMatching, "REL/m776Dll/head.c"),
            Object(Matching, "REL/m776Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m776Dll/main.c"),
            Object(
                Matching,
                "REL/m776Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m776Dll/main2.c"),
        ],
    ),
    Rel(
        "m739DLL",
        objects=[
            Object(NonMatching, "REL/m739DLL/main.c"),
            Object(
                Matching,
                "REL/m739DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m739DLL/shadow.c"),
            Object(Matching, "REL/m739DLL/executor.c"),
            Object(Matching, "REL/m739DLL/thread_timer.c"),
        ],
    ),
    Rel(
        "m779DLL",
        objects=[
            Object(NonMatching, "REL/m779DLL/main.c", extra_cflags=["-relax_pointers"]),
            Object(
                Matching,
                "REL/m779DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m779DLL/unit2.c", extra_cflags=["-relax_pointers"]),
            Object(Matching, "REL/m779DLL/executor.c"),
            Object(NonMatching, "REL/m779DLL/unit3.c", extra_cflags=["-relax_pointers"]),
        ],
    ),
    Rel(
        "m777DLL",
        objects=[
            Object(NonMatching, "REL/m777DLL/main.c"),
            Object(
                Matching,
                "REL/m777DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m777DLL/shadow.c"),
            Object(Matching, "REL/m777DLL/executor.c"),
            Object(Matching, "REL/m777DLL/thread_timer.c"),
        ],
    ),
    Rel(
        "m785Dll",
        objects=[
            Object(NonMatching, "REL/m785Dll/main.c"),
            Object(
                Matching,
                "REL/m785Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m709DLL",
        objects=[
            Object(NonMatching, "REL/m709DLL/main.c"),
            Object(
                Matching,
                "REL/m709DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m709DLL/executor.c"),
            Object(Matching, "REL/m709DLL/thread.c"),
        ],
    ),
    Rel(
        "m702DLL",
        objects=[
            Object(NonMatching, "REL/m702DLL/main.c"),
            Object(
                Matching,
                "REL/m702DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m702DLL/extra.c"),
            Object(Matching, "REL/m702DLL/executor.c"),
            Object(Matching, "REL/m702DLL/thread.c"),
        ],
    ),
    Rel(
        "m751DLL",
        objects=[
            Object(NonMatching, "REL/m751DLL/main.c"),
            Object(
                Matching,
                "REL/m751DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m751DLL/executor.c"),
            Object(Matching, "REL/m751DLL/thread.c"),
            Object(Matching, "REL/m751DLL/timer.c"),
        ],
    ),
    Rel(
        "m701DLL",
        objects=[
            Object(NonMatching, "REL/m701DLL/main.c"),
            Object(
                Matching,
                "REL/m701DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m701DLL/extra.c"),
            Object(Matching, "REL/m701DLL/executor.c"),
            Object(Matching, "REL/m701DLL/thread.c"),
        ],
    ),
    Rel(
        "m745DLL",
        objects=[
            Object(NonMatching, "REL/m745DLL/main.c"),
            Object(
                Matching,
                "REL/m745DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m745DLL/extra.c"),
            Object(Matching, "REL/m745DLL/executor.c"),
            Object(NonMatching, "REL/m745DLL/thread.c"),
        ],
    ),
    Rel(
        "m711DLL",
        objects=[
            Object(NonMatching, "REL/m711DLL/main.c"),
            Object(
                Matching,
                "REL/m711DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m711DLL/shadow.c"),
            Object(Matching, "REL/m711DLL/executor.c"),
            Object(Matching, "REL/m711DLL/thread.c"),
        ],
    ),
    Rel(
        "m752DLL",
        objects=[
            Object(NonMatching, "REL/m752DLL/main.c", extra_cflags=["-relax_pointers"]),
            Object(
                Matching,
                "REL/m752DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m752DLL/lib.c"),
            Object(Matching, "REL/m752DLL/executor.c"),
            Object(Matching, "REL/m752DLL/thread.c"),
        ],
    ),
    Rel(
        "m722DLL",
        objects=[
            Object(NonMatching, "REL/m722DLL/main.c"),
            Object(
                Matching,
                "REL/m722DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m722DLL/lib.c"),
            Object(Matching, "REL/m722DLL/executor.c"),
            Object(Matching, "REL/m722DLL/thread.c"),
        ],
    ),
    Rel(
        "m730DLL",
        objects=[
            Object(NonMatching, "REL/m730DLL/main.c"),
            Object(
                Matching,
                "REL/m730DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m730DLL/shadow.c"),
            Object(Matching, "REL/m730DLL/executor.c"),
            Object(NonMatching, "REL/m730DLL/thread.c"),
        ],
    ),
    Rel(
        "m784DLL",
        objects=[
            Object(NonMatching, "REL/m784DLL/main.c"),
            Object(
                Matching,
                "REL/m784DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m784DLL/executor.c"),
            Object(Matching, "REL/m784DLL/thread.c"),
        ],
    ),
    Rel(
        "m731DLL",
        objects=[
            Object(NonMatching, "REL/m731DLL/main.c"),
            Object(
                Matching,
                "REL/m731DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m731DLL/executor.c"),
            Object(NonMatching, "REL/m731DLL/thread.c"),
        ],
    ),
    Rel(
        "m753DLL",
        objects=[
            Object(NonMatching, "REL/m753DLL/main.c"),
            Object(
                Matching,
                "REL/m753DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m753DLL/executor.c"),
            Object(Matching, "REL/m753DLL/thread.c"),
        ],
    ),
    Rel(
        "m737DLL",
        objects=[
            Object(NonMatching, "REL/m737DLL/main.c"),
            Object(
                Matching,
                "REL/m737DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m737DLL/mid.c"),
            Object(Matching, "REL/m737DLL/executor.c"),
            Object(NonMatching, "REL/m737DLL/tail.c"),
        ],
    ),
    Rel(
        "m748DLL",
        objects=[
            Object(NonMatching, "REL/m748DLL/main.c"),
            Object(
                Matching,
                "REL/m748DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m748DLL/executor.c"),
            Object(Matching, "REL/m748DLL/thread.c"),
        ],
    ),
    Rel(
        "m708DLL",
        objects=[
            Object(NonMatching, "REL/m708DLL/main.c"),
            Object(
                Matching,
                "REL/m708DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m708DLL/mid.c"),
            Object(Matching, "REL/m708DLL/executor.c"),
            Object(NonMatching, "REL/m708DLL/tail.c"),
        ],
    ),
    Rel(
        "m746dll",
        objects=[
            Object(Matching, "REL/m746dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m746dll/main.c"),
            Object(
                Matching,
                "REL/m746dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m712dll",
        objects=[
            Object(Matching, "REL/m712dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m712dll/main.c"),
            Object(
                Matching,
                "REL/m712dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m738Dll",
        objects=[
            Object(Matching, "REL/m738Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m738Dll/main.c"),
            Object(
                Matching,
                "REL/m738Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m727DLL",
        objects=[
            Object(NonMatching, "REL/m727DLL/main.c", extra_cflags=["-relax_pointers"]),
            Object(
                Matching,
                "REL/m727DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m727DLL/mid.c", extra_cflags=["-relax_pointers"]),
            Object(Matching, "REL/m727DLL/executor.c"),
            Object(Matching, "REL/m727DLL/thread.c"),
            Object(Matching, "REL/m727DLL/timer.c"),
        ],
    ),
    Rel(
        "m756DLL",
        objects=[
            Object(NonMatching, "REL/m756DLL/main.c"),
            Object(
                Matching,
                "REL/m756DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m756DLL/tail.c"),
            Object(Matching, "REL/m756DLL/executor.c"),
            Object(Matching, "REL/m756DLL/thread.c"),
        ],
    ),
    Rel(
        "m761DLL",
        objects=[
            Object(NonMatching, "REL/m761DLL/main.c", extra_cflags=["-relax_pointers"]),
            Object(
                Matching,
                "REL/m761DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m761DLL/executor.c"),
            Object(Matching, "REL/m761DLL/thread.c"),
            Object(Matching, "REL/m761DLL/tail.c"),
        ],
    ),
    Rel(
        "m706Dll",
        objects=[
            Object(Matching, "REL/m706Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m706Dll/main.c"),
            Object(
                Matching,
                "REL/m706Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "bootDll",
        objects=[
            Object(Matching, "REL/bootDll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/bootDll/main.c"),
            Object(Matching, "REL/bootDll/language.c"),
            Object(
                Matching,
                "REL/bootDll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "bootmp7Dll",
        objects=[
            Object(Matching, "REL/bootmp7Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/bootmp7Dll/main.c"),
            Object(Matching, "REL/bootmp7Dll/opening.c"),
            Object(Matching, "REL/bootmp7Dll/language.c"),
            Object(
                Matching,
                "REL/bootmp7Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "resultdll",
        objects=[
            Object(Matching, "REL/resultdll/main.c"),
            Object(
                Matching,
                "REL/resultdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdsing7dll",
        objects=[
            Object(Matching, "REL/mdsing7dll/main.c"),
            Object(Matching, "REL/mdsing7dll/sub.c"),
            Object(
                Matching,
                "REL/mdsing7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "resultsdll",
        objects=[
            Object(Matching, "REL/resultsdll/main.c"),
            Object(
                Matching,
                "REL/resultsdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "bdresultdll",
        objects=[
            Object(Matching, "REL/bdresultdll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/bdresultdll/main.c"),
            Object(Matching, "REL/bdresultdll/sub.c"),
            Object(Matching, "REL/bdresultdll/effect.c"),
            Object(Matching, "REL/bdresultdll/host.c"),
            Object(
                Matching,
                "REL/bdresultdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "staffdll",
        objects=[
            Object(Matching, "REL/staffdll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/staffdll/main.c"),
            Object(
                Matching,
                "REL/staffdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdparty7dll",
        objects=[
            Object(Matching, "REL/mdparty7dll/main.c"),
            Object(Matching, "REL/mdparty7dll/sub.c"),
            Object(
                Matching,
                "REL/mdparty7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w10Dll",
        objects=[
            Object(Matching, "REL/w10Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/w10Dll/main.c"),
            Object(
                Matching,
                "REL/w10Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdmic7dll",
        objects=[
            Object(Matching, "REL/mdmic7dll/main.c"),
            Object(Matching, "REL/mdmic7dll/sub.c"),
            Object(
                Matching,
                "REL/mdmic7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m704dll",
        objects=[
            Object(Matching, "REL/m704dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m704dll/main.c"),
            Object(
                Matching,
                "REL/m704dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgfreedll",
        objects=[
            Object(Matching, "REL/mgfreedll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/mgfreedll/main.c"),
            Object(Matching, "REL/mgfreedll/message.c"),
            Object(Matching, "REL/mgfreedll/list.c"),
            Object(
                Matching,
                "REL/mgfreedll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m705dll",
        objects=[
            Object(Matching, "REL/m705dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m705dll/main.c"),
            Object(
                Matching,
                "REL/m705dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "endingdll",
        objects=[
            Object(Matching, "REL/endingdll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/endingdll/main.c"),
            Object(
                Matching,
                "REL/endingdll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w05dll",
        objects=[
            Object(Matching, "REL/w05dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/w05dll/main.c"),
            Object(
                Matching,
                "REL/w05dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgriverDll",
        objects=[
            Object(Matching, "REL/mgriverDll/main.c"),
            Object(
                Matching,
                "REL/mgriverDll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgicedll",
        objects=[
            Object(Matching, "REL/mgicedll/main.c"),
            Object(Matching, "REL/mgicedll/sub.c", extra_cflags=["-O4,p", "-schedule off", "-opt", "nopeephole"]),
            Object(
                Matching,
                "REL/mgicedll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "fileseldll",
        objects=[
            Object(Matching, "REL/fileseldll/main.c"),
            Object(Matching, "REL/fileseldll/saveload.c"),
            Object(
                Matching,
                "REL/fileseldll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdsel7dll",
        objects=[
            Object(Matching, "REL/mdsel7dll/main.c"),
            Object(Matching, "REL/mdsel7dll/sub.c"),
            Object(
                Matching,
                "REL/mdsel7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdbank7dll",
        objects=[
            Object(NonMatching, "REL/mdbank7dll/main.c"),
            Object(
                Matching,
                "REL/mdbank7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m717dll",
        objects=[
            Object(Matching, "REL/m717dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m717dll/main.c"),
            Object(
                Matching,
                "REL/m717dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m714dll",
        objects=[
            Object(Matching, "REL/m714dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m714dll/main.c"),
            Object(
                Matching,
                "REL/m714dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m740dll",
        objects=[
            Object(Matching, "REL/m740dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m740dll/setup.c"),
            Object(Matching, "REL/m740dll/main.c"),
            Object(
                Matching,
                "REL/m740dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m728dll",
        objects=[
            Object(Matching, "REL/m728dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m728dll/main.c"),
            Object(
                Matching,
                "REL/m728dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m721dll",
        objects=[
            Object(Matching, "REL/m721dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m721dll/main.c"),
            Object(
                Matching,
                "REL/m721dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m760dll",
        objects=[
            Object(Matching, "REL/m760dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m760dll/main.c"),
            Object(
                Matching,
                "REL/m760dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m786dll",
        objects=[
            Object(Matching, "REL/m786dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m786dll/main.c"),
            Object(Matching, "REL/m786dll/ai.c"),
            Object(
                Matching,
                "REL/m786dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m716DLL",
        objects=[
            Object(NonMatching, "REL/m716DLL/main.c"),
            Object(
                Matching,
                "REL/m716DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m716DLL/thread.c"),
        ],
    ),
    Rel(
        "m782DLL",
        objects=[
            Object(NonMatching, "REL/m782DLL/main.c"),
            Object(
                Matching,
                "REL/m782DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m782DLL/thread.c"),
        ],
    ),
    Rel(
        "m791dll",
        objects=[
            Object(Matching, "REL/m791dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m791dll/main.c"),
            Object(
                Matching,
                "REL/m791dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m788dll",
        objects=[
            Object(Matching, "REL/m788dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m788dll/main.c"),
            Object(
                Matching,
                "REL/m788dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m789Dll",
        objects=[
            Object(Matching, "REL/m789Dll/executor.c", source="REL/m789Dll/executor.c"),
            Object(NonMatching, "REL/m789Dll/main.c"),
            Object(
                Matching,
                "REL/m789Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m735DLL",
        objects=[
            Object(NonMatching, "REL/m735DLL/main.c", extra_cflags=["-relax_pointers"]),
            Object(
                Matching,
                "REL/m735DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m735DLL/scorebox.c"),
            Object(Matching, "REL/m735DLL/executor.c"),
            Object(Matching, "REL/m735DLL/thread.c"),
        ],
    ),
    Rel(
        "m736dll",
        objects=[
            Object(Matching, "REL/m736dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m736dll/main.c"),
            Object(
                Matching,
                "REL/m736dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m790dll",
        objects=[
            Object(Matching, "REL/m790dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m790dll/main.c"),
            Object(Matching, "REL/m790dll/util.c"),
            Object(
                Matching,
                "REL/m790dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m744dll",
        objects=[
            Object(Matching, "REL/m744dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m744dll/main.c"),
            Object(
                Matching,
                "REL/m744dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m715dll",
        objects=[
            Object(Matching, "REL/m715dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m715dll/main.c"),
            Object(
                Matching,
                "REL/m715dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m707Dll",
        objects=[
            Object(Matching, "REL/m707Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m707Dll/main.c"),
            Object(
                Matching,
                "REL/m707Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m710Dll",
        objects=[
            Object(Matching, "REL/m710Dll/executor.c"),
            Object(NonMatching, "REL/m710Dll/main.c"),
            Object(
                Matching,
                "REL/m710Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m703Dll",
        objects=[
            Object(Matching, "REL/m703Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m703Dll/main.c"),
            Object(Matching, "REL/m703Dll/timer.c"),
            Object(
                Matching,
                "REL/m703Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m762dll",
        objects=[
            Object(Matching, "REL/m762dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m762dll/main.c"),
            Object(
                Matching,
                "REL/m762dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m713dll",
        objects=[
            Object(Matching, "REL/m713dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m713dll/main.c"),
            Object(
                Matching,
                "REL/m713dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m720DLL",
        objects=[
            Object(NonMatching, "REL/m720DLL/main.c"),
            Object(
                Matching,
                "REL/m720DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m720DLL/executor.c"),
            Object(NonMatching, "REL/m720DLL/thread.c"),
            Object(NonMatching, "REL/m720DLL/timer.c"),
        ],
    ),
    Rel(
        "m729dll",
        objects=[
            Object(Matching, "REL/m729dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m729dll/main.c"),
            Object(Matching, "REL/m729dll/com.c"),
            Object(
                Matching,
                "REL/m729dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m732DLL",
        objects=[
            Object(NonMatching, "REL/m732DLL/main.c"),
            Object(
                Matching,
                "REL/m732DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m732DLL/executor.c"),
            Object(NonMatching, "REL/m732DLL/thread.c"),
        ],
    ),
    Rel(
        "m733dll",
        objects=[
            Object(Matching, "REL/m733dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m733dll/main.c"),
            Object(
                Matching,
                "REL/m733dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m734dll",
        objects=[
            Object(Matching, "REL/m734dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m734dll/main.c"),
            Object(
                Matching,
                "REL/m734dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m741DLL",
        objects=[
            Object(NonMatching, "REL/m741DLL/main.c"),
            Object(
                Matching,
                "REL/m741DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m741DLL/main2.c"),
            Object(Matching, "REL/m741DLL/executor.c"),
            Object(Matching, "REL/m741DLL/thread.c"),
        ],
    ),
    Rel(
        "m747dll",
        objects=[
            Object(Matching, "REL/m747dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m747dll/main.c"),
            Object(
                Matching,
                "REL/m747dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m750dll",
        objects=[
            Object(Matching, "REL/m750dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m750dll/main.c"),
            Object(Matching, "REL/m750dll/ptmf.c"),
            Object(
                Matching,
                "REL/m750dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m754dll",
        objects=[
            Object(Matching, "REL/m754dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m754dll/main.c"),
            Object(
                Matching,
                "REL/m754dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m755dll",
        objects=[
            Object(Matching, "REL/m755dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m755dll/main.c"),
            Object(
                Matching,
                "REL/m755dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m758dll",
        objects=[
            Object(Matching, "REL/m758dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m758dll/main.c"),
            Object(
                Matching,
                "REL/m758dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m759dll",
        objects=[
            Object(Matching, "REL/m759dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m759dll/main.c"),
            Object(
                Matching,
                "REL/m759dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m764dll",
        objects=[
            Object(Matching, "REL/m764dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m764dll/main.c"),
            Object(
                Matching,
                "REL/m764dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m765dll",
        objects=[
            Object(Matching, "REL/m765dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m765dll/main.c"),
            Object(
                Matching,
                "REL/m765dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m766dll",
        objects=[
            Object(Matching, "REL/m766dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m766dll/main.c"),
            Object(
                Matching,
                "REL/m766dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m767dll",
        objects=[
            Object(Matching, "REL/m767dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m767dll/main.c"),
            Object(
                Matching,
                "REL/m767dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m768dll",
        objects=[
            Object(Matching, "REL/m768dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m768dll/main.c"),
            Object(
                Matching,
                "REL/m768dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m769Dll",
        objects=[
            Object(Matching, "REL/m769Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m769Dll/main.c"),
            Object(
                Matching,
                "REL/m769Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w01Dll",
        objects=[
            Object(Matching, "REL/w01Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/w01Dll/main.c"),
            Object(
                Matching,
                "REL/w01Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w03Dll",
        objects=[
            Object(Matching, "REL/w03Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/w03Dll/main.c"),
            Object(
                Matching,
                "REL/w03Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w04Dll",
        objects=[
            Object(Matching, "REL/w04Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/w04Dll/main.c"),
            Object(
                Matching,
                "REL/w04Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w06Dll",
        objects=[
            Object(Matching, "REL/w06Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/w06Dll/main.c"),
            Object(
                Matching,
                "REL/w06Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "selmenuDll",
        objects=[
            Object(Matching, "REL/selmenuDll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/selmenuDll/main.c"),
            Object(
                Matching,
                "REL/selmenuDll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "w02dll",
        objects=[
            Object(Matching, "REL/w02dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/w02dll/main.c"),
            Object(
                Matching,
                "REL/w02dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m770Dll",
        objects=[
            Object(Matching, "REL/m770Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m770Dll/main.c"),
            Object(
                Matching,
                "REL/m770Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m771Dll",
        objects=[
            Object(Matching, "REL/m771Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m771Dll/main.c"),
            Object(
                Matching,
                "REL/m771Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m772Dll",
        objects=[
            Object(Matching, "REL/m772Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m772Dll/main.c"),
            Object(
                Matching,
                "REL/m772Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m773Dll",
        objects=[
            Object(Matching, "REL/m773Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m773Dll/main.c"),
            Object(
                Matching,
                "REL/m773Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m781DLL",
        objects=[
            Object(NonMatching, "REL/m781DLL/main.c"),
            Object(
                Matching,
                "REL/m781DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m781DLL/unit2.c"),
            Object(Matching, "REL/m781DLL/executor.c"),
            Object(Matching, "REL/m781DLL/thread.c"),
        ],
    ),
    Rel(
        "m725DLL",
        objects=[
            Object(NonMatching, "REL/m725DLL/main.c"),
            Object(
                Matching,
                "REL/m725DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(NonMatching, "REL/m725DLL/unit2.c"),
            Object(Matching, "REL/m725DLL/executor.c"),
            Object(Matching, "REL/m725DLL/thread.c"),
            Object(NonMatching, "REL/m725DLL/sprite.c"),
            Object(Matching, "REL/m725DLL/cthread.c"),
            Object(Matching, "REL/m725DLL/timer.c"),
        ],
    ),
    Rel(
        "m749DLL",
        objects=[
            Object(NonMatching, "REL/m749DLL/main.c"),
            Object(
                Matching,
                "REL/m749DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m749DLL/unit2.c"),
            Object(Matching, "REL/m749DLL/executor.c"),
            Object(Matching, "REL/m749DLL/thread.c"),
        ],
    ),
    Rel(
        "m783DLL",
        objects=[
            Object(NonMatching, "REL/m783DLL/main.c"),
            Object(
                Matching,
                "REL/m783DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m783DLL/sphere.c"),
            Object(Matching, "REL/m783DLL/executor.c"),
            Object(Matching, "REL/m783DLL/thread.c"),
            Object(Matching, "REL/m783DLL/timer.c"),
        ],
    ),
    Rel(
        "m787dll",
        objects=[
            Object(Matching, "REL/m787dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m787dll/main.c"),
            Object(
                Matching,
                "REL/m787dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m719Dll",
        objects=[
            Object(Matching, "REL/m719Dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m719Dll/main.c"),
            Object(
                Matching,
                "REL/m719Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m774Dll",
        objects=[
            Object(Matching, "REL/m774Dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m774Dll/main.c"),
            Object(Matching, "REL/m774Dll/unit2.c"),
            Object(Matching, "REL/m774Dll/unit3.c"),
            Object(Matching, "REL/m774Dll/unit4.c"),
            Object(Matching, "REL/m774Dll/unit5.c"),
            Object(Matching, "REL/m774Dll/unit6.c"),
            Object(
                Matching,
                "REL/m774Dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m775dll",
        objects=[
            Object(Matching, "REL/m775dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m775dll/main.c"),
            Object(
                Matching,
                "REL/m775dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m724dll",
        objects=[
            Object(Matching, "REL/m724dll/executor.c", source="REL/executor.c"),
            Object(NonMatching, "REL/m724dll/main.c"),
            Object(
                Matching,
                "REL/m724dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "m726DLL",
        objects=[
            Object(NonMatching, "REL/m726DLL/main.c"),
            Object(
                Matching,
                "REL/m726DLL/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
            Object(Matching, "REL/m726DLL/executor.c"),
            Object(Matching, "REL/m726DLL/thread.c"),
        ],
    ),
    Rel(
        "m757dll",
        objects=[
            Object(Matching, "REL/m757dll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/m757dll/main.c"),
            Object(Matching, "REL/m757dll/game.c"),
            Object(
                Matching,
                "REL/m757dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdoption7dll",
        objects=[
            Object(Matching, "REL/mdoption7dll/main.c"),
            Object(Matching, "REL/mdoption7dll/sub.c"),
            Object(
                Matching,
                "REL/mdoption7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mdmini7dll",
        objects=[
            Object(Matching, "REL/mdmini7dll/main.c"),
            Object(Matching, "REL/mdmini7dll/sub.c"),
            Object(
                Matching,
                "REL/mdmini7dll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mggachidll",
        objects=[
            Object(Matching, "REL/mggachidll/main.c"),
            Object(
                Matching,
                "REL/mggachidll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgkachidll",
        objects=[
            Object(Matching, "REL/mgkachidll/main.c"),
            Object(Matching, "REL/mgkachidll/mgpicker.c"),
            Object(Matching, "REL/mgkachidll/sub.c"),
            Object(Matching, "REL/mgkachidll/confetti.c"),
            Object(
                Matching,
                "REL/mgkachidll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgdecadll",
        objects=[
            Object(Matching, "REL/mgdecadll/executor.c", source="REL/executor.c"),
            Object(Matching, "REL/mgdecadll/main.c"),
            Object(Matching, "REL/mgdecadll/window.c"),
            Object(Matching, "REL/mgdecadll/message.c"),
            Object(Matching, "REL/mgdecadll/board.c"),
            Object(Matching, "REL/mgdecadll/confetti.c"),
            Object(
                Matching,
                "REL/mgdecadll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
    Rel(
        "mgmitsudll",
        objects=[
            Object(Matching, "REL/mgmitsudll/main.c"),
            Object(Matching, "REL/mgmitsudll/sub.c"),
            Object(
                Matching,
                "REL/mgmitsudll/runtime.c",
                source="Runtime.PPCEABI.H/runtime.c",
                mw_version=config.linker_version,
            ),
        ],
    ),
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects

# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
config.progress_each_module = args.verbose

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress and write progress.json
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
