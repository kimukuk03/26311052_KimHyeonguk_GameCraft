#pragma once
#include "GameScene.h"

class SceneBegin : public GameScene
{
public:
	SceneBegin();

	// 시작 화면 이미지 불러오기
	int Init() override;

	// 입력 처리
	int Update() override;

	// 시작 화면 출력
	int Render() override;

	// 이미지 메모리 해제
	int Destroy() override;

private:
	// 마우스가 버튼 위에 있는지 검사
	bool IsMouseOnStart(int mouseX, int mouseY) const;
	bool IsMouseOnExit(int mouseX, int mouseY) const;

protected:
	// 시작 화면 배경 이미지의 텍스처 번호
	int m_txBG = -1;

	// 지금 마우스가 올라가 있는 버튼 (0:없음, 1:START, 2:EXIT)
	int m_hoverButton = 0;
};
