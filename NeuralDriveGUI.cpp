
#include "NeuralDriveGUI.h"
#include "IControls.h"
#include "../FMR_Library/FMR_Pedal/PedalFactory.h"

#ifdef __APPLE__
  #include "mac_assets.h"
  #define LOAD_BMP(file, data, n)     pGraphics->LoadBitmap(file, data, sizeof(data), n)
#else
  #define LOAD_BMP(file, data, n)     pGraphics->LoadBitmap(file, n)
#endif

void NeuralDriveGUI::Build(iplug::igraphics::IGraphics* pGraphics, float x, float y, int slot, bool displayLed)
{
	using namespace iplug::igraphics;
	
	const IBitmap knobBitmap = LOAD_BMP(KNOB_NUM_FN, kKnobNum, 101);
	const IBitmap rotaryBitmap = LOAD_BMP(ROTARY_8_FN, kRotary8, 8);
	const IBitmap footswBitmap = LOAD_BMP(FOOTSW_FN, kFootSw, 2);
	const IBitmap boitierBitmap = LOAD_BMP(BOITIER_FN, kBoitier, 1);

	const IBitmap fondBitmap = LOAD_BMP(NEURALDRIVE_FN, kNeuralDrive, 1);

	auto at = [&](const IRECT& r) { return r.GetTranslated(x, y); };

	//  x /  y     
	// 42 / 81		126 / 81	210 / 81
	// 42 / 200		126 / 200	210 / 200
	//				126 / 337
	//				126 / 415

	// 49 / 129		133 / 129	217 / 129
	// 49 / 248		133 / 248	217 / 248
	//				133 / 385
	//				133 / 463

	const IRECT boitier = at(IRECT(0, 0, 266, 535));
	const IRECT Led = at(IRECT(93, 320, 173, 418));
	const IRECT faceAvant = at(IRECT(7, 48, 258, 527));

	const IRECT gainKnob = at(IRECT(6, 68, 86, 148));
	const IRECT toneKnob = at(IRECT(93, 68, 173, 148));
	const IRECT volumeKnob = at(IRECT(180, 68, 260, 148));

	const IRECT typeKnob = at(IRECT(93, 190, 173, 270));

	const IRECT inputLed = at(IRECT(68, 394, 198, 532));
	const IRECT footSw = at(IRECT(88, 414, 178, 512));
  
	pGraphics->AttachControl(new IBitmapControl(boitier, boitierBitmap));
	pGraphics->AttachControl(new ILEDControl(Led, LedRouge), slot + NlDe_kCtrlLED + kNumStartLED);
	pGraphics->AttachControl(new IBitmapControl(faceAvant, fondBitmap));

	pGraphics->AttachControl(new IBKnobControl(gainKnob, knobBitmap, slot + NlDe_kGain));
	pGraphics->AttachControl(new IBKnobControl(toneKnob, knobBitmap, slot + NlDe_kTone));
	pGraphics->AttachControl(new IBKnobControl(volumeKnob, knobBitmap, slot + NlDe_kVolume));

	pGraphics->AttachControl(new IBKnobControl(typeKnob, rotaryBitmap, slot + NlDe_kType));

	if( displayLed )	pGraphics->AttachControl(new ILEDControl(inputLed, LedVerte), slot + NlDe_kCtrlInputLED + kNumStartLED);
	pGraphics->AttachControl(new IBSwitchControl(footSw, footswBitmap, slot + NlDe_kFootSw));
}

PEDAL_FACTORY(NeuralDrive, NeuralDriveDSP, NeuralDriveGUI)