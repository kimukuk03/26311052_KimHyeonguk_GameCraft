#include "SceneLobby.h"
#include "App.h"
#include "GraphicEngine.h"
#include "GameInput.h"
#include "GameSound.h"

#include <Windows.h>

extern App* g_pApp;

SceneLobby::SceneLobby()
{
	m_message = "SceneLobby";
}

int SceneLobby::Init()
{
	GameScene::Init();

	//브리핑 글꼴 (한 번만 생성)
	if (m_fontTitle == -1)
	{
		m_fontTitle = g2_FontCreate("netmarble Medium", 40);
	}

	if (m_fontBody == -1)
	{
		m_fontBody = g2_FontCreate("netmarble Medium", 22);
	}

	m_txLobbyBG = g2_TextureLoad("resource/BG/BG_lobby.png", 0);

	m_enterTime = GetTickCount64();

	g2_SetCursorShow(1);

	//메뉴 배경음 (이미 흐르고 있으면 그대로 이어진다)
	GameSound::PlayBgm(
		GameSound::SND_BGM_MENU
	);

	return 0;
}

int SceneLobby::Destroy()
{
	if (m_txLobbyBG != -1)
	{
		g2_TextureRelease(m_txLobbyBG);
		m_txLobbyBG = -1;
	}

	return 0;
}

int SceneLobby::Update()
{
	// 마우스 왼쪽 클릭 시 플레이 화면으로 이동
	if (GetGameInput()->GetMouseEvent(0) == EInput::EINPUT_DOWN)
	{
		GameSound::Play(GameSound::SND_UI_CLICK);

		g_pApp->ChangeScene(GAME_PHASE::SCENE_PLAY);
	}

	// ESC로 종료
	if (GetGameInput()->GetKeyState(VK_ESCAPE))
	{
		PostQuitMessage(0);
	}

	return 0;
}

int SceneLobby::Render()
{
	float screenW = (float)g2_GetScnW();
	float screenH = (float)g2_GetScnH();

	// =========================
	// 1. 배경 이미지 전체 출력
	// =========================
	{
		float imageW = (float)g2_TextureWidth(m_txLobbyBG);
		float imageH = (float)g2_TextureHeight(m_txLobbyBG);

		VEC2 pos{ 0.0f, 0.0f };
		VEC2 scale{ screenW / imageW, screenH / imageH };

		g2_Draw2D(m_txLobbyBG, nullptr, &pos, &scale);
	}

	// =========================
	// 2. 브리핑 패널
	// =========================
	const float panelX = 48.0f;
	const float panelY = 52.0f;
	const float panelW = 470.0f;
	const float panelH = 440.0f;

	GraphicEngine::DrawRect(
		panelX, panelY, panelW, panelH,
		GraphicEngine::UI_PANEL
	);

	GraphicEngine::DrawFrame(
		panelX, panelY, panelW, panelH,
		3.0f,
		GraphicEngine::UI_CYAN
	);

	//제목 줄 강조
	GraphicEngine::DrawRect(
		panelX, panelY, panelW, 56.0f,
		GraphicEngine::UI_SLOT
	);

	{
		RECT titleRect{
			(LONG)(panelX + 20.0f),
			(LONG)(panelY + 8.0f),
			(LONG)(panelX + panelW - 10.0f),
			(LONG)(panelY + 54.0f)
		};

		g2_FontDrawText(m_fontTitle, titleRect, 0xFF8CE0FF, "MISSION BRIEFING");
	}

	// =========================
	// 3. 임무 정보
	// =========================
	{
		RECT r{
			(LONG)(panelX + 20.0f), (LONG)(panelY + 74.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 108.0f)
		};
		g2_FontDrawText(m_fontBody, r, 0xFFFFFFFF, "STAGE 1   FORWARD BARRACKS");
	}

	{
		RECT r{
			(LONG)(panelX + 20.0f), (LONG)(panelY + 104.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 138.0f)
		};
		g2_FontDrawText(m_fontBody, r, 0xFFFFFFFF, "STAGE 2   HYDRALISK NEST");
	}

	{
		RECT r{
			(LONG)(panelX + 20.0f), (LONG)(panelY + 134.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 168.0f)
		};
		g2_FontDrawText(m_fontBody, r, 0xFFFF6666, "STAGE 3   ULTRALISK CAVERN");
	}

	//구분선
	GraphicEngine::DrawRect(
		panelX + 20.0f, panelY + 182.0f,
		panelW - 40.0f, 2.0f,
		GraphicEngine::UI_GRAY
	);

	// =========================
	// 4. 조작법
	// =========================
	{
		RECT r{
			(LONG)(panelX + 20.0f), (LONG)(panelY + 196.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 230.0f)
		};
		g2_FontDrawText(m_fontBody, r, 0xFF8CE0FF, "[ CONTROL ]");
	}

	const char* controlText[4] =
	{
		"W A S D      MOVE",
		"MOUSE        AIM",
		"LEFT CLICK   FIRE",
		"ESC          EXIT"
	};

	for (int i = 0; i < 4; i++)
	{
		RECT r{
			(LONG)(panelX + 30.0f),
			(LONG)(panelY + 232.0f + i * 30.0f),
			(LONG)(panelX + panelW - 10.0f),
			(LONG)(panelY + 266.0f + i * 30.0f)
		};

		g2_FontDrawText(m_fontBody, r, 0xFFFFFFFF, controlText[i]);
	}

	// =========================
	// 5. 시작 안내 (깜빡임)
	// =========================
	{
		unsigned long long elapsed =
			GetTickCount64() - m_enterTime;

		//600ms 주기로 깜빡인다
		bool visible =
			((elapsed / 600) % 2) == 0;

		if (visible)
		{
			RECT r{
				(LONG)(panelX + 20.0f),
				(LONG)(panelY + panelH - 64.0f),
				(LONG)(panelX + panelW - 10.0f),
				(LONG)(panelY + panelH - 18.0f)
			};

			g2_FontDrawText(m_fontTitle, r, 0xFFFFE066, "CLICK TO DEPLOY");
		}
	}

	return 0;
}
