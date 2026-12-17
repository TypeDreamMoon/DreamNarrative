// Copyright DreamMoon. All Rights Reserved.

#pragma once

#include "DreamNarrativeStageData.h"
#include "DreamStagePose.h"

namespace DreamNarrative
{
	using DreamStage::GetDnaMaskEnvelope;
	using DreamStage::EvaluateDnaStageView;
	using DreamStage::IsDnaStageCue;
	using DreamStage::IsDnaStageLeg;
	using DreamStage::FindDnaStageGoal;
	using DreamStage::GetDnaStageLegEnd;
	using DreamStage::GetDnaStageLegLength;
	using DreamStage::GetDnaStageLegProgress;
	using DreamStage::SampleDnaStageBlocking;

	/** Narrative previews use the same project light floor as the narrative director. */
	DREAMNARRATIVESTAGE_API FDnaStagePose SampleDnaStage(const FDnaStageData& Stage, float Time, float UnitSeconds = 1.f);
}
