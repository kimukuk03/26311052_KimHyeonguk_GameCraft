@echo off
chcp 65001 > nul
cd /d "%~dp0"

echo ============================================================
echo  STAR MARINE - 사용하지 않는 리소스 / 파일 정리
echo ============================================================
echo.
echo 지울 대상 (약 535 MB)
echo   1) resource\sound\Starcraft_Sound        (523 MB, 원본 음원 전체)
echo   2) resource\sound\03. Terran One.mp3     (12 MB, 사용 안 함)
echo   3) resource\character\marine\bullet\bullet_02~04.png
echo   4) resource\ui\px_*.png (흰색 한 장만 남기고 나머지)
echo   5) 예전 프로젝트 파일 ActRpg.sln / ActRpg.vcxproj / .filters / .user
echo.
echo 실제로 쓰는 효과음과 배경음은 resource\sound\sfx 에 들어 있습니다.
echo 5번은 StarMarine.sln 으로 한 번 열어 빌드가 되는지 확인한 뒤 지우세요.
echo 되돌릴 수 없으니 확인 후 진행하세요.
echo.
pause

if exist "resource\sound\Starcraft_Sound" (
    echo [1/5] Starcraft_Sound 삭제 중...
    rmdir /s /q "resource\sound\Starcraft_Sound"
) else (
    echo [1/5] 이미 정리됨
)

if exist "resource\sound\03. Terran One.mp3" (
    echo [2/5] 미사용 mp3 삭제 중...
    del /q "resource\sound\03. Terran One.mp3"
) else (
    echo [2/5] 이미 정리됨
)

echo [3/5] 미사용 총알 이미지 삭제 중...
if exist "resource\character\marine\bullet\bullet_02.png" del /q "resource\character\marine\bullet\bullet_02.png"
if exist "resource\character\marine\bullet\bullet_03.png" del /q "resource\character\marine\bullet\bullet_03.png"
if exist "resource\character\marine\bullet\bullet_04.png" del /q "resource\character\marine\bullet\bullet_04.png"

echo [4/5] 미사용 UI 색상 이미지 삭제 중...
for %%F in (px_black px_cyan px_gray px_green px_panel px_purple px_red px_slot px_yellow) do (
    if exist "resource\ui\%%F.png" del /q "resource\ui\%%F.png"
)

echo [5/5] 예전 프로젝트 파일 삭제 중...
if exist "ActRpg.sln"                 del /q "ActRpg.sln"
if exist "ActRpg.vcxproj"             del /q "ActRpg.vcxproj"
if exist "ActRpg.vcxproj.filters"     del /q "ActRpg.vcxproj.filters"
if exist "ActRpg.vcxproj.user"        del /q "ActRpg.vcxproj.user"

echo.
echo 정리가 끝났습니다.
pause
