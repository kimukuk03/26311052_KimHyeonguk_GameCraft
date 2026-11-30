@echo off
chcp 65001 > nul
cd /d "%~dp0"

echo ============================================================
echo  STAR MARINE - GitHub 업로드
echo ============================================================
echo.
echo 저장소 : https://github.com/kimukuk03/26311052_KimHyeonguk_GameCraft
echo 브랜치 : main
echo.

where git >nul 2>nul
if errorlevel 1 (
    echo [오류] git 을 찾을 수 없습니다. Git for Windows 를 설치하세요.
    pause
    exit /b 1
)

echo --- 추적에서 제외할 원본 음원 정리 중 ---
git rm -r --cached "ActRpg/resource/sound/Starcraft_Sound" >nul 2>nul
if exist "ActRpg\resource\sound\03. Terran One.mp3" git rm --cached "ActRpg/resource/sound/03. Terran One.mp3" >nul 2>nul

echo.
echo --- 바뀐 내용 ---
git add -A
git status --short
echo.
echo 위 내용을 main 브랜치에 커밋하고 올립니다.
pause

git commit -m "STAR MARINE: 스타크래프트식 콘솔 UI, 효과음/배경음, 사망 연출, 스팀팩, 힐팩, 울트라 3마리" -m "- 히드라 투사체 스프라이트 추가 (없던 파일이라 보이지 않던 문제 수정)" -m "- 효과음/배경음 시스템(GameSound) 추가, 실제 쓰는 음원만 resource/sound/sfx 로 정리" -m "- 저글링/히드라/울트라/마린 사망 연출과 시체" -m "- 스팀팩(F), 힐팩 드랍, 울트라리스크 3마리 보스전" -m "- 하단 콘솔 UI(미니맵/유닛정보/명령카드), 자원 표시줄, 보스 체력바, 조준점" -m "- 씬 메모리 누수와 댕글링 포인터 수정, 폰트 중복 생성 차단" -m "- 24비트 PNG를 32비트로 바꾸고 텍스처 컬러키를 꺼서 흰색 깨짐 수정" -m "- 솔루션 이름을 StarMarine 으로 변경"

if errorlevel 1 (
    echo.
    echo [알림] 커밋할 내용이 없거나 커밋에 실패했습니다.
    pause
    exit /b 1
)

echo.
echo --- 올리는 중 ---
git push origin main

if errorlevel 1 (
    echo.
    echo [오류] push 에 실패했습니다.
    echo  - 로그인 창이 뜨면 GitHub 계정으로 로그인하세요.
    echo  - 원격에 새 커밋이 있으면 먼저 git pull 을 하세요.
    pause
    exit /b 1
)

echo.
echo 업로드가 끝났습니다.
echo https://github.com/kimukuk03/26311052_KimHyeonguk_GameCraft
pause
