@echo off
echo ---------------------------------------- >> log.txt
echo Running mini_redis on %date% %time% >> log.txt
redis_app.exe < test_commands.txt >> log.txt 2>&1
echo Finished run >> log.txt
echo ---------------------------------------- >> log.txt
echo Done. Check log.txt for output.
pause
