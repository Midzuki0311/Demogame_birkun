@echo off
"F:\5.3\python\bin\python.exe" -c "import sys;sys.path.insert(0,r'D:\Birkun\Tools\pylib');sys.argv=['x'];exec(open(r'D:\Birkun\Tools\run_geo.py',encoding='utf8').read())"
"F:\blender.exe" -b --factory-startup --python D:\Birkun\Tools\make_city.py -- city D:\Birkun\MapData\kit D:\Birkun\Assets\Export\city > D:\Birkun\Tools\mc2.log 2>&1
echo ALLDONE >> D:\Birkun\Tools\mc2.log
