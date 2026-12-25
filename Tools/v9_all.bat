@echo off
"F:\blender.exe" -b --python D:\Birkun\Tools\v9\cars\run_cars.py -- D:\Birkun\Assets\Export\v9 > D:\Birkun\Tools\v9_cars.log 2>&1
"F:\blender.exe" -b --factory-startup --python D:\Birkun\Tools\make_city.py -- inter D:\Birkun\MapData\kit D:\Birkun\Assets\Export\city > D:\Birkun\Tools\v9_inter.log 2>&1
"F:\blender.exe" -b --factory-startup --python D:\Birkun\Tools\prep_assets.py -- city > D:\Birkun\Tools\v9_prep.log 2>&1
echo ALLDONE >> D:\Birkun\Tools\v9_prep.log
