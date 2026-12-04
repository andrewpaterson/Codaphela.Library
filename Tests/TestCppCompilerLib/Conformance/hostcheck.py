# Says what the conformance cases (TestCppCompilerLib's TestCPPConformance) should do, with the Microsoft compiler.
#
#   set TEST_CPP_CONFORMANCE_EXPORT=<directory>      then run TestCppCompilerLib.exe (it can be stopped once
#                                                    TestCPPConformance.cpp is in its Log.txt)
#   python hostcheck.py <directory> [name...]
#
# The test writes each case as <Group>.<Name>.cpp and lists them in Cases.txt with their values (-1 for a program
# that must be refused).  Each is compiled here as C++17: one that must be refused must not compile, and the others
# must return their value.  What is printed is what is wrong with the cases, not with the compiler they test.
# On Linux it runs the Microsoft compiler under Wine (msvc-wine's wrappers, in ~/msvc unless MSVC_WINE says where), and
# a program's value through Wine's cmd, as Wine's own exit status keeps only 8 bits.
# The cases are C++14, so they are compiled as C++14, with the switches that make MSVC follow the standard there:
# trigraphs, __cplusplus and the conforming preprocessor.
# /Zc:lambda is MSVC's conforming lambda processor: without it a lambda can't use a constant it doesn't capture.
# /we4307 makes MSVC's warning of a signed constant that overflows an error, as the standard has it.
import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

VCVARS = r"C:\Program Files (x86)\Microsoft Visual Studio\2019\Enterprise\VC\Auxiliary\Build\vcvars64.bat"

if len(sys.argv) < 2:
    sys.exit("hostcheck.py <directory of exported cases> [name...]")
directory = os.path.abspath(sys.argv[1])
only = sys.argv[2:]

WINE = os.name != "nt"
if WINE:
    env = dict(os.environ, WINEDEBUG="-all")
    cl = os.path.join(os.environ.get("MSVC_WINE", os.path.expanduser("~/msvc")), "bin", "x64", "cl")
    if not os.path.exists(cl):
        sys.exit("The Microsoft compiler under Wine was not found (%s)." % cl)
else:
    out = subprocess.run('cmd /c ""%s" >nul && set"' % VCVARS, capture_output=True, text=True, shell=True).stdout
    env = dict(line.split("=", 1) for line in out.splitlines() if "=" in line)
    cl = shutil.which("cl", path=env.get("PATH") or env.get("Path"))
    if not cl:
        sys.exit("The Microsoft compiler was not found (%s)." % VCVARS)

os.chdir(directory)

def Returned(name):
    if not WINE:
        return subprocess.run([os.path.join(directory, name + ".exe")], capture_output=True, timeout=20).returncode
    out = subprocess.run(["wine", "cmd", "/v:on", "/c", name + ".exe & echo RC=!ERRORLEVEL!"], capture_output=True, timeout=60, env=env, text=True, errors="replace").stdout
    codes = [l.strip()[3:] for l in out.splitlines() if l.strip().startswith("RC=")]
    return int(codes[-1]) if codes else None

def Check(case):
    name, value = case
    r = subprocess.run([cl, "/nologo", "/std:c++14", "/W3", "/EHsc", "/permissive-", "/Zc:lambda", "/Zc:trigraphs", "/Zc:__cplusplus", "/Zc:preprocessor", "/we4307", name + ".cpp", "/Fe:" + name + ".exe", "/Fo:" + name + ".obj"], capture_output=True, text=True, env=env, errors="replace")
    if value == -1:
        return None if r.returncode != 0 else name + " must be refused, and compiles"
    if r.returncode != 0:
        errors = [e[e.find("error"):][:160] for e in (r.stdout + r.stderr).splitlines() if "error" in e]
        return name + " does not compile: " + " | ".join(errors[:2])
    returned = Returned(name)
    return None if returned == value else "%s returns %s not %d" % (name, returned, value)

cases = [(line.split()[0], int(line.split()[1])) for line in open("Cases.txt")]
cases = [c for c in cases if not only or c[0] in only or c[0].split(".")[1] in only]
with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
    results = list(pool.map(Check, cases))
for result in results:
    if result:
        print(result)
print("%d cases checked, %d wrong" % (len(cases), sum(1 for result in results if result)))
