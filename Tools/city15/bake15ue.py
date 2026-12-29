import sys,traceback
import unreal as X
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\bake15ue.txt','w',encoding='utf-8')
try:
    X.get_editor_subsystem(X.LevelEditorSubsystem).new_level('/Game/Birkun/Maps/L_BakeTmp') if False else None
    out.write(X.BKBake.bake_crowd(V+r'\far.bin',[101,2207,3313,4419,5521,6637,7741,8849,9953,11057],64,32)+'\nBAKE OK\n')
except Exception: out.write(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
