//link the 2d game library
#if defined(_DEBUG)
  #if defined(_M_X64) // 64-bit 아키텍처
    #pragma comment(lib, "glc2d_x64_debug.lib")
  #elif defined(_M_IX86) // 32-bit 아키텍처
    #pragma comment(lib, "glc2d_win32_debug.lib")
  #endif
#else
  #if defined(_M_X64)
    #pragma comment(lib, "glc2d_x64_release.lib")
  #elif defined(_M_IX86)
    #pragma comment(lib, "glc2d_win32_release.lib")
  #endif
#endif

#include "GraphicEngine.h"
#include <stdio.h>
#include "App.h"

int  GraphicEngine::s_uiWhite = -1;
bool GraphicEngine::s_uiLoaded = false;

namespace
{
	// UI_COLOR 순서와 1:1로 대응하는 ARGB 색상
	const unsigned long g_uiColor[GraphicEngine::UI_COLOR_COUNT] =
	{
		0xFFFFFFFF,		// UI_WHITE
		0xFF000000,		// UI_BLACK
		0xD20A0E14,		// UI_PANEL  (반투명 검정)
		0xEB262E38,		// UI_SLOT
		0xFF46DC6E,		// UI_GREEN
		0xFFF5D746,		// UI_YELLOW
		0xFFE64646,		// UI_RED
		0xFF5AD2EB,		// UI_CYAN
		0xFFAF5ADC,		// UI_PURPLE
		0xFF788491		// UI_GRAY
	};
}

int GraphicEngine::Update()
{
	return g_pApp->Update();
}

int GraphicEngine::Render()
{
	return g_pApp->Render();
}

void GraphicEngine::SetColor(unsigned long color)
{
	g2_SetClearColor(color);
}

int GraphicEngine::Init(const GAME_WINDOW& gameWindow)
{
	//sdk 초기화
	auto hr = g2_InitSdk();
	if (0 > hr)
		return -1;

	g2_SetFrameMove(GraphicEngine::Update);
	g2_SetRender(GraphicEngine::Render);


	// 윈도우 생성
	hr = g2_CreateWin(gameWindow.x
					, gameWindow.y
					, gameWindow.scnW, gameWindow.scnH
					, gameWindow.name.c_str()
					, gameWindow.bWindowed
					, gameWindow.scnScale);
	if (0 > hr)
		return -2;

	printf("Starting ...\n\n");
	return 0;
}

void GraphicEngine::Destroy()
{
	// 윈도우 해제
	g2_DestroyWin();
}

int GraphicEngine::Run()
{
	// 실행
	auto r = g2_Run();
	return r;
}

// UI 단색 이미지 로드
void GraphicEngine::LoadUiAssets()
{
	if (s_uiLoaded)
	{
		return;
	}

	//컬러키를 0으로 넘겨 흰색이 투명 처리되지 않게 한다
	s_uiWhite =
		g2_TextureLoad("resource/ui/px_white.png", 0);

	s_uiLoaded = true;
}

// UI 단색 이미지 해제
void GraphicEngine::ReleaseUiAssets()
{
	if (!s_uiLoaded)
	{
		return;
	}

	if (s_uiWhite != -1)
	{
		g2_TextureRelease(s_uiWhite);
		s_uiWhite = -1;
	}

	s_uiLoaded = false;
}

// UI_COLOR에 대응하는 ARGB 값
unsigned long GraphicEngine::GetColorValue(UI_COLOR color)
{
	if (color < 0 || color >= UI_COLOR_COUNT)
	{
		return 0xFFFFFFFF;
	}

	return g_uiColor[color];
}

// 흰색 이미지에 색을 입혀 사각형을 그린다
void GraphicEngine::DrawRectColor(
	float x,
	float y,
	float width,
	float height,
	unsigned long argb
)
{
	if (!s_uiLoaded || s_uiWhite == -1)
	{
		return;
	}

	if (width <= 0.0f || height <= 0.0f)
	{
		return;
	}

	float sourceW =
		(float)g2_TextureWidth(s_uiWhite);

	float sourceH =
		(float)g2_TextureHeight(s_uiWhite);

	if (sourceW <= 0.0f || sourceH <= 0.0f)
	{
		return;
	}

	VEC2 position{ x, y };

	VEC2 scale{
		width / sourceW,
		height / sourceH
	};

	g2_Draw2D(
		s_uiWhite,
		nullptr,
		&position,
		&scale,
		nullptr,
		0.0f,
		argb
	);
}

// 팔레트 색으로 사각형을 그린다
void GraphicEngine::DrawRect(
	float x,
	float y,
	float width,
	float height,
	UI_COLOR color
)
{
	DrawRectColor(
		x, y, width, height,
		GetColorValue(color)
	);
}

// 테두리 사각형 (네 변을 각각 그린다)
void GraphicEngine::DrawFrame(
	float x,
	float y,
	float width,
	float height,
	float thickness,
	UI_COLOR color
)
{
	//위
	DrawRect(x, y, width, thickness, color);

	//아래
	DrawRect(
		x,
		y + height - thickness,
		width,
		thickness,
		color
	);

	//왼쪽
	DrawRect(x, y, thickness, height, color);

	//오른쪽
	DrawRect(
		x + width - thickness,
		y,
		thickness,
		height,
		color
	);
}

// 가로 게이지
void GraphicEngine::DrawGauge(
	float x,
	float y,
	float width,
	float height,
	float ratio,
	UI_COLOR fillColor
)
{
	if (ratio < 0.0f)
	{
		ratio = 0.0f;
	}

	if (ratio > 1.0f)
	{
		ratio = 1.0f;
	}

	//바닥
	DrawRect(x, y, width, height, UI_SLOT);

	//채움
	DrawRect(
		x + 2.0f,
		y + 2.0f,
		(width - 4.0f) * ratio,
		height - 4.0f,
		fillColor
	);

	//테두리
	DrawFrame(x, y, width, height, 2.0f, UI_BLACK);
}
