import sys,traceback; sys.path.insert(0,'D:/Birkun/Tools')
import unreal as X,crowd10
try:
    print('JOB',crowd10.blight())
    X.EditorLoadingAndSavingUtils.load_map('/Game/Birkun/Maps/L_TashkentCity')
    import ue_v9c; print('JOB ground',ue_v9c.ground(2700,-33700))
    if ue_v9c.ground(2700,-33700) is not None: print('JOB blood',crowd10.blood(420)); print('JOB corpses',crowd10.corpses(56)[:2])
    print('JOB save',X.EditorLoadingAndSavingUtils.save_dirty_packages(True,True))
except Exception: print('JOB',traceback.format_exc())
