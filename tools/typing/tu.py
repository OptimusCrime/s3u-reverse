import os
import sys,os
S=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/build/typing'
os.makedirs(S,exist_ok=True); sys.path.insert(0,S+'/py')
from clang import cindex
from clang.cindex import CursorKind as K, TypeKind as T
if not cindex.Config.loaded: cindex.Config.set_library_file(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\libclang.dll')
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')
sys.path.insert(0,R+'/tools')
F=f'--driver-mode=cl -m32 /I{R}/src/s3re /I{R}/src /D_WINDLL /D_MBCS /DWIN32 /D_WINDOWS /DNDEBUG /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_USE_BUILTIN_OFFSETOF /Ds3re_EXPORTS /EHsc /MT /std:c++20 /TP -w -ferror-limit=0'.split()
def parse(p,tests=False):
    f=F+([ '/DS3RE_WITH_TESTS=1'] if tests else ['/DS3RE_WITH_TESTS=0','/DS3RE_DIRECT_CALLS=1'])
    return cindex.Index.create().parse(R+'/'+p,args=f)
