// Copyright DreamMoon. All Rights Reserved.

#pragma once

#include "Lang/DnaDiagnostic.h"
#include "DreamStageText/StageLexer.h"

namespace UE::DreamNarrative::Lang
{
	using ::DreamStage::Syntax::NormalizeDnaPunctuation;
	using ::DreamStage::Syntax::IsDnaIdentifierStart;
	using ::DreamStage::Syntax::IsDnaIdentifierChar;
	using ::DreamStage::Syntax::IsDnaSpace;
	using ::DreamStage::Syntax::FDnaRawLine;
	using ::DreamStage::Syntax::FDnaScanResult;
	using ::DreamStage::Syntax::ScanDnaLines;
	using ::DreamStage::Syntax::FindDnaCommentStart;
	using ::DreamStage::Syntax::EDnaTokenKind;
	using ::DreamStage::Syntax::EDnaKeyword;
	using ::DreamStage::Syntax::FDnaToken;
	using ::DreamStage::Syntax::LexToString;
	using ::DreamStage::Syntax::TryGetDnaKeyword;
	using ::DreamStage::Syntax::TokenizeDnaSegment;
	using ::DreamStage::Syntax::TryParseDnaDuration;
	DREAMNARRATIVECOMPILER_API bool IsDnaReservedWord(const FString& Word);
}
