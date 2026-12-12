"""Mutation controls for the UTF-8 file name flag (issue #383). Not for merging.

Usage: python ci/mutate_383.py <name>
Applies one mutation to the sources; each replacement must apply the stated
number of times, or the script fails. "baseline" changes nothing.
"""
import pathlib
import sys

API = "c/graphLib/lowLevelUtils/apiutils.c"
SOF = "c/graphLib/io/strOrFile.c"
DRAW = "c/graphLib/planarityRelated/graphDrawPlanar.c"

FLAG_TEST = "    if (gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES)\n    {\n        FILE *theFile = NULL;"

MUTATIONS = {
    "baseline": [],
    "open-ignores-flag": [(API, FLAG_TEST, FLAG_TEST.replace("gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES", "(gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES) & 0"), 1)],
    "wide-path-without-flag": [(API, FLAG_TEST, FLAG_TEST.replace("gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES", "(gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES) | 1"), 1)],
    "lenient-conversion": [(API, "MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str,", "MultiByteToWideChar(CP_UTF8, 0, str,", 2)],
    "narrow-remove": [(API, "            Result = _wremove(wideFileName) == 0 ? OK : NOTOK;", "            Result = remove(fileName) == 0 ? OK : NOTOK;", 1)],
    "remove-by-current-flag": [(SOF, "_gp_RemoveFile(theStrOrFile->fileName, theStrOrFile->openedWithWideName)", "_gp_RemoveFile(theStrOrFile->fileName, (gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES) != 0)", 1)],
    "remove-by-either": [(SOF, "_gp_RemoveFile(theStrOrFile->fileName, theStrOrFile->openedWithWideName)", "_gp_RemoveFile(theStrOrFile->fileName, theStrOrFile->openedWithWideName || (gp_GetLibraryFlags() & LIBRARYFLAGS_UTF8_FILE_NAMES) != 0)", 1)],
    "open-way-not-reported": [(API, "        if (theFile != NULL && pOpenedWithWideName != NULL)\n            (*pOpenedWithWideName) = TRUE;\n", "", 1)],
    "mode-not-converted": [(API, "            wideMode[i] = (wchar_t)(unsigned char)mode[i];", "            wideMode[i] = (wchar_t)(i == 0 ? 'r' : (unsigned char)mode[i]);", 1)],
    "render-on-fopen": [(DRAW, "_gp_OpenFile(theFileName, WRITETEXT, NULL)", "fopen(theFileName, WRITETEXT)", 1)],
    "input-on-fopen": [(SOF, "_gp_OpenFile(fileName, READTEXT, &theStrOrFile->openedWithWideName)", "fopen(fileName, READTEXT)", 1)],
    "output-on-fopen": [(SOF, "_gp_OpenFile(fileName, WRITETEXT, &theStrOrFile->openedWithWideName)", "fopen(fileName, WRITETEXT)", 1)],
}

name = sys.argv[1]
for path, old, new, count in MUTATIONS[name]:
    p = pathlib.Path(path)
    s = p.read_text(encoding="utf-8")
    found = s.count(old)
    if found != count:
        sys.exit("mutation %s: expected %d occurrence(s) in %s, found %d" % (name, count, path, found))
    p.write_text(s.replace(old, new), encoding="utf-8", newline="\n")
    print("mutation %s applied to %s (%d place(s))" % (name, path, count))
print("done:", name)
