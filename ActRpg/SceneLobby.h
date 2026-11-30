#pragma once
#include "GameScene.h"

class SceneLobby : public GameScene
{
public:
	SceneLobby();

	int Init() override;
	int Update() override;
	int Render() override;
	int Destroy() override;

private:
	int m_txLobbyBG = -1;

	//브리핑용 작은 글꼴
	int m_fontTitle = -1;
	int m_fontBody = -1;

	//깜빡임 표시용 시간
	unsigned long long m_enterTime = 0;
};
