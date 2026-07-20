#pragma once

#include "IPlug_include_in_plug_hdr.h"

constexpr int kNumPresets = 1;

enum EParams
{
  kAmount = 0,
  kNumParams
};

using namespace iplug;
using namespace igraphics;

class SideContour final : public Plugin
{
public:
  explicit SideContour(const InstanceInfo& info);

#if IPLUG_DSP
  void GetBusName(ERoute direction, int busIdx, int nBuses, WDL_String& name) const override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
#endif
};

