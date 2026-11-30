#pragma once

#include "GameScene.h"

class ScenePlayResult : public GameScene
{
public:
	ScenePlayResult();

	int Init() override;
	int Update() override;
	int Render() override;
	int Destroy() override;

	//true면 승리, false면 패배
	static void SetResult(
		bool isClear,
		int killCount,
		int playSeconds
	);

private:
	//승리 여부와 전과
	static bool s_isClear;
	static int  s_killCount;
	static int  s_playSeconds;

	//결과 화면 이미지
	int m_txResult = -1;

	//통계용 글꼴
	int m_fontBody = -1;

	//결과 화면 진입 시각
	unsigned long long m_enterTime = 0;

	//들어올 때 누르고 있던 키를 모두 뗐는지
	//(죽는 순간 누르던 마우스로 바로 꺼지는 것을 막는다)
	bool m_inputReleased = false;
};
