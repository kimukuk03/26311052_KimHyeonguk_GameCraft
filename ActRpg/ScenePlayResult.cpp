#include "ScenePlayResult.h"
#include "App.h"
#include "GameSound.h"
#include "GraphicEngine.h"
#include "glc2d.h"

#include <Windows.h>
#include <cstdio>

bool ScenePlayResult::s_isClear = false;
int  ScenePlayResult::s_killCount = 0;
int  ScenePlayResult::s_playSeconds = 0;

namespace
{
	//지금 눌려 있는 키나 마우스 버튼이 하나라도 있는지
	bool IsAnyInputDown()
	{
		for (int key = 1; key <= 254; key++)
		{
			if (GetAsyncKeyState(key) & 0x8000)
			{
				return true;
			}
		}

		return false;
	}
}

ScenePlayResult::ScenePlayResult()
{
	m_message = "ScenePlayResult";
}

//승리 또는 패배 결과 설정
void ScenePlayResult::SetResult(
	bool isClear,
	int killCount,
	int playSeconds
)
{
	s_isClear = isClear;
	s_killCount = killCount;
	s_playSeconds = playSeconds;
}

//결과 화면 초기화
int ScenePlayResult::Init()
{
	//폰트 준비
	GameScene::Init();

	if (m_fontBody == -1)
	{
		m_fontBody = g2_FontCreate("netmarble Medium", 24);
	}

	//결과 화면에서는 배경음을 멈추고 승패 음악만 들려준다
	GameSound::StopBgm();

	//커서를 다시 보여 준다
	g2_SetCursorShow(1);

	//승리 화면
	if (s_isClear)
	{
		m_txResult =
			g2_TextureLoad(
				"resource/BG/BG_victory.png", 0
			);

		m_message = "VICTORY";

		GameSound::Play(GameSound::SND_VICTORY);
	}
	//패배 화면
	else
	{
		m_txResult =
			g2_TextureLoad(
				"resource/BG/BG_defeat.png", 0
			);

		m_message = "DEFEAT";

		GameSound::Play(GameSound::SND_DEFEAT);
	}

	//결과 화면 진입 시각
	m_enterTime =
		GetTickCount64();

	m_inputReleased = false;

	return 0;
}

//결과 화면 입력
int ScenePlayResult::Update()
{
	//들어오자마자 꺼지지 않도록 잠깐 기다린다
	if (
		GetTickCount64() - m_enterTime
		< 400
		)
	{
		return 0;
	}

	//죽는 순간 누르고 있던 입력이 모두 떨어질 때까지 기다린다
	if (!m_inputReleased)
	{
		if (IsAnyInputDown())
		{
			return 0;
		}

		m_inputReleased = true;

		return 0;
	}

	//R : 로비로 돌아가 다시 도전
	if (GetAsyncKeyState('R') & 0x8000)
	{
		GameSound::Play(GameSound::SND_UI_CLICK);

		g_pApp->ChangeScene(
			GAME_PHASE::SCENE_LOBBY
		);

		return 0;
	}

	//그 밖의 아무 입력 : 종료
	if (IsAnyInputDown())
	{
		PostQuitMessage(0);

		return 0;
	}

	return 0;
}

//결과 화면 출력
int ScenePlayResult::Render()
{
	float screenWidth =
		(float)g2_GetScnW();

	float screenHeight =
		(float)g2_GetScnH();

	//결과 이미지를 화면 전체에 깐다
	if (m_txResult != -1)
	{
		float imageWidth =
			(float)g2_TextureWidth(m_txResult);

		float imageHeight =
			(float)g2_TextureHeight(m_txResult);

		if (imageWidth > 0.0f && imageHeight > 0.0f)
		{
			VEC2 position{ 0.0f, 0.0f };

			VEC2 scale{
				screenWidth / imageWidth,
				screenHeight / imageHeight
			};

			g2_Draw2D(
				m_txResult,
				nullptr,
				&position,
				&scale
			);
		}
	}

	//결과 문구
	if (s_isClear)
	{
		g2_FontDrawText(
			m_font1,
			{ (LONG)(screenWidth * 0.36f), 70 },
			0xFFFFFFFF,
			"VICTORY"
		);
	}
	else
	{
		g2_FontDrawText(
			m_font1,
			{ (LONG)(screenWidth * 0.37f), 70 },
			0xFFFF4444,
			"DEFEAT"
		);
	}

	//전과 패널
	{
		float panelW = 360.0f;
		float panelH = 150.0f;

		float panelX = (screenWidth - panelW) * 0.5f;
		float panelY = screenHeight * 0.52f;

		GraphicEngine::DrawRect(
			panelX, panelY, panelW, panelH,
			GraphicEngine::UI_PANEL
		);

		GraphicEngine::DrawFrame(
			panelX, panelY, panelW, panelH,
			3.0f,
			GraphicEngine::UI_CYAN
		);

		char killText[64];

		sprintf_s(killText, "KILLS      %d", s_killCount);

		RECT killRect{
			(LONG)(panelX + 24.0f), (LONG)(panelY + 22.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 54.0f)
		};

		g2_FontDrawText(m_fontBody, killRect, 0xFFFFFFFF, killText);

		char timeText[64];

		sprintf_s(
			timeText,
			"TIME       %02d:%02d",
			s_playSeconds / 60,
			s_playSeconds % 60
		);

		RECT timeRect{
			(LONG)(panelX + 24.0f), (LONG)(panelY + 58.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 90.0f)
		};

		g2_FontDrawText(m_fontBody, timeRect, 0xFFFFFFFF, timeText);

		RECT guideRect{
			(LONG)(panelX + 24.0f), (LONG)(panelY + 104.0f),
			(LONG)(panelX + panelW - 10.0f), (LONG)(panelY + 140.0f)
		};

		g2_FontDrawText(
			m_fontBody, guideRect, 0xFFFFE066,
			"R : RETRY    ANY KEY : EXIT"
		);
	}

	return 0;
}

//결과 화면 리소스 해제
int ScenePlayResult::Destroy()
{
	if (m_txResult != -1)
	{
		g2_TextureRelease(m_txResult);
		m_txResult = -1;
	}

	return 0;
}
