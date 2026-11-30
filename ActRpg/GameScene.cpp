#include <glc2d.h>
#include <windows.h>
#include "GameScene.h"
#include "GameInput.h"

GameScene::GameScene()
{
	m_message = "Game Scene";
}

GameScene::~GameScene()
{
}

int GameScene::Init()
{
	//씬을 다시 들어올 때마다 폰트를 새로 만들지 않는다
	if (m_font1 == -1)
	{
		m_font1 = g2_FontCreate("netmarble Medium", 64);
	}

	return 0;
}

int GameScene::Destroy()
{
	return 0;
}

int GameScene::Update()
{
	return 0;
}

int GameScene::Render()
{
	g2_FontDrawText(m_font1, { 10, 10 }, 0xFFFF00FF, m_message.c_str());
	return 0;
}
