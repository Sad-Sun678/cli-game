#pragma once 
#include <ui_types.h>

struct DryingScreen{
	ncplane *root;
	GameScreens key = GameScreens::drying;
};