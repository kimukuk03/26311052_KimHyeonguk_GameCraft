#include "SceneBegin.h"
#include "GameInput.h"
#include "GameSound.h"
#include "GraphicEngine.h"
#include "App.h"
#include <glc2d.h>
#include <windows.h>

namespace
{
	//START 버튼 영역
	const float START_X = 170.0f;
	const float START_Y = 390.0f;
	const float START_W = 270.0f;
	const float START_H = 75.0f;

	//EXIT 버튼 영역
	const float EXIT_X = 180.0f;
	const float EXIT_Y = 475.0f;
	const float EXIT_W = 255.0f;
	const float EXIT_H = 70.0f;
}

SceneBegin::SceneBegin()
{
	m_message = "SceneBegin";
}

bool SceneBegin::IsMouseOnStart(int mouseX, int mouseY) const
{
	return
		mouseX >= (int)START_X &&
		mouseX <= (int)(START_X + START_W) &&
		mouseY >= (int)START_Y &&
		mouseY <= (int)(START_Y + START_H);
}

bool SceneBegin::IsMouseOnExit(int mouseX, int mouseY) const
{
	return
		mouseX >= (int)EXIT_X &&
		mouseX <= (int)(EXIT_X + EXIT_W) &&
		mouseY >= (int)EXIT_Y &&
		mouseY <= (int)(EXIT_Y + EXIT_H);
}

// 시작 화면 초기화
int SceneBegin::Init()
{
	// BG_main.png 이미지 불러오기
	//컬러키를 0으로 넘겨 흰색이 투명해지지 않게 한다
	m_txBG = g2_TextureLoad(
		"resource/BG/BG_main.png", 0
	);

	m_hoverButton = 0;

	//메뉴에서는 커서가 보여야 한다
	g2_SetCursorShow(1);

	//메뉴 배경음
	GameSound::PlayBgm(
		GameSound::SND_BGM_MENU
	);

	return 0;
}

int SceneBegin::Update()
{
	// 현재 마우스 위치 가져오기
	VEC3i mousePos = GetGameInput()->MousePosition();

	int mouseX = mousePos.x;
	int mouseY = mousePos.y;

	// 어느 버튼 위에 있는지 확인
	int hover = 0;

	if (IsMouseOnStart(mouseX, mouseY))
	{
		hover = 1;
	}
	else if (IsMouseOnExit(mouseX, mouseY))
	{
		hover = 2;
	}

	// 버튼에 처음 올라갔을 때만 소리를 낸다
	if (hover != 0 && hover != m_hoverButton)
	{
		GameSound::Play(GameSound::SND_UI_HOVER);
	}

	m_hoverButton = hover;

	// 마우스 왼쪽 버튼을 눌렀을 때
	if (GetGameInput()->GetMouseEvent(0) == EInput::EINPUT_DOWN)
	{
		// START 버튼 영역
		if (hover == 1)
		{
			GameSound::Play(GameSound::SND_UI_CLICK);

			// Lobby Scene으로 이동
			g_pApp->ChangeScene(GAME_PHASE::SCENE_LOBBY);
		}

		// EXIT 버튼 영역
		else if (hover == 2)
		{
			GameSound::Play(GameSound::SND_UI_CLICK);

			// 프로그램 종료 요청
			PostQuitMessage(0);
		}
	}

	// ESC로도 종료
	if (GetGameInput()->GetKeyState(VK_ESCAPE))
	{
		PostQuitMessage(0);
	}

	return 0;
}

// 시작 화면 출력
int SceneBegin::Render()
{
	// 원본 이미지 크기 가져오기
	float imageWidth =
		(float)g2_TextureWidth(m_txBG);

	float imageHeight =
		(float)g2_TextureHeight(m_txBG);

	// 현재 게임 화면 크기
	float screenWidth =
		(float)g2_GetScnW();

	float screenHeight =
		(float)g2_GetScnH();

	// 이미지를 화면 크기에 맞추기 위한 비율
	VEC2 scaleBG{
		screenWidth / imageWidth,
		screenHeight / imageHeight
	};

	// 화면 왼쪽 위부터 출력
	VEC2 positionBG{
		0.0f,
		0.0f
	};

	// 배경 이미지 출력
	g2_Draw2D(
		m_txBG,
		nullptr,
		&positionBG,
		&scaleBG
	);

	// 마우스가 올라간 버튼에 테두리 표시
	if (m_hoverButton == 1)
	{
		GraphicEngine::DrawFrame(
			START_X, START_Y,
			START_W, START_H,
			3.0f,
			GraphicEngine::UI_CYAN
		);
	}
	else if (m_hoverButton == 2)
	{
		GraphicEngine::DrawFrame(
			EXIT_X, EXIT_Y,
			EXIT_W, EXIT_H,
			3.0f,
			GraphicEngine::UI_CYAN
		);
	}

	return 0;
}

// Scene 종료 시 리소스 해제
int SceneBegin::Destroy()
{
	// BG 이미지 메모리에서 해제
	if (m_txBG != -1)
	{
		g2_TextureRelease(m_txBG);
		m_txBG = -1;
	}

	return 0;
}
