// Copyright DreamMoon. All Rights Reserved.

#include "DreamNarrativeStagePose.h"
#include "DreamNarrativeSettings.h"

FDnaStagePose DreamNarrative::SampleDnaStage(const FDnaStageData& Stage, float Time, float UnitSeconds)
{
	return DreamStage::SampleDnaStage(Stage, Time, UnitSeconds, UDreamNarrativeSettings::Get()->LightRampFloor);
}
