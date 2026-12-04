#pragma once

#include "HumanFishingAudio.h"
#include "Input/Reply.h"

/** One semantic click owner. Result actions emit success OR refusal, never a second generic click. */
namespace HumanFishingUI
{
inline FReply Action(const UObject* Context,EHumanFishingSFX Event,TFunctionRef<FReply()> Callback)
{HumanFishingAudio::Play(Context,Event);return Callback();}
inline FReply ResultAction(const UObject* Context,EHumanFishingSFX Success,TFunctionRef<bool()> Callback)
{const bool bSuccess=Callback();HumanFishingAudio::Play(Context,bSuccess?Success:EHumanFishingSFX::Denied);return FReply::Handled();}
}
