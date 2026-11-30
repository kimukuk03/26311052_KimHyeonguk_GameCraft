#pragma once
#include <glc2d.h>
#include <string>

class GraphicEngine
{
public:
	struct GAME_WINDOW
	{
		int x, y;
		int scnW, scnH;
		std::string name;
		bool bWindowed = true;
		float scnScale = 1.0F;
	};

	// UI를 그릴 때 쓰는 단색 팔레트
	// 흰색 이미지 한 장을 늘리고 색을 입혀서 사각형을 그린다
	enum UI_COLOR : int
	{
		UI_WHITE = 0,
		UI_BLACK,
		UI_PANEL,		// 반투명 검정 패널
		UI_SLOT,		// 게이지 바닥
		UI_GREEN,
		UI_YELLOW,
		UI_RED,
		UI_CYAN,
		UI_PURPLE,
		UI_GRAY,

		UI_COLOR_COUNT
	};

	// 기본함수
public:
	int Init(const GraphicEngine::GAME_WINDOW& gameWindow);
	void Destroy();
	int Run();
	static int Update();
	static int Render();

public:
	void SetColor(unsigned long color);

	// UI 전용 단색 이미지 로드 / 해제
	static void LoadUiAssets();
	static void ReleaseUiAssets();

	// 채워진 사각형
	static void DrawRect(
		float x,
		float y,
		float width,
		float height,
		UI_COLOR color
	);

	// 테두리만 있는 사각형
	static void DrawFrame(
		float x,
		float y,
		float width,
		float height,
		float thickness,
		UI_COLOR color
	);

	// 가로 게이지 (바닥 + 채움 + 테두리)
	static void DrawGauge(
		float x,
		float y,
		float width,
		float height,
		float ratio,
		UI_COLOR fillColor
	);

	// 임의의 ARGB 색으로 채워진 사각형
	static void DrawRectColor(
		float x,
		float y,
		float width,
		float height,
		unsigned long argb
	);

	// UI_COLOR에 대응하는 ARGB 값
	static unsigned long GetColorValue(UI_COLOR color);

private:
	//흰색 1x1 이미지 한 장으로 모든 사각형을 그린다
	static int	s_uiWhite;
	static bool	s_uiLoaded;
};
