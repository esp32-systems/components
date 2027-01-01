#!/usr/bin/env python3
# *******************************************************************************************
#
#       python3 sync.py                     how each project's shared files differ from these
#       python3 sync.py <project> ...       the same, only for those, naming each file
#       python3 sync.py --diff <project>    and the differences themselves
#       python3 sync.py --copy <project>    copy these over the project's own (it must be committed first)
#
#       The projects are the directories beside this one. Only the code is compared : comments,
#       and spaces, aren't. (control.py is the same altogether. A system's own part of it is its machine.py.
#       scripts/controldoc.py <project's directory> writes its documents/control.md, from the two of them.)
#
# *******************************************************************************************
import difflib,os,re,shutil,subprocess,sys

HERE = os.path.dirname(os.path.abspath(__file__))
MASTER = os.path.join(HERE,"systems")                                         # A project has these in source/components
SYSTEMS = os.path.dirname(HERE)

def files():
    out = []
    for d,_,names in os.walk(MASTER):
        out += [os.path.relpath(os.path.join(d,n),HERE) for n in names if n.endswith((".c",".h"))]
    return sorted(out) + [os.path.join("scripts","control.py")]

def theirs(f): return f.replace("systems" + os.sep,"components" + os.sep,1) if f.startswith("systems" + os.sep) else f

def code(name):
    text = open(name,encoding="utf-8",errors="replace").read()
    if name.endswith(".py"): return [l.rstrip() for l in text.split("\n")]
    text = re.sub(r"/\*.*?\*/","",text,flags=re.S)
    text = re.sub(r"(?m)(^|\s)//.*$","",text)
    return [" ".join(l.split()) for l in text.split("\n") if l.strip()]

def compare(project):
    """What isn't the same : (file, how many lines differ), or -1 if the project hasn't got it."""
    out = []
    for f in files():
        own = os.path.join(SYSTEMS,project,"source",theirs(f))
        if not os.path.exists(own): out.append((f,-1));continue
        a,b = code(os.path.join(HERE,f)),code(own)
        if a != b: out.append((f,sum(l[0] in "+-" and l[:3] not in ("+++","---") for l in difflib.unified_diff(a,b,lineterm="",n=0))))
    return out

def main():
    args = sys.argv[1:]
    show,copy = "--diff" in args,"--copy" in args
    named = [a.rstrip("/") for a in args if not a.startswith("--")]
    if (show or copy) and not named: sys.exit("Which project ?")
    projects = named or sorted(p for p in os.listdir(SYSTEMS) if os.path.isdir(os.path.join(SYSTEMS,p,"source","components","storage")))
    for p in projects:
        d = compare(p)
        print("%-20s %s" % (p,"the same" if not d else "%d files differ, %d lines" % (len(d),sum(max(n,0) for _,n in d))))
        root = os.path.join(SYSTEMS,p)
        if copy:
            if subprocess.run(["git","status","--porcelain","source"],cwd=root,capture_output=True,text=True).stdout.strip():
                sys.exit(p + " has changes that aren't committed")
            for f,n in d:
                if n > 0: shutil.copyfile(os.path.join(HERE,f),os.path.join(root,"source",theirs(f)));print("   copied",f)
            continue
        if named:
            for f,n in d: print("   %-44s %s" % (f,"isn't there" if n < 0 else "%d lines" % n))
        if show:
            for f,n in d:
                if n > 0: print("\n".join(difflib.unified_diff(code(os.path.join(HERE,f)),code(os.path.join(root,"source",theirs(f))),"shared/" + f,p + "/" + f,lineterm="",n=1)))

if __name__ == "__main__": main()
