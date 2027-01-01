#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      adopt.py
#       Purpose :   Makes a system use the shared components as a submodule, in place of its copies
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       adopt.py <system's directory> [--keep <part>,<part>]
#
#       Puts this repository at source/shared, takes out the system's copies of its parts, and changes what
#       builds it. A part is kept if it is named, or has files that aren't here : the system's own is then
#       used and not the shared one. Nothing is committed. Build it, run its tests, and look at it first.
#
# *******************************************************************************************

import os,re,shutil,subprocess,sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "https://github.com/esp32-systems/components.git"
STUB = '''#!/usr/bin/env python3
#
#       control.py is shared by all the emulators, and is in source/shared/scripts. This runs it with this
#       system's machine.py, or is it, for a script that says "import control".
#
import importlib.util,os,sys

HERE = os.path.dirname(os.path.abspath(__file__))
SHARED = os.path.join(HERE,"..","shared","scripts","control.py")
if not os.path.exists(SHARED): sys.exit("source/shared is empty : git submodule update --init")
if HERE not in sys.path: sys.path.insert(0,HERE)
spec = importlib.util.spec_from_file_location(__name__,SHARED)
sys.modules[__name__] = module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
'''
FETCH = '''#
#       The parts that all the emulators share are a submodule, source/shared. It is fetched if the
#       clone was made without it. Its systems directory has the display, USB and so on, and parts the
#       chips. One that is in components here as well is used from here.
#
set(SHARED_DIR %s)
set(PARTS_DIR ${SHARED_DIR}/../parts)
if (NOT EXISTS ${SHARED_DIR}/common)
    execute_process(COMMAND git submodule update --init source/shared WORKING_DIRECTORY %s)
    if (NOT EXISTS ${SHARED_DIR}/common)
        message(FATAL_ERROR "source/shared is empty : git submodule update --init")
    endif()
endif()

'''

def run(*command,cwd): subprocess.run(command,cwd=cwd,check=True)

def swap(text,old,new,name):
    if text.count(old) != 1: sys.exit("%s : expected once, found %d times : %s" % (name,text.count(old),old))
    return text.replace(old,new)

def main():
    args = sys.argv[1:]
    keep = args[args.index("--keep") + 1].split(",") if "--keep" in args else []
    root = os.path.abspath(args[0])
    source = os.path.join(root,"source")
    own = os.path.join(source,"components")
    if subprocess.run(["git","status","--porcelain","--untracked-files=no"],cwd=root,capture_output=True,text=True,check=True).stdout.strip(): sys.exit("It has changes that aren't committed")
    #
    #       Which parts go : those with no file that isn't here. What was said of ROW_LINES is kept.
    #
    gone = []
    rows = re.search(r"#define ROW_LINES\s+\((\w+)\)",open(os.path.join(own,"display","src","display.c")).read())
    rows = rows.group(1) if rows else "8"
    for part in sorted(os.listdir(os.path.join(HERE,"systems"))):
        mine = os.path.join(own,part)
        if not os.path.isdir(mine) or part in keep: continue
        files = [os.path.relpath(os.path.join(d,n),mine) for d,_,names in os.walk(mine) for n in names]
        extra = [f for f in files if not os.path.exists(os.path.join(HERE,"systems",part,f))]
        if extra: print("keeping",part,": it has",", ".join(extra));continue
        gone.append(part)
    run("git","submodule","add","-q",URL,"source/shared",cwd=root)
    for part in gone: run("git","rm","-rq","source/components/" + part,cwd=root);shutil.rmtree(os.path.join(own,part),ignore_errors=True)
    print("shared :"," ".join(gone))
    #
    #       The board's build.
    #
    name = os.path.join(own,"CMakeLists.txt")
    text = open(name).read()
    text = swap(text,"set(LIBRARY_PARTS ",FETCH % ("${CMAKE_CURRENT_LIST_DIR}/../shared/systems","${CMAKE_CURRENT_LIST_DIR}/../..") + "set(LIBRARY_PARTS ",name)
    loop = re.search(r"foreach\(part \$\{LIBRARY_PARTS\}\)\n(.*?)endforeach\(\)",text,re.S)
    body = loop.group(1).replace("${CMAKE_CURRENT_LIST_DIR}/${part}","${part_dir}").replace("LIBRARY_INCLUDES ${part}/","LIBRARY_INCLUDES ${part_dir}/")
    find = "    set(part_dir ${CMAKE_CURRENT_LIST_DIR}/${part})\n    if (NOT EXISTS ${part_dir})\n        set(part_dir ${SHARED_DIR}/${part})\n    endif()\n    if (NOT EXISTS ${part_dir})\n        set(part_dir ${PARTS_DIR}/${part})\n    endif()\n"
    text = text[:loop.start(1)] + find + body + text[loop.end(1):]
    for part in gone: text = re.sub(r"\$\{CMAKE_CURRENT_LIST_DIR\}/%s/" % part,"${SHARED_DIR}/%s/" % part,text)
    if rows.isdigit() and rows != "8" and "display" in gone:
        text = text.rstrip("\n") + "\n#\n#       Display lines in each waiting row : fewer than the usual 8 take less internal RAM.\n#\ntarget_compile_definitions(${COMPONENT_LIB} PRIVATE ROW_LINES=%s)\n" % rows
    elif not rows.isdigit(): print("ROW_LINES is",rows,": see to that by hand")
    open(name,"w").write(text)
    #
    #       The PC's.
    #
    name = os.path.join(source,"runtime","CMakeLists.txt")
    if os.path.exists(name):                                                       # (The launcher has none)
        text = open(name).read()
        line = "set(LIBDIR ${ROOTDIR}/components)\n"
        text = swap(text,line,line + FETCH % ("${ROOTDIR}/shared/systems","${ROOTDIR}/.."),name)
        line = "    include_directories(${LIBDIR}/${part}/include)\n"
        text = swap(text,line,"    if (EXISTS ${LIBDIR}/${part})\n    " + line + "    elseif (EXISTS ${SHARED_DIR}/${part})\n        include_directories(${SHARED_DIR}/${part}/include)\n    else()\n        include_directories(${PARTS_DIR}/${part}/include)\n    endif()\n",name)
        for part in gone: text = text.replace("${LIBDIR}/%s/" % part,"${SHARED_DIR}/%s/" % part)
        open(name,"w").write(text)
    #
    #       control.py, and what GitHub builds.
    #
    if os.path.exists(os.path.join(source,"scripts","control.py")): open(os.path.join(source,"scripts","control.py"),"w").write(STUB)
    flows = os.path.join(root,".github","workflows")
    for f in os.listdir(flows) if os.path.isdir(flows) else []:
        text = open(os.path.join(flows,f)).read()
        text = re.sub(r"(?m)^(\s*)- uses: (actions/checkout@\S+)\n(?!\s+with:)",r"\1- uses: \2\n\1  with: { submodules: true }\n",text)
        if text.count("actions/checkout@") != text.count("submodules: true"): print("look at the checkouts in",f)
        open(os.path.join(flows,f),"w").write(text)
    left = subprocess.run(["git","grep","-nE","components/(%s)\\b" % "|".join(gone),"--",".",":!source/shared"],cwd=root,capture_output=True,text=True).stdout
    left = "\n".join(l for l in left.split("\n") if "shared" not in l and "SHARED" not in l)
    if left.strip(): print("still named :\n" + left)

if __name__ == "__main__": main()
