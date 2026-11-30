#pragma once
#include <vector>
#include "GameTime.h"
#include "GraphicEngine.h"
#include "GameScene.h"

class GameInput;
class GameScene;

class App
{
public:
	App();
	virtual ~App();

	virtual int Init();
	virtual void Destroy();
	virtual int  Update();
	virtual int  Render();

	int Run();

public:
	void ChangeScene(GAME_PHASE nextScene);
	
	GameTime* GetGameTime()
	{
		return &m_gameTime;
	}
protected:
	GraphicEngine::GAME_WINDOW m_gameWin
	{
		120, 50
		, 960, 600
		, "STAR MARINE"
		, true
		, 1.4F
	};
	GraphicEngine m_graphicEngine{};
	GameTime	m_gameTime	 {};
	GameInput*	m_pGameInput {};
	
	std::vector<GameScene*> m_sceneList;
	GameScene* m_pGameScene		{};	// 현재의 게임씬
	bool       m_sceneChanged	{};
	GAME_PHASE m_sceneCurrent	{SCENE_BEGIN};
	GAME_PHASE m_sceneNext		{};
	bool       m_destroyed		{};	// 중복 해제 방지
};

extern App* g_pApp;

