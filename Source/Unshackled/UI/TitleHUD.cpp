#include "UI/TitleHUD.h"
#include "Engine/Canvas.h"
ATitleHUD::ATitleHUD()
{
	MenuTopFraction = 0.36f;
	MenuOptionScale = 3.0f;
	MenuRowHeight = 44.0f;
	MenuPanelWidth = 420.0f;
	MenuHintScale = 2.0f;
	MenuQuestionScale = 2.0f;
}
void ATitleHUD::DrawExtraHUD()
{
	DrawRect(BackgroundColor, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	float CenterX = Canvas->SizeX / 2.0f;
	float TitleTop = Canvas->SizeY * TitleTopFraction;
	DrawMenuText(GameTitle, TitleColor, CenterX, TitleTop, TitleScale);
}
