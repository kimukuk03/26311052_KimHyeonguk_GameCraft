#include "App.h"
#include "GameInput.h"
#include "GameSound.h"
#include "GameScene.h"
#include "SceneBegin.h"
#include "SceneLobby.h"
#include "ScenePlay.h"
#include "ScenePlayResult.h"

App* g_pApp;

App::App()
{
	g_pApp = this;
	m_pGameInput = new GameInput;

	m_sceneList.push_back(new SceneBegin);
	m_sceneList.push_back(new SceneLobby);
	m_sceneList.push_back(new ScenePlay);
	m_sceneList.push_back(new ScenePlayResult);

	m_pGameScene = m_sceneList[m_sceneCurrent];
}

App::~App()
{
	//혹시 Destroy가 불리지 않았어도 여기서 정리한다
	Destroy();
}

int App::Init()
{
	// Glc2d 초기화
	if (0 > m_graphicEngine.Init(m_gameWin))
		return -1;

	m_graphicEngine.SetColor(0xFF006699);

	// GameTime 초기화
	m_gameTime.Init();

	// 폰트 파일 로드
	g2_FontRegisterFile("resource/netmarbleM.ttf");

	// UI 단색 이미지 로드
	GraphicEngine::LoadUiAssets();

	// 효과음 로드
	GameSound::Init();

	// Input 초기화
	if (0 > m_pGameInput->Init())
	{
		Destroy();
		return -2;
	}

	//게임 씬 초기화
	if (0 > m_pGameScene->Init())
	{
		Destroy();
		return -3;
	}

	return 0;
}

void App::Destroy()
{
	//두 번 호출되어도 안전하게
	if (m_destroyed)
	{
		return;
	}

	m_destroyed = true;

	//현재 씬이 쥐고 있는 리소스부터 정리
	if (m_pGameScene)
	{
		m_pGameScene->Destroy();
		m_pGameScene = nullptr;
	}

	//생성한 모든 씬 해제
	for (size_t i = 0; i < m_sceneList.size(); i++)
	{
		delete m_sceneList[i];
		m_sceneList[i] = nullptr;
	}

	m_sceneList.clear();

	//효과음 해제
	GameSound::Release();

	//UI 이미지 해제
	GraphicEngine::ReleaseUiAssets();

	if (m_pGameInput) {
		delete m_pGameInput; m_pGameInput = nullptr;
	}
}

int  App::Update()
{
	//정리가 끝난 뒤에는 아무것도 하지 않는다
	if (m_destroyed || m_pGameScene == nullptr)
	{
		return 0;
	}

	// update change scene
	if (m_sceneChanged)
	{
		m_pGameScene->Destroy();			// 현재의 게임 씬 해제

		m_sceneChanged = false;
		m_sceneCurrent = m_sceneNext;		// 다음 씬을 현재 씬으로
		m_pGameScene   = m_sceneList[m_sceneCurrent];

		m_pGameScene->Init();				// 설정된 현재 씬을 초기화
	}
	 
	// GameTime 업데이트
	m_gameTime.Update();
	
	// Input 업데이트
	if (0 > m_pGameInput->Update())
	{
		return -1;
	}

	// GameScene 업데이트
	if(0>m_pGameScene->Update())
	{
		return -1;
	}

	return 0;
}


int  App::Render()
{
	if (m_destroyed || m_pGameScene == nullptr)
	{
		return 0;
	}

	// GameScene 렌더링
	if (0 > m_pGameScene->Render())
	{
		return -1;
	}

	return 0;
}

int App::Run()
{
	m_graphicEngine.Run();

	this->Destroy();
	return 0;
}

void App::ChangeScene(GAME_PHASE nextScene)
{
	m_sceneChanged = true;
	m_sceneNext = nextScene;
}
