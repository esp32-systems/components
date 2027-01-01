#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      adoptpart.py
#       Purpose :   Makes a system use a shared chip, in place of its own copy
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       adoptpart.py <system's directory> <its copy> <shared part> [<old header>=<new header>] ...
#       adoptpart.py ../oric via 6522 via_module.h=6522.h
#
#       Moves source/shared to the commit that this repository is at (which has to be on GitHub), takes out
#       source/components/<its copy> with its tests, and changes what builds it and what includes its headers. --keep <dir>
#       leaves a directory of the copy where it is, such as the debugger. Nothing is committed.
#
# *******************************************************************************************

import os,re,shutil,subprocess,sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def git(*words,cwd): return subprocess.run(("git",) + words,cwd = cwd,check = True,capture_output = True,text = True).stdout.strip()

def main():
    args = sys.argv[1:]
    keep = []
    while "--keep" in args: i = args.index("--keep");keep.append(args[i + 1]);del args[i:i + 2]
    root,old,new = os.path.abspath(args[0]),args[1],args[2]
    headers = dict(a.split("=") for a in args[3:])
    own = os.path.join(root,"source","components")
    if not os.path.isdir(os.path.join(own,old)): sys.exit("It has no " + old)
    place = next((p for p in ("parts","systems") if os.path.isdir(os.path.join(HERE,p,new))),None)
    if place is None: sys.exit("There is no shared " + new)
    place = "${PARTS_DIR}/" if place == "parts" else "${SHARED_DIR}/"
    if git("status","--porcelain","--untracked-files=no","--","source/components/" + old,cwd = root): sys.exit("Its copy has changes that aren't committed")
    commit,shared = git("rev-parse","HEAD",cwd = HERE),os.path.join(root,"source","shared")
    git("fetch","-q","origin",cwd = shared);git("checkout","-q",commit,cwd = shared)
    #
    #       Its copy goes.
    #
    for name in sorted(os.listdir(os.path.join(own,old))):
        if name in keep: continue
        path = os.path.join(own,old,name)
        if git("ls-files",path,cwd = root): git("rm","-rqf",path,cwd = root)
        elif name != "build": print("not in git, so it is left :",path);continue
        shutil.rmtree(path,ignore_errors = True)
    if os.path.isdir(os.path.join(own,old)) and not os.listdir(os.path.join(own,old)): os.rmdir(os.path.join(own,old))
    #
    #       The two builds : the lists of parts, then the files.
    #
    for name in (os.path.join(own,"CMakeLists.txt"),os.path.join(root,"source","runtime","CMakeLists.txt")):
        text = open(name).read()
        text,n = re.subn(r"(?m)^((?:set\(LIBRARY_PARTS|foreach\(part) [^)$]*?)(?<= )%s(?=[ )])" % re.escape(old),
                         (lambda m: m.group(1) + (old + " " if keep and os.path.isdir(os.path.join(own,old,"src")) else "") + new),text)
        if n != 1: sys.exit("%s : %s is in its list of parts %d times" % (name,old,n))
        for where in ("${LIBDIR}/","${CMAKE_CURRENT_LIST_DIR}/",""):
            for inside in ("src","include","test"):
                if inside not in keep: text = re.sub(r"(?<=[\s\"(])" + re.escape(where + old + "/" + inside),lambda m: place + new + "/" + inside,text)
        open(name,"w").write(text)
    #
    #       What includes it.
    #
    for name in git("ls-files","source",cwd = root).split("\n"):
        path = os.path.join(root,name)
        if not name.endswith((".c",".h",".cpp",".S",".cmake")) or not os.path.isfile(path): continue
        text = was = open(path,encoding = "utf-8",errors = "surrogateescape").read()
        for a,b in headers.items(): text = re.sub(r'(#include\s+["<](?:[^"<>]*/)?)%s(?=[">])' % re.escape(a),lambda m: m.group(1) + b,text)
        if text != was: open(path,"w",encoding = "utf-8",errors = "surrogateescape").write(text)
    left = subprocess.run(["git","grep","-nE","|".join([r"\b%s/(src|include|test)|components/%s\b" % (old,old)] + [re.escape(h) for h in headers]),"--","source"],cwd = root,capture_output = True,text = True).stdout.strip()
    if left: print("still named :\n" + left)
    print(os.path.basename(root),"uses",new,"at",commit[:7])

if __name__ == "__main__": main()
