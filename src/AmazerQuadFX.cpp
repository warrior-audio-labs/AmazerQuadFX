#include "plugin.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <random>
#include <string>
#include <vector>

// AmazerQuad FX (Warrior Audio Labs): stereo multi-effects processor and
// AmazerQuad companion return unit. Insert path: ladder LP -> overdrive ->
// multimode SVF (per-section bypasses); parallel chorus / ping-pong delay /
// algorithmic reverb fed by internal post-filter taps plus external stereo
// send inputs; 2 assignable envelopes + 2 assignable LFOs modulate filters
// and effects; fixed CVs plus 3 assignable CV inputs. Full-live panel.

static float fxSan(float v) { return std::isfinite(v) ? v : 0.f; }
static float fxClamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
static int fxClampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float fxClampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static bool fxParseFloat(const std::string& s, float* out) {
	const char* c = s.c_str();
	while (*c && !((*c >= '0' && *c <= '9') || *c == '-' || *c == '+')) c++;
	if (!*c) return false;
	char* end = nullptr;
	float v = std::strtof(c, &end);
	if (end == c || !std::isfinite(v)) return false;
	*out = v;
	return true;
}
static float fxLogFrac(float v, float mn, float mx) {
	v = fxClampf(v, mn, mx);
	return fxClamp01(std::log(v / mn) / std::log(mx / mn));
}
static float fxFromLogFrac(float f, float mn, float mx) { return mn * std::pow(mx / mn, fxClamp01(f)); }
static float fxTimeSec(float frac) { return fxFromLogFrac(frac, 0.001f, 10.f); }
static float fxTimeFrac(float sec) { return fxLogFrac(sec, 0.001f, 10.f); }

static const char* const FX_MODE_LABELS[6] = {"LP", "BP", "HP1", "HP2", "BS", "PK"};
static const char* const FX_LFO_WAVE_LABELS[8] = {"Sine", "Triangle", "Saw", "Square", "Pulse", "Ramp", "Random Stepped", "Random Smooth"};
static const char* const FX_SYNC_LABELS[6] = {"Free", "1/4", "1/4T", "1/8", "1/8T", "1/16"};
static const float FX_SYNC_QN[6] = {0.f, 1.f, 2.f / 3.f, 0.5f, 1.f / 3.f, 0.25f};
static const char* const FX_DEST_LABELS[17] = {"Ladder Frequency", "Ladder Resonance", "Drive", "Multimode Frequency",
	"Multimode Resonance", "Chorus Rate", "Chorus Depth", "Chorus Mix", "Delay Time", "Delay Feedback",
	"Delay Mix", "Reverb Decay", "Reverb Mix", "Main Level", "Chorus Send", "Delay Send", "Reverb Send"};
static const char* const FX_CVDEST_LABELS[16] = {"Env 1 Attack", "Env 1 Decay", "Env 1 Sustain", "Env 1 Release",
	"Env 2 Attack", "Env 2 Decay", "Env 2 Sustain", "Env 2 Release", "LFO 1 Rate", "LFO 2 Rate", "Chorus Rate",
	"Chorus Depth", "Delay Feedback", "Reverb Decay", "Ladder Resonance", "Multimode Resonance"};

struct LogFreqQuantity : ParamQuantity {
	float mn = 20.f, mx = 12000.f;
	int effKind = 0; // 1 ladder frac, 2 multi frac (read module eff members)
	float fracVal();
	std::string getDisplayValueString() override;
	float getDisplayValue() override;
	void setDisplayValue(float v) override;
	void setDisplayValueString(std::string s) override {
		float v = 0.f;
		if (fxParseFloat(s, &v)) setDisplayValue(v);
	}
};
struct LogTimeQuantity : ParamQuantity {
	float mn = 0.001f, mx = 10.f;
	int effKind = 0; // 3 delay ms, 4 reverb decay frac
	float fracVal();
	std::string getDisplayValueString() override;
	float getDisplayValue() override;
	void setDisplayValue(float v) override;
	void setDisplayValueString(std::string s) override {
		float v = 0.f;
		if (!fxParseFloat(s, &v)) return;
		if (s.find("ms") != std::string::npos) v /= 1000.f;
		setDisplayValue(v);
	}
};
struct LogRateQuantity : ParamQuantity {
	float mn = 0.01f, mx = 100.f;
	int effKind = 0; // 5 chorus rate frac
	float fracVal();
	std::string getDisplayValueString() override;
	float getDisplayValue() override;
	void setDisplayValue(float v) override;
	void setDisplayValueString(std::string s) override {
		float v = 0.f;
		if (fxParseFloat(s, &v)) setDisplayValue(v);
	}
};
struct SignedPercentQuantity : ParamQuantity {
	int effKind = 0; // 1..14 -> module effLin[] (effective value under modulation)
	float effVal();
	std::string getDisplayValueString() override;
	float getDisplayValue() override;
	void setDisplayValue(float v) override { setValue(fxClampf(v / 100.f, minValue, maxValue)); }
	void setDisplayValueString(std::string s) override {
		float v = 0.f;
		if (fxParseFloat(s, &v)) setDisplayValue(v);
	}
};
struct LabelQuantity : ParamQuantity {
	const char* const* labels = nullptr;
	int count = 0;
	int base = 0;
	std::string getDisplayValueString() override {
		if (!labels || count <= 0) return "";
		int v = fxClampi((int) std::round(fxSan(getValue())), 0, count - 1) + base;
		if (v < 0 || v >= count) return "";
		return labels[v];
	}
	void setDisplayValueString(std::string s) override {
		if (labels) {
			for (int i = 0; i < count; i++)
				if (s == labels[i]) { setValue((float) i); return; }
		}
		float v = 0.f;
		if (fxParseFloat(s, &v)) setValue((float) fxClampi((int) std::round(v) - base, 0, 64));
	}
};

struct AmazerQuadFX : Module {
	enum ParamId {
		LADDER_FREQ_PARAM, LADDER_RES_PARAM, LADDER_BYPASS_PARAM, DRIVE_PARAM, DRIVE_BYPASS_PARAM,
		MULTI_FREQ_PARAM, MULTI_RES_PARAM, MULTI_MODE_PARAM, MULTI_BYPASS_PARAM,
		ENV1_A_PARAM, ENV1_D_PARAM, ENV1_S_PARAM, ENV1_R_PARAM, ENV1_DEST_PARAM, ENV1_AMOUNT_PARAM,
		ENV2_A_PARAM, ENV2_D_PARAM, ENV2_S_PARAM, ENV2_R_PARAM, ENV2_DEST_PARAM, ENV2_AMOUNT_PARAM,
		LFO1_RATE_PARAM, LFO1_WAVE_PARAM, LFO1_DEST_PARAM, LFO1_AMOUNT_PARAM,
		LFO2_RATE_PARAM, LFO2_WAVE_PARAM, LFO2_DEST_PARAM, LFO2_AMOUNT_PARAM,
		ASSIGN1_DEST_PARAM, ASSIGN1_AMOUNT_PARAM, ASSIGN2_DEST_PARAM, ASSIGN2_AMOUNT_PARAM, ASSIGN3_DEST_PARAM, ASSIGN3_AMOUNT_PARAM,
		LADDER_CV_AMOUNT_PARAM, MULTI_CV_AMOUNT_PARAM, DRIVE_CV_AMOUNT_PARAM, DELAY_CV_AMOUNT_PARAM,
		CHORUS_RATE_PARAM, CHORUS_DEPTH_PARAM, CHORUS_MIX_PARAM, CHORUS_SEND_PARAM,
		DELAY_TIME_PARAM, DELAY_SYNC_PARAM, DELAY_FEEDBACK_PARAM, DELAY_PINGPONG_PARAM, DELAY_MIX_PARAM, DELAY_SEND_PARAM,
		REVERB_DECAY_PARAM, REVERB_PREDELAY_PARAM, REVERB_TONE_PARAM, REVERB_MIX_PARAM, REVERB_SEND_PARAM,
		MAIN_LEVEL_PARAM,
		BYPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AUDIO_LEFT_INPUT, AUDIO_RIGHT_INPUT,
		CHORUS_SEND_LEFT_INPUT, CHORUS_SEND_RIGHT_INPUT,
		DELAY_SEND_LEFT_INPUT, DELAY_SEND_RIGHT_INPUT,
		REVERB_SEND_LEFT_INPUT, REVERB_SEND_RIGHT_INPUT,
		GATE_INPUT, CLOCK_INPUT, LADDER_CV_INPUT, MULTI_CV_INPUT, DRIVE_CV_INPUT, DELAY_TIME_CV_INPUT,
		ASSIGN1_CV_INPUT, ASSIGN2_CV_INPUT, ASSIGN3_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId { MAIN_LEFT_OUTPUT, MAIN_RIGHT_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	struct EnvState {
		int stage = 0;
		int seg = 0;
		float level = 0.f;
		void reset() { stage = 0; seg = 0; level = 0.f; }
	};
	struct ChanState {
		float lad[4] = {0.f, 0.f, 0.f, 0.f};
		float svfLow = 0.f, svfBand = 0.f, hp1 = 0.f;
		std::vector<float> chorBuf;
		int chorIdx = 0;
		std::vector<float> revPdBuf;
		int revPdIdx = 0;
		void reset() {
			for (float& x : lad) x = 0.f;
			svfLow = svfBand = hp1 = 0.f;
		}
	};
	ChanState chan[2];
	EnvState env1St, env2St;
	float lfoPhase[2] = {0.f, 0.f};
	float lfoRandHold[2] = {0.f, 0.f};
	float lfoRandSmooth[2] = {0.f, 0.f};
	float chorPhase = 0.f;
	std::vector<float> delayBuf[2];
	int delayIdx = 0;
	std::vector<float> combBuf[2][4];
	int combIdx[2][4] = {};
	float combFilt[2][4] = {};
	std::vector<float> apBuf[2][2];
	int apIdx[2][2] = {};
	double bufSr = 0.0;
	dsp::SchmittTrigger gateTrig;
	dsp::SchmittTrigger clockTrig;
	double clockInterval = 22050.0;
	double sinceClock = 0.0;
	bool clockSeeded = false;
	std::mt19937 lfoRng{424242u};
	// Effective values for spoken quantities.
	float effLadderFreqFrac = 0.5f, effMultiFreqFrac = 0.8f;
	float effDelayMs = 300.f, effReverbDecayFrac = 0.7f, effChorusRateFrac = 0.f;
	// Linear effective values by SignedPercent effKind: 1 LadderRes, 2 Drive,
	// 3 MultimodeRes, 4 ChorusDepth, 5 ChorusMix, 6 ChorusSend, 7 DelayFeedback,
	// 8 DelayMix, 9 DelaySend, 10 ReverbMix, 11 ReverbSend, 12 MainLevel,
	// 13 Env1Sustain, 14 Env2Sustain.
	float effLin[15] = {};
	// Envelope stage effective fractions (destination order 0..7:
	// Env1 A/D/S/R, Env2 A/D/S/R) and LFO rate effective fractions.
	float effEnvStage[8] = {};
	float effLfoRateFrac[2] = {0.5f, 0.5f};

	std::mt19937 modRng{987654321u}; // UI-thread only (context-menu randomize)

	void resetModulationDefaults() {
		auto setP = [&](int id, float v) { params[id].setValue(v); };
		setP(ENV1_DEST_PARAM, 0.f); setP(ENV1_AMOUNT_PARAM, 1.f);
		setP(ENV2_DEST_PARAM, 0.f); setP(ENV2_AMOUNT_PARAM, 1.f);
		setP(LFO1_DEST_PARAM, 0.f); setP(LFO1_AMOUNT_PARAM, 0.5f);
		setP(LFO2_DEST_PARAM, 0.f); setP(LFO2_AMOUNT_PARAM, 0.5f);
		setP(ASSIGN1_DEST_PARAM, 0.f); setP(ASSIGN1_AMOUNT_PARAM, 1.f);
		setP(ASSIGN2_DEST_PARAM, 8.f); setP(ASSIGN2_AMOUNT_PARAM, 1.f);
		setP(ASSIGN3_DEST_PARAM, 10.f); setP(ASSIGN3_AMOUNT_PARAM, 1.f);
	}

	void randomizeModulation() {
		std::uniform_real_distribution<float> u01(0.f, 1.f);
		std::uniform_real_distribution<float> uSign(-1.f, 1.f);
		auto setP = [&](int id, float v) { params[id].setValue(v); };
		for (int e = 0; e < 2; e++) {
			int base = e == 0 ? ENV1_A_PARAM : ENV2_A_PARAM;
			setP(base + 0, u01(modRng));
			setP(base + 1, u01(modRng));
			setP(base + 2, u01(modRng));
			setP(base + 3, u01(modRng));
			setP(base + 4, (float) fxClampi((int) (u01(modRng) * 17.f), 0, 16));
			setP(base + 5, uSign(modRng));
		}
		for (int li = 0; li < 2; li++) {
			int base = li == 0 ? LFO1_RATE_PARAM : LFO2_RATE_PARAM;
			setP(base + 0, u01(modRng));
			setP(base + 2, (float) fxClampi((int) (u01(modRng) * 17.f), 0, 16));
			setP(base + 3, uSign(modRng));
		}
		setP(ASSIGN1_DEST_PARAM, (float) fxClampi((int) (u01(modRng) * 16.f), 0, 15));
		setP(ASSIGN1_AMOUNT_PARAM, uSign(modRng));
		setP(ASSIGN2_DEST_PARAM, (float) fxClampi((int) (u01(modRng) * 16.f), 0, 15));
		setP(ASSIGN2_AMOUNT_PARAM, uSign(modRng));
		setP(ASSIGN3_DEST_PARAM, (float) fxClampi((int) (u01(modRng) * 16.f), 0, 15));
		setP(ASSIGN3_AMOUNT_PARAM, uSign(modRng));
	}

	AmazerQuadFX() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		// Filters & Drive
		{
			auto* q = configParam<LogFreqQuantity>(LADDER_FREQ_PARAM, 0.f, 1.f, fxLogFrac(800.f, 20.f, 12000.f), "Ladder Frequency");
			q->effKind = 1;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(LADDER_RES_PARAM, 0.f, 1.f, 0.1f, "Ladder Resonance");
			q->effKind = 1;
		}
		configSwitch(LADDER_BYPASS_PARAM, 0.f, 1.f, 0.f, "Ladder Bypass", {"Off", "On"});
		{
			auto* q = configParam<SignedPercentQuantity>(DRIVE_PARAM, 0.f, 1.f, 0.f, "Drive");
			q->effKind = 2;
		}
		configSwitch(DRIVE_BYPASS_PARAM, 0.f, 1.f, 0.f, "Drive Bypass", {"Off", "On"});
		{
			auto* q = configParam<LogFreqQuantity>(MULTI_FREQ_PARAM, 0.f, 1.f, fxLogFrac(8000.f, 20.f, 12000.f), "Multimode Frequency");
			q->effKind = 2;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(MULTI_RES_PARAM, 0.f, 1.f, 0.1f, "Multimode Resonance");
			q->effKind = 3;
		}
		{
			auto* q = configParam<LabelQuantity>(MULTI_MODE_PARAM, 0.f, 5.f, 0.f, "Multimode Mode");
			q->labels = FX_MODE_LABELS; q->count = 6; q->snapEnabled = true;
		}
		configSwitch(MULTI_BYPASS_PARAM, 0.f, 1.f, 0.f, "Multimode Bypass", {"Off", "On"});

		// Modulation: envelopes (explicit ids/names for auditability)
		{
			auto* q = configParam<LogTimeQuantity>(ENV1_A_PARAM, 0.f, 1.f, fxTimeFrac(0.01f), "Envelope 1 Attack");
			q->effKind = 10;
		}
		{
			auto* q = configParam<LogTimeQuantity>(ENV1_D_PARAM, 0.f, 1.f, fxTimeFrac(0.2f), "Envelope 1 Decay");
			q->effKind = 11;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(ENV1_S_PARAM, 0.f, 1.f, 0.5f, "Envelope 1 Sustain");
			q->effKind = 13;
		}
		{
			auto* q = configParam<LogTimeQuantity>(ENV1_R_PARAM, 0.f, 1.f, fxTimeFrac(0.3f), "Envelope 1 Release");
			q->effKind = 12;
		}
		{
			auto* q = configParam<LabelQuantity>(ENV1_DEST_PARAM, 0.f, 16.f, 0.f, "Envelope 1 Destination");
			q->labels = FX_DEST_LABELS; q->count = 17; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(ENV1_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Envelope 1 Amount");
		{
			auto* q = configParam<LogTimeQuantity>(ENV2_A_PARAM, 0.f, 1.f, fxTimeFrac(0.01f), "Envelope 2 Attack");
			q->effKind = 13;
		}
		{
			auto* q = configParam<LogTimeQuantity>(ENV2_D_PARAM, 0.f, 1.f, fxTimeFrac(0.2f), "Envelope 2 Decay");
			q->effKind = 14;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(ENV2_S_PARAM, 0.f, 1.f, 0.5f, "Envelope 2 Sustain");
			q->effKind = 14;
		}
		{
			auto* q = configParam<LogTimeQuantity>(ENV2_R_PARAM, 0.f, 1.f, fxTimeFrac(0.3f), "Envelope 2 Release");
			q->effKind = 15;
		}
		{
			auto* q = configParam<LabelQuantity>(ENV2_DEST_PARAM, 0.f, 16.f, 0.f, "Envelope 2 Destination");
			q->labels = FX_DEST_LABELS; q->count = 17; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(ENV2_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Envelope 2 Amount");

		// Modulation: LFOs
		{
			auto* q = configParam<LogRateQuantity>(LFO1_RATE_PARAM, 0.f, 1.f, fxLogFrac(1.f, 0.01f, 100.f), "LFO 1 Rate");
			q->effKind = 6;
		}
		{
			auto* q = configParam<LabelQuantity>(LFO1_WAVE_PARAM, 0.f, 7.f, 0.f, "LFO 1 Waveform");
			q->labels = FX_LFO_WAVE_LABELS; q->count = 8; q->snapEnabled = true;
		}
		{
			auto* q = configParam<LabelQuantity>(LFO1_DEST_PARAM, 0.f, 16.f, 0.f, "LFO 1 Destination");
			q->labels = FX_DEST_LABELS; q->count = 17; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(LFO1_AMOUNT_PARAM, -1.f, 1.f, 0.5f, "LFO 1 Amount");
		{
			auto* q = configParam<LogRateQuantity>(LFO2_RATE_PARAM, 0.f, 1.f, fxLogFrac(1.f, 0.01f, 100.f), "LFO 2 Rate");
			q->effKind = 7;
		}
		{
			auto* q = configParam<LabelQuantity>(LFO2_WAVE_PARAM, 0.f, 7.f, 0.f, "LFO 2 Waveform");
			q->labels = FX_LFO_WAVE_LABELS; q->count = 8; q->snapEnabled = true;
		}
		{
			auto* q = configParam<LabelQuantity>(LFO2_DEST_PARAM, 0.f, 16.f, 0.f, "LFO 2 Destination");
			q->labels = FX_DEST_LABELS; q->count = 17; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(LFO2_AMOUNT_PARAM, -1.f, 1.f, 0.5f, "LFO 2 Amount");

		// Assignable CVs
		{
			auto* q = configParam<LabelQuantity>(ASSIGN1_DEST_PARAM, 0.f, 15.f, 0.f, "Assign CV 1 Destination");
			q->labels = FX_CVDEST_LABELS; q->count = 16; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(ASSIGN1_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Assign CV 1 Amount");
		{
			auto* q = configParam<LabelQuantity>(ASSIGN2_DEST_PARAM, 0.f, 15.f, 8.f, "Assign CV 2 Destination");
			q->labels = FX_CVDEST_LABELS; q->count = 16; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(ASSIGN2_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Assign CV 2 Amount");
		{
			auto* q = configParam<LabelQuantity>(ASSIGN3_DEST_PARAM, 0.f, 15.f, 10.f, "Assign CV 3 Destination");
			q->labels = FX_CVDEST_LABELS; q->count = 16; q->snapEnabled = true;
		}
		configParam<SignedPercentQuantity>(ASSIGN3_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Assign CV 3 Amount");

		configParam<SignedPercentQuantity>(LADDER_CV_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Ladder CV Amount");
		configParam<SignedPercentQuantity>(MULTI_CV_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Multimode CV Amount");
		configParam<SignedPercentQuantity>(DRIVE_CV_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Drive CV Amount");
		configParam<SignedPercentQuantity>(DELAY_CV_AMOUNT_PARAM, -1.f, 1.f, 1.f, "Delay CV Amount");

		// Chorus
		{
			auto* q = configParam<LogRateQuantity>(CHORUS_RATE_PARAM, 0.f, 1.f, fxLogFrac(0.5f, 0.05f, 10.f), "Chorus Rate");
			q->mn = 0.05f; q->mx = 10.f; q->effKind = 5;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(CHORUS_DEPTH_PARAM, 0.f, 1.f, 0.5f, "Chorus Depth");
			q->effKind = 4;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(CHORUS_MIX_PARAM, 0.f, 1.f, 0.5f, "Chorus Mix");
			q->effKind = 5;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(CHORUS_SEND_PARAM, 0.f, 1.f, 0.f, "Chorus Send");
			q->effKind = 6;
		}

		// Delay
		{
			auto* q = configParam<LogTimeQuantity>(DELAY_TIME_PARAM, 0.f, 1.f, fxLogFrac(0.3f, 0.001f, 2.f), "Delay Time");
			q->mn = 0.001f; q->mx = 2.f; q->effKind = 3;
		}
		{
			auto* q = configParam<LabelQuantity>(DELAY_SYNC_PARAM, 0.f, 5.f, 0.f, "Delay Sync");
			q->labels = FX_SYNC_LABELS; q->count = 6; q->snapEnabled = true;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(DELAY_FEEDBACK_PARAM, 0.f, 0.95f, 0.35f, "Delay Feedback");
			q->effKind = 7;
		}
		configParam<SignedPercentQuantity>(DELAY_PINGPONG_PARAM, 0.f, 1.f, 0.5f, "Delay Ping-Pong");
		{
			auto* q = configParam<SignedPercentQuantity>(DELAY_MIX_PARAM, 0.f, 1.f, 0.3f, "Delay Mix");
			q->effKind = 8;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(DELAY_SEND_PARAM, 0.f, 1.f, 0.f, "Delay Send");
			q->effKind = 9;
		}

		// Reverb
		{
			auto* q = configParam<LogTimeQuantity>(REVERB_DECAY_PARAM, 0.f, 1.f, fxLogFrac(2.5f, 0.2f, 10.f), "Reverb Decay");
			q->mn = 0.2f; q->mx = 10.f; q->effKind = 4;
		}
		configParam(REVERB_PREDELAY_PARAM, 0.f, 1.f, 0.1f, "Reverb Pre-delay", " ms", 0.f, 100.f, 0.f);
		configParam<SignedPercentQuantity>(REVERB_TONE_PARAM, 0.f, 1.f, 0.7f, "Reverb Tone");
		{
			auto* q = configParam<SignedPercentQuantity>(REVERB_MIX_PARAM, 0.f, 1.f, 0.3f, "Reverb Mix");
			q->effKind = 10;
		}
		{
			auto* q = configParam<SignedPercentQuantity>(REVERB_SEND_PARAM, 0.f, 1.f, 0.f, "Reverb Send");
			q->effKind = 11;
		}

		{
			auto* q = configParam<SignedPercentQuantity>(MAIN_LEVEL_PARAM, 0.f, 2.f, 1.f, "Main Level");
			q->effKind = 12;
		}
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});

		configInput(AUDIO_LEFT_INPUT, "Audio Left Input");
		configInput(AUDIO_RIGHT_INPUT, "Audio Right Input");
		configInput(CHORUS_SEND_LEFT_INPUT, "Chorus Send Left Input");
		configInput(CHORUS_SEND_RIGHT_INPUT, "Chorus Send Right Input");
		configInput(DELAY_SEND_LEFT_INPUT, "Delay Send Left Input");
		configInput(DELAY_SEND_RIGHT_INPUT, "Delay Send Right Input");
		configInput(REVERB_SEND_LEFT_INPUT, "Reverb Send Left Input");
		configInput(REVERB_SEND_RIGHT_INPUT, "Reverb Send Right Input");
		configInput(GATE_INPUT, "Gate Input");
		configInput(CLOCK_INPUT, "Clock Input");
		configInput(LADDER_CV_INPUT, "Ladder CV Input");
		configInput(MULTI_CV_INPUT, "Multimode CV Input");
		configInput(DRIVE_CV_INPUT, "Drive CV Input");
		configInput(DELAY_TIME_CV_INPUT, "Delay CV Input");
		configInput(ASSIGN1_CV_INPUT, "Assign CV 1 Input");
		configInput(ASSIGN2_CV_INPUT, "Assign CV 2 Input");
		configInput(ASSIGN3_CV_INPUT, "Assign CV 3 Input");
		configOutput(MAIN_LEFT_OUTPUT, "Main Left Output");
		configOutput(MAIN_RIGHT_OUTPUT, "Main Right Output");

		effLadderFreqFrac = fxLogFrac(800.f, 20.f, 12000.f);
		effMultiFreqFrac = fxLogFrac(8000.f, 20.f, 12000.f);
		effDelayMs = 300.f;
		effReverbDecayFrac = fxLogFrac(2.5f, 0.2f, 10.f);
		effChorusRateFrac = fxLogFrac(0.5f, 0.05f, 10.f);
		effLin[1] = 0.1f; effLin[2] = 0.f; effLin[3] = 0.1f;
		effLin[4] = 0.5f; effLin[5] = 0.5f; effLin[6] = 0.f;
		effLin[7] = 0.35f; effLin[8] = 0.3f; effLin[9] = 0.f;
		effLin[10] = 0.3f; effLin[11] = 0.f; effLin[12] = 1.f;
		effLin[13] = 0.5f; effLin[14] = 0.5f;
		effEnvStage[0] = fxTimeFrac(0.01f); effEnvStage[1] = fxTimeFrac(0.2f);
		effEnvStage[2] = 0.5f; effEnvStage[3] = fxTimeFrac(0.3f);
		effEnvStage[4] = fxTimeFrac(0.01f); effEnvStage[5] = fxTimeFrac(0.2f);
		effEnvStage[6] = 0.5f; effEnvStage[7] = fxTimeFrac(0.3f);
		effLfoRateFrac[0] = fxLogFrac(1.f, 0.01f, 100.f);
		effLfoRateFrac[1] = fxLogFrac(1.f, 0.01f, 100.f);
		ensureBuffers(44100.0); // preallocate so first audio block never allocates
	}

	float paramVal(int id) { return fxSan(params[id].getValue()); }

	static float segInc(float sec, float sr) {
		float t = std::max(sec, 0.001f);
		return 1.f - std::exp(-4.f / (t * std::max(sr, 1.f)));
	}
	static int segSamples(float sec, float sr) {
		return std::max(1, (int) std::round(std::max(sec, 0.001f) * sr));
	}
	float envStep(EnvState& e, bool gate, bool rise, float aS, float dS, float sus, float rS, float sr) {
		if (rise) {
			e.stage = 1;
			e.seg = 0;
		} else if (!gate && e.stage >= 1 && e.stage <= 3) {
			e.stage = 4;
			e.seg = 0;
		}
		float level = e.level;
		switch (e.stage) {
			case 1: {
				float c = segInc(aS, sr);
				level += (1.f - level) * c;
				if (++e.seg >= segSamples(aS, sr) || level >= 0.999f) { level = 1.f; e.stage = 2; e.seg = 0; }
				break;
			}
			case 2: {
				float c = segInc(dS, sr);
				level += (sus - level) * c;
				if (++e.seg >= segSamples(dS, sr) || std::fabs(level - sus) < 0.001f) { level = sus; e.stage = 3; e.seg = 0; }
				break;
			}
			case 3: level = sus; break;
			case 4: {
				float c = segInc(rS, sr);
				level += (0.f - level) * c;
				if (++e.seg >= segSamples(rS, sr) || level <= 0.001f) { level = 0.f; e.stage = 0; e.seg = 0; }
				break;
			}
			default: level = 0.f; break;
		}
		e.level = fxClamp01(fxSan(level));
		return e.level;
	}

	float ladderStep(ChanState& st, float in, float hz, float res01, float sr) {
		double f = 2.0 * std::sin(3.14159265359 * (double) fxClampf(hz, 1.f, sr * 0.45f) / (double) sr);
		f = fxClampf((float) f, 0.f, 1.f);
		double k = (double) fxClamp01(res01) * 4.0;
		double x = (double) fxSan(in) - k * (double) st.lad[3];
		double s0 = std::tanh(x);
		st.lad[0] += (float) (f * (s0 - st.lad[0]));
		double s1 = std::tanh((double) st.lad[1]);
		st.lad[1] += (float) (f * (s1 - st.lad[1]));
		double s2 = std::tanh((double) st.lad[2]);
		st.lad[2] += (float) (f * (s2 - st.lad[2]));
		double s3 = std::tanh((double) st.lad[3]);
		st.lad[3] += (float) (f * (s3 - st.lad[3]));
		return fxSan(st.lad[3]);
	}

	float svfStep(ChanState& st, float in, float hz, float res01, float sr, int mode) {
		double f = 2.0 * std::sin(3.14159265359 * (double) fxClampf(hz, 1.f, sr * 0.45f) / (double) sr);
		f = fxClampf((float) f, 0.f, 1.f);
		double q = fxClampf(1.f - res01 * 0.95f, 0.05, 1.0);
		double t = (double) fxSan(in) - q * (double) st.svfBand;
		st.svfLow += (float) (f * t);
		double high = t - (double) st.svfBand;
		st.svfBand += (float) (f * high);
		double lp = st.svfLow, bp = st.svfBand, hp = high;
		st.hp1 += (float) (f * ((double) fxSan(in) - (double) st.hp1));
		double hp1 = (double) fxSan(in) - (double) st.hp1;
		float out = 0.f;
		switch (mode) {
			case 1: out = (float) (bp * 2.0); break;
			case 2: out = (float) hp1; break;
			case 3: out = (float) hp; break;
			case 4: out = (float) (lp + hp); break;
			case 5: out = (float) (lp + bp * (double) fxClamp01(res01) * 2.0); break;
			default: out = (float) lp; break;
		}
		return fxSan(out);
	}

	static float readFrac(const std::vector<float>& buf, int writeIdx, float delaySamples) {
		int n = (int) buf.size();
		if (n <= 0) return 0.f;
		float pos = (float) writeIdx - delaySamples;
		int i0 = (int) std::floor(pos);
		float frac = pos - (float) i0;
		auto at = [&](int i) {
			i %= n;
			if (i < 0) i += n;
			return buf[i];
		};
		return at(i0) * (1.f - frac) + at(i0 + 1) * frac;
	}

	void ensureBuffers(double sr) {
		if (std::fabs(sr - bufSr) < 0.5 && !chan[0].chorBuf.empty())
			return;
		bufSr = sr;
		int chorN = std::max(16, (int) std::round(sr * 0.05));
		for (int c = 0; c < 2; c++) {
			chan[c].chorBuf.assign(chorN, 0.f);
			chan[c].chorIdx = 0;
			chan[c].revPdBuf.assign(std::max(16, (int) std::round(sr * 0.1)), 0.f);
			chan[c].revPdIdx = 0;
			delayBuf[c].assign(std::max(16, (int) std::round(sr * 4.0)), 0.f);
		}
		delayIdx = 0;
		const int combBase[4] = {1557, 1617, 1491, 1422};
		const int apBase[2] = {556, 441};
		double scale = sr / 44100.0;
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < 4; i++) {
				combBuf[c][i].assign(std::max(16, (int) std::round(combBase[i] * scale)), 0.f);
				combIdx[c][i] = 0;
				combFilt[c][i] = 0.f;
			}
			for (int i = 0; i < 2; i++) {
				apBuf[c][i].assign(std::max(16, (int) std::round(apBase[i] * scale)), 0.f);
				apIdx[c][i] = 0;
			}
		}
	}

	void onReset() override {
		Module::onReset();
		for (int c = 0; c < 2; c++)
			chan[c].reset();
		env1St.reset();
		env2St.reset();
		lfoPhase[0] = lfoPhase[1] = 0.f;
		lfoRandHold[0] = lfoRandHold[1] = 0.f;
		lfoRandSmooth[0] = lfoRandSmooth[1] = 0.f;
		chorPhase = 0.f;
		delayIdx = 0;
		gateTrig.reset();
		clockTrig.reset();
		clockInterval = 22050.0;
		sinceClock = 0.0;
		clockSeeded = false;
		// Zero delay-line contents in place (no realloc in the audio thread);
		// ensureBuffers still reallocates if the sample rate actually changed.
		for (int c = 0; c < 2; c++) {
			std::fill(chan[c].chorBuf.begin(), chan[c].chorBuf.end(), 0.f);
			chan[c].chorIdx = 0;
			std::fill(chan[c].revPdBuf.begin(), chan[c].revPdBuf.end(), 0.f);
			chan[c].revPdIdx = 0;
			std::fill(delayBuf[c].begin(), delayBuf[c].end(), 0.f);
			for (int i = 0; i < 4; i++) {
				std::fill(combBuf[c][i].begin(), combBuf[c][i].end(), 0.f);
				combIdx[c][i] = 0;
				combFilt[c][i] = 0.f;
			}
			for (int i = 0; i < 2; i++) {
				std::fill(apBuf[c][i].begin(), apBuf[c][i].end(), 0.f);
				apIdx[c][i] = 0;
			}
		}
	}

	void process(const ProcessArgs& args) override {
		float sr = args.sampleRate > 0.f ? args.sampleRate : 44100.f;
		ensureBuffers((double) sr);

		auto inV = [&](int id) { return inputs[id].isConnected() ? fxSan(inputs[id].getVoltage(0)) : 0.f; };
		auto cvNorm = [&](int id) { return fxClampf(inV(id), -10.f, 10.f) / 10.f; };

		if (paramVal(BYPASS_PARAM) > 0.5f) {
			// Global dry-through bypass: original unaffected audio passes through to main outputs.
			float inL = fxClampf(inV(AUDIO_LEFT_INPUT), -10.f, 10.f);
			float inR = inputs[AUDIO_RIGHT_INPUT].isConnected() ? fxClampf(inV(AUDIO_RIGHT_INPUT), -10.f, 10.f) : inL;
			outputs[MAIN_LEFT_OUTPUT].setVoltage(inL);
			outputs[MAIN_RIGHT_OUTPUT].setVoltage(inR);
			return;
		}

		// Gate / clock edges
		float gateV = inV(GATE_INPUT);
		bool gateRise = gateTrig.process(gateV);
		bool gateHigh = gateTrig.isHigh();
		sinceClock += 1.0;
		bool clockEdge = clockTrig.process(inV(CLOCK_INPUT));
		if (clockEdge) {
			if (clockSeeded && sinceClock > 1.0)
				clockInterval = 0.7 * clockInterval + 0.3 * sinceClock;
			else if (!clockSeeded)
				clockSeeded = true; // keep default interval until 2nd edge measures it
			sinceClock = 0.0;
		}

		// Assignable CV contributions (16-entry destinations, normalised domain)
		float cvDest[16] = {};
		const int assignDestId[3] = {ASSIGN1_DEST_PARAM, ASSIGN2_DEST_PARAM, ASSIGN3_DEST_PARAM};
		const int assignAmtId[3] = {ASSIGN1_AMOUNT_PARAM, ASSIGN2_AMOUNT_PARAM, ASSIGN3_AMOUNT_PARAM};
		const int assignInId[3] = {ASSIGN1_CV_INPUT, ASSIGN2_CV_INPUT, ASSIGN3_CV_INPUT};
		for (int i = 0; i < 3; i++) {
			int d = fxClampi((int) std::round(paramVal(assignDestId[i])), 0, 15);
			cvDest[d] += paramVal(assignAmtId[i]) * cvNorm(assignInId[i]);
		}

		// Envelopes (Gate-triggered, retrigger from current)
		float eFrac[8];
		eFrac[0] = fxClamp01(paramVal(ENV1_A_PARAM) + cvDest[0]);
		eFrac[1] = fxClamp01(paramVal(ENV1_D_PARAM) + cvDest[1]);
		eFrac[2] = fxClamp01(paramVal(ENV1_S_PARAM) + cvDest[2]);
		eFrac[3] = fxClamp01(paramVal(ENV1_R_PARAM) + cvDest[3]);
		eFrac[4] = fxClamp01(paramVal(ENV2_A_PARAM) + cvDest[4]);
		eFrac[5] = fxClamp01(paramVal(ENV2_D_PARAM) + cvDest[5]);
		eFrac[6] = fxClamp01(paramVal(ENV2_S_PARAM) + cvDest[6]);
		eFrac[7] = fxClamp01(paramVal(ENV2_R_PARAM) + cvDest[7]);
		for (int i = 0; i < 8; i++) effEnvStage[i] = eFrac[i];
		effLin[13] = eFrac[2];
		effLin[14] = eFrac[6];
		float env1Out = envStep(env1St, gateHigh, gateRise,
			fxTimeSec(eFrac[0]), fxTimeSec(eFrac[1]), eFrac[2], fxTimeSec(eFrac[3]), sr);
		float env2Out = envStep(env2St, gateHigh, gateRise,
			fxTimeSec(eFrac[4]), fxTimeSec(eFrac[5]), eFrac[6], fxTimeSec(eFrac[7]), sr);

		// LFOs (free-running)
		float lfoOut[2] = {0.f, 0.f};
		for (int li = 0; li < 2; li++) {
			float rateFrac = fxClamp01(paramVal(li == 0 ? LFO1_RATE_PARAM : LFO2_RATE_PARAM) + cvDest[8 + li]);
			effLfoRateFrac[li] = rateFrac;
			float rateHz = fxFromLogFrac(rateFrac, 0.01f, 100.f);
			int wave = fxClampi((int) std::round(paramVal(li == 0 ? LFO1_WAVE_PARAM : LFO2_WAVE_PARAM)), 0, 7);
			if (wave == 6 || wave == 7) {
				lfoPhase[li] += rateHz / sr;
				if (lfoPhase[li] >= 1.f) {
					lfoPhase[li] -= std::floor(lfoPhase[li]);
					lfoRandHold[li] = std::uniform_real_distribution<float>(-1.f, 1.f)(lfoRng);
				}
				if (wave == 6) {
					lfoOut[li] = lfoRandHold[li];
				} else {
					float tc = segInc(1.f / std::max(rateHz, 0.01f), sr);
					lfoRandSmooth[li] += (lfoRandHold[li] - lfoRandSmooth[li]) * tc;
					lfoOut[li] = lfoRandSmooth[li];
				}
			} else {
				lfoPhase[li] += rateHz / sr;
				lfoPhase[li] -= std::floor(lfoPhase[li]);
				float p = lfoPhase[li];
				switch (wave) {
					case 0: lfoOut[li] = std::sin(6.28318530718f * p); break;
					case 1: lfoOut[li] = p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p; break;
					case 2: lfoOut[li] = 2.f * p - 1.f; break;
					case 3: lfoOut[li] = p < 0.5f ? 1.f : -1.f; break;
					case 4: lfoOut[li] = p < 0.25f ? 1.f : -1.f; break;
					default: lfoOut[li] = 1.f - 2.f * p; break;
				}
			}
		}

		// Modulation destination sums (17-entry)
		float destSum[17] = {};
		destSum[fxClampi((int) std::round(paramVal(ENV1_DEST_PARAM)), 0, 16)] += env1Out * paramVal(ENV1_AMOUNT_PARAM);
		destSum[fxClampi((int) std::round(paramVal(ENV2_DEST_PARAM)), 0, 16)] += env2Out * paramVal(ENV2_AMOUNT_PARAM);
		destSum[fxClampi((int) std::round(paramVal(LFO1_DEST_PARAM)), 0, 16)] += lfoOut[0] * paramVal(LFO1_AMOUNT_PARAM);
		destSum[fxClampi((int) std::round(paramVal(LFO2_DEST_PARAM)), 0, 16)] += lfoOut[1] * paramVal(LFO2_AMOUNT_PARAM);

		// Fixed CV contributions
		float ladCv = paramVal(LADDER_CV_AMOUNT_PARAM) * cvNorm(LADDER_CV_INPUT);
		float multiCv = paramVal(MULTI_CV_AMOUNT_PARAM) * cvNorm(MULTI_CV_INPUT);
		float driveCv = paramVal(DRIVE_CV_AMOUNT_PARAM) * cvNorm(DRIVE_CV_INPUT);
		float delayCvExp = paramVal(DELAY_CV_AMOUNT_PARAM) * cvNorm(DELAY_TIME_CV_INPUT);

		// Effective filter / drive values
		float ladderFrac = fxClamp01(paramVal(LADDER_FREQ_PARAM) + destSum[0] + ladCv);
		effLadderFreqFrac = ladderFrac;
		float ladderHz = fxFromLogFrac(ladderFrac, 20.f, 12000.f);
		float ladderRes = fxClamp01(paramVal(LADDER_RES_PARAM) + destSum[1] + cvDest[14]);
		float multiFrac = fxClamp01(paramVal(MULTI_FREQ_PARAM) + destSum[3] + multiCv);
		effMultiFreqFrac = multiFrac;
		float multiHz = fxFromLogFrac(multiFrac, 20.f, 12000.f);
		float multiRes = fxClamp01(paramVal(MULTI_RES_PARAM) + destSum[4] + cvDest[15]);
		int multiMode = fxClampi((int) std::round(paramVal(MULTI_MODE_PARAM)), 0, 5);
		float driveEff = fxClamp01(paramVal(DRIVE_PARAM) + destSum[2] + driveCv);

		float chorusRateFrac = fxClamp01(paramVal(CHORUS_RATE_PARAM) + destSum[5] + cvDest[10]);
		effChorusRateFrac = chorusRateFrac;
		float chorusRateHz = fxFromLogFrac(chorusRateFrac, 0.05f, 10.f);
		float chorusDepth = fxClamp01(paramVal(CHORUS_DEPTH_PARAM) + destSum[6] + cvDest[11]);
		float chorusMix = fxClamp01(paramVal(CHORUS_MIX_PARAM) + destSum[7]);
		float chorusSendEff = fxClamp01(paramVal(CHORUS_SEND_PARAM) + destSum[14]);

		float delayFeedback = fxClampf(paramVal(DELAY_FEEDBACK_PARAM) + destSum[9] + cvDest[12], 0.f, 0.95f);
		float delayPingPong = fxClamp01(paramVal(DELAY_PINGPONG_PARAM));
		float delayMix = fxClamp01(paramVal(DELAY_MIX_PARAM) + destSum[10]);
		float delaySendEff = fxClamp01(paramVal(DELAY_SEND_PARAM) + destSum[15]);

		float reverbDecayFrac = fxClamp01(paramVal(REVERB_DECAY_PARAM) + destSum[11] + cvDest[13]);
		effReverbDecayFrac = reverbDecayFrac;
		float reverbDecaySec = fxFromLogFrac(reverbDecayFrac, 0.2f, 10.f);
		float reverbTone = fxClamp01(paramVal(REVERB_TONE_PARAM));
		float reverbMix = fxClamp01(paramVal(REVERB_MIX_PARAM) + destSum[12]);
		float reverbSendEff = fxClamp01(paramVal(REVERB_SEND_PARAM) + destSum[16]);
		float predelaySec = fxClamp01(paramVal(REVERB_PREDELAY_PARAM)) * 0.1f;

		float mainLevel = fxClampf(paramVal(MAIN_LEVEL_PARAM) + destSum[13], 0.f, 2.f);
		effLin[1] = ladderRes; effLin[2] = driveEff; effLin[3] = multiRes;
		effLin[4] = chorusDepth; effLin[5] = chorusMix; effLin[6] = chorusSendEff;
		effLin[7] = delayFeedback; effLin[8] = delayMix; effLin[9] = delaySendEff;
		effLin[10] = reverbMix; effLin[11] = reverbSendEff; effLin[12] = mainLevel;

		// Delay time: sync (clock patched + selector != Free) overrides knob law
		int syncSel = fxClampi((int) std::round(paramVal(DELAY_SYNC_PARAM)), 0, 5);
		bool syncActive = syncSel != 0 && inputs[CLOCK_INPUT].isConnected();
		float delayMs = 300.f;
		if (syncActive) {
			double periodSec = clockInterval / (double) sr;
			double ms = periodSec * (double) FX_SYNC_QN[syncSel] * 1000.0 * std::pow(2.0, (double) fxClampf(destSum[8], -2.f, 2.f));
			delayMs = fxClampf((float) ms, 1.f, 4000.f);
		} else {
			float frac = fxClamp01(paramVal(DELAY_TIME_PARAM) + destSum[8]);
			float ms = fxFromLogFrac(frac, 0.001f, 2.f) * 1000.f;
			ms *= std::pow(2.f, delayCvExp);
			delayMs = fxClampf(fxSan(ms), 1.f, 4000.f);
		}
		effDelayMs = delayMs;

		// Chorus LFO phase (opposite L/R below)
		chorPhase += chorusRateHz / sr;
		chorPhase -= std::floor(chorPhase);
		float chorSin = std::sin(6.28318530718f * chorPhase);

		// Audio input (right mirrors left when unpatched)
		float inL = inV(AUDIO_LEFT_INPUT);
		float inR = inputs[AUDIO_RIGHT_INPUT].isConnected() ? inV(AUDIO_RIGHT_INPUT) : inL;

		float dry[2] = {0.f, 0.f};
		for (int c = 0; c < 2; c++) {
			float sig = c == 0 ? inL : inR;
			if (paramVal(LADDER_BYPASS_PARAM) < 0.5f)
				sig = ladderStep(chan[c], sig, ladderHz, ladderRes, sr);
			if (paramVal(DRIVE_BYPASS_PARAM) < 0.5f) {
				float drvIn = fxSan(sig) * (1.f + driveEff * 6.f);
				sig = std::tanh(drvIn) / (1.f + driveEff * 1.5f);
			}
			if (paramVal(MULTI_BYPASS_PARAM) < 0.5f)
				sig = svfStep(chan[c], sig, multiHz, multiRes, sr, multiMode);
			dry[c] = fxSan(sig);
		}

		// External send pairs: left-only -> dual mono both channels;
		// right-only -> right channel only; both -> stereo.
		auto extPair = [&](int lid, int rid, float ext[2]) {
			bool lc = inputs[lid].isConnected();
			bool rc = inputs[rid].isConnected();
			float lv = lc ? fxSan(inputs[lid].getVoltage(0)) : 0.f;
			float rv = rc ? fxSan(inputs[rid].getVoltage(0)) : 0.f;
			if (lc && rc) { ext[0] = lv; ext[1] = rv; }
			else if (lc) { ext[0] = lv; ext[1] = lv; }
			else if (rc) { ext[0] = 0.f; ext[1] = rv; }
			else { ext[0] = 0.f; ext[1] = 0.f; }
		};
		float extCh[2], extDl[2], extRv[2];
		extPair(CHORUS_SEND_LEFT_INPUT, CHORUS_SEND_RIGHT_INPUT, extCh);
		extPair(DELAY_SEND_LEFT_INPUT, DELAY_SEND_RIGHT_INPUT, extDl);
		extPair(REVERB_SEND_LEFT_INPUT, REVERB_SEND_RIGHT_INPUT, extRv);

		float chorBus[2], delBus[2], revBus[2];
		for (int c = 0; c < 2; c++) {
			chorBus[c] = fxSan(dry[c] * chorusSendEff + extCh[c]);
			delBus[c] = fxSan(dry[c] * delaySendEff + extDl[c]);
			revBus[c] = fxSan(dry[c] * reverbSendEff + extRv[c]);
		}

		// Chorus: modulated delay, 12 ms base +/- Depth*2.5 ms, opposite phases
		float chorWet[2] = {0.f, 0.f};
		for (int c = 0; c < 2; c++) {
			float swing = (c == 0 ? chorSin : -chorSin) * chorusDepth * 0.0025f;
			float dSec = std::max(0.001f, 0.012f + swing);
			ChanState& st = chan[c];
			int n = (int) st.chorBuf.size();
			if (n > 0) {
				st.chorBuf[st.chorIdx] = chorBus[c];
				float ds = fxClampf(dSec * sr, 1.f, (float) (n - 1));
				chorWet[c] = fxSan(readFrac(st.chorBuf, st.chorIdx, ds));
				st.chorIdx = (st.chorIdx + 1) % n;
			}
		}

		// Delay: stereo ping-pong with crossfeed by Ping-Pong amount
		float delWet[2] = {0.f, 0.f};
		{
			int n0 = (int) delayBuf[0].size();
			int n1 = (int) delayBuf[1].size();
			if (n0 > 0 && n1 > 0) {
				float ds = fxClampf(delayMs / 1000.f * sr, 1.f, (float) (std::min(n0, n1) - 1));
				float tapL = fxSan(readFrac(delayBuf[0], delayIdx, ds));
				float tapR = fxSan(readFrac(delayBuf[1], delayIdx, ds));
				float pp = delayPingPong, fb = delayFeedback;
				float newL = fxClampf(fxSan(delBus[0] + fb * ((1.f - pp) * tapL + pp * tapR)), -50.f, 50.f);
				float newR = fxClampf(fxSan(delBus[1] + fb * ((1.f - pp) * tapR + pp * tapL)), -50.f, 50.f);
				delayBuf[0][delayIdx] = newL;
				delayBuf[1][delayIdx] = newR;
				delWet[0] = tapL;
				delWet[1] = tapR;
				delayIdx = (delayIdx + 1) % std::min(n0, n1);
			}
		}

		// Reverb: pre-delay -> 4 combs (damping by Tone) -> 2 allpasses per channel
		float revWet[2] = {0.f, 0.f};
		{
			float alpha = 0.15f + 0.85f * reverbTone;
			for (int c = 0; c < 2; c++) {
				ChanState& st = chan[c];
				float pdIn = revBus[c];
				float pdOut = pdIn;
				int pn = (int) st.revPdBuf.size();
				if (pn > 0) {
					st.revPdBuf[st.revPdIdx] = pdIn;
					float ds = fxClampf(predelaySec * sr, 0.f, (float) (pn - 1));
					pdOut = fxSan(readFrac(st.revPdBuf, st.revPdIdx, ds));
					st.revPdIdx = (st.revPdIdx + 1) % pn;
				}
				float sum = 0.f;
				for (int i = 0; i < 4; i++) {
					auto& buf = combBuf[c][i];
					int bn = (int) buf.size();
					if (bn <= 0) continue;
					float y = buf[combIdx[c][i]];
					combFilt[c][i] += alpha * (y - combFilt[c][i]);
					float combDelaySec = (float) bn / sr;
					float g = std::exp(-6.907755f * combDelaySec / std::max(reverbDecaySec, 0.05f));
					g = fxClampf(g, 0.f, 0.98f);
					buf[combIdx[c][i]] = fxClampf(fxSan(pdOut + g * combFilt[c][i]), -20.f, 20.f);
					combIdx[c][i] = (combIdx[c][i] + 1) % bn;
					sum += y;
				}
				float sig = fxClampf(fxSan(sum * 0.25f), -10.f, 10.f);
				for (int ap = 0; ap < 2; ap++) {
					auto& buf = apBuf[c][ap];
					int bn = (int) buf.size();
					if (bn <= 0) continue;
					float y = buf[apIdx[c][ap]];
					buf[apIdx[c][ap]] = fxClampf(fxSan(sig + y * 0.5f), -20.f, 20.f);
					apIdx[c][ap] = (apIdx[c][ap] + 1) % bn;
					sig = fxSan(-sig + y);
				}
				revWet[c] = fxClampf(fxSan(sig), -10.f, 10.f);
			}
		}

		float outL = fxSan(dry[0] + chorWet[0] * chorusMix + delWet[0] * delayMix + revWet[0] * reverbMix) * mainLevel;
		float outR = fxSan(dry[1] + chorWet[1] * chorusMix + delWet[1] * delayMix + revWet[1] * reverbMix) * mainLevel;
		outputs[MAIN_LEFT_OUTPUT].setVoltage(fxClampf(outL, -10.f, 10.f));
		outputs[MAIN_RIGHT_OUTPUT].setVoltage(fxClampf(outR, -10.f, 10.f));
	}
};

// Quantities needing the complete module type.
float LogFreqQuantity::fracVal() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	if (m && effKind == 1) return m->effLadderFreqFrac;
	if (m && effKind == 2) return m->effMultiFreqFrac;
	return fxClamp01(fxSan(getValue()));
}
std::string LogFreqQuantity::getDisplayValueString() {
	float hz = fxFromLogFrac(fracVal(), mn, mx);
	return hz < 1000.f ? string::f("%.0f Hz", (double) hz) : string::f("%.2f kHz", (double) (hz / 1000.f));
}
float LogFreqQuantity::getDisplayValue() { return fxFromLogFrac(fracVal(), mn, mx); }
void LogFreqQuantity::setDisplayValue(float v) { setValue(fxLogFrac(v, mn, mx)); }

float LogTimeQuantity::fracVal() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	if (m && effKind == 4) return m->effReverbDecayFrac;
	if (m && effKind >= 10 && effKind <= 15) {
		static const int stageIdx[6] = {0, 1, 3, 4, 5, 7};
		return m->effEnvStage[stageIdx[effKind - 10]];
	}
	return fxClamp01(fxSan(getValue()));
}
std::string LogTimeQuantity::getDisplayValueString() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	float sec;
	if (m && effKind == 3) {
		sec = m->effDelayMs / 1000.f;
	} else {
		sec = fxFromLogFrac(fracVal(), mn, mx);
	}
	return sec < 1.f ? string::f("%.0f ms", (double) std::round(sec * 1000.f)) : string::f("%.2f s", (double) sec);
}
float LogTimeQuantity::getDisplayValue() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	if (m && effKind == 3) return m->effDelayMs / 1000.f;
	return fxFromLogFrac(fracVal(), mn, mx);
}
void LogTimeQuantity::setDisplayValue(float v) { setValue(fxLogFrac(v, mn, mx)); }

float LogRateQuantity::fracVal() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	if (m && effKind == 5) return m->effChorusRateFrac;
	if (m && effKind == 6) return m->effLfoRateFrac[0];
	if (m && effKind == 7) return m->effLfoRateFrac[1];
	return fxClamp01(fxSan(getValue()));
}

float SignedPercentQuantity::effVal() {
	auto* m = dynamic_cast<AmazerQuadFX*>(module);
	if (m && effKind >= 1 && effKind <= 14) return fxSan(m->effLin[effKind]);
	return fxSan(getValue());
}
std::string SignedPercentQuantity::getDisplayValueString() {
	return string::f("%.0f%%", (double) std::round(effVal() * 100.f));
}
float SignedPercentQuantity::getDisplayValue() { return effVal() * 100.f; }
std::string LogRateQuantity::getDisplayValueString() {
	return string::f("%.2f Hz", (double) fxFromLogFrac(fracVal(), mn, mx));
}
float LogRateQuantity::getDisplayValue() { return fxFromLogFrac(fracVal(), mn, mx); }
void LogRateQuantity::setDisplayValue(float v) { setValue(fxLogFrac(v, mn, mx)); }

static void withHistoryFX(AmazerQuadFX* m, std::function<void()> fn) {
	json_t* oldJ = m->toJson();
	fn();
	history::ModuleChange* h = new history::ModuleChange;
	h->moduleId = m->id;
	h->oldModuleJ = oldJ;
	h->newModuleJ = m->toJson();
	APP->history->push(h);
}

struct AmazerQuadFXWidget : ModuleWidget {
	AmazerQuadFXWidget(AmazerQuadFX* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/AmazerQuadFX.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));

		// Filters & Drive row y=55
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 55.f), module, AmazerQuadFX::LADDER_FREQ_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(97.f, 55.f), module, AmazerQuadFX::LADDER_RES_PARAM));
		addParam(createParamCentered<CKSS>(Vec(149.f, 55.f), module, AmazerQuadFX::LADDER_BYPASS_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 55.f), module, AmazerQuadFX::DRIVE_PARAM));
		addParam(createParamCentered<CKSS>(Vec(253.f, 55.f), module, AmazerQuadFX::DRIVE_BYPASS_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(305.f, 55.f), module, AmazerQuadFX::MULTI_FREQ_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(357.f, 55.f), module, AmazerQuadFX::MULTI_RES_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(409.f, 55.f), module, AmazerQuadFX::MULTI_MODE_PARAM));
		addParam(createParamCentered<CKSS>(Vec(461.f, 55.f), module, AmazerQuadFX::MULTI_BYPASS_PARAM));
		addOutput(createOutputCentered<PJ301MPort>(Vec(680.f, 55.f), module, AmazerQuadFX::MAIN_LEFT_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(680.f, 93.f), module, AmazerQuadFX::MAIN_RIGHT_OUTPUT));

		// Modulation row 1 (envelopes) y=110
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 110.f), module, AmazerQuadFX::ENV1_A_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(97.f, 110.f), module, AmazerQuadFX::ENV1_D_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(149.f, 110.f), module, AmazerQuadFX::ENV1_S_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 110.f), module, AmazerQuadFX::ENV1_R_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(253.f, 110.f), module, AmazerQuadFX::ENV1_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(305.f, 110.f), module, AmazerQuadFX::ENV1_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(357.f, 110.f), module, AmazerQuadFX::ENV2_A_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(409.f, 110.f), module, AmazerQuadFX::ENV2_D_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(461.f, 110.f), module, AmazerQuadFX::ENV2_S_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(513.f, 110.f), module, AmazerQuadFX::ENV2_R_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(565.f, 110.f), module, AmazerQuadFX::ENV2_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(617.f, 110.f), module, AmazerQuadFX::ENV2_AMOUNT_PARAM));

		// Modulation row 2 (LFOs + assign) y=155
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 155.f), module, AmazerQuadFX::LFO1_RATE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(97.f, 155.f), module, AmazerQuadFX::LFO1_WAVE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(149.f, 155.f), module, AmazerQuadFX::LFO1_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 155.f), module, AmazerQuadFX::LFO1_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(253.f, 155.f), module, AmazerQuadFX::LFO2_RATE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(305.f, 155.f), module, AmazerQuadFX::LFO2_WAVE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(357.f, 155.f), module, AmazerQuadFX::LFO2_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(409.f, 155.f), module, AmazerQuadFX::LFO2_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(461.f, 155.f), module, AmazerQuadFX::ASSIGN1_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(513.f, 155.f), module, AmazerQuadFX::ASSIGN1_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(565.f, 155.f), module, AmazerQuadFX::ASSIGN2_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(617.f, 155.f), module, AmazerQuadFX::ASSIGN2_AMOUNT_PARAM));

		// Modulation row 3 y=195
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(45.f, 195.f), module, AmazerQuadFX::ASSIGN3_DEST_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(97.f, 195.f), module, AmazerQuadFX::ASSIGN3_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(149.f, 195.f), module, AmazerQuadFX::LADDER_CV_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 195.f), module, AmazerQuadFX::MULTI_CV_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(253.f, 195.f), module, AmazerQuadFX::DRIVE_CV_AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(305.f, 195.f), module, AmazerQuadFX::DELAY_CV_AMOUNT_PARAM));

		// Chorus row y=240
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 240.f), module, AmazerQuadFX::CHORUS_RATE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(97.f, 240.f), module, AmazerQuadFX::CHORUS_DEPTH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(149.f, 240.f), module, AmazerQuadFX::CHORUS_MIX_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 240.f), module, AmazerQuadFX::CHORUS_SEND_PARAM));

		// Delay row y=280
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 280.f), module, AmazerQuadFX::DELAY_TIME_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(97.f, 280.f), module, AmazerQuadFX::DELAY_SYNC_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(149.f, 280.f), module, AmazerQuadFX::DELAY_FEEDBACK_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 280.f), module, AmazerQuadFX::DELAY_PINGPONG_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(253.f, 280.f), module, AmazerQuadFX::DELAY_MIX_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(305.f, 280.f), module, AmazerQuadFX::DELAY_SEND_PARAM));

		// Reverb row y=318 + Main Level
		addParam(createParamCentered<RoundBlackKnob>(Vec(45.f, 318.f), module, AmazerQuadFX::REVERB_DECAY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(97.f, 318.f), module, AmazerQuadFX::REVERB_PREDELAY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(149.f, 318.f), module, AmazerQuadFX::REVERB_TONE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(201.f, 318.f), module, AmazerQuadFX::REVERB_MIX_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(253.f, 318.f), module, AmazerQuadFX::REVERB_SEND_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(305.f, 318.f), module, AmazerQuadFX::MAIN_LEVEL_PARAM));
		addParam(createParamCentered<CKSS>(Vec(357.f, 318.f), module, AmazerQuadFX::BYPASS_PARAM));

		// Jack row y=350
		addInput(createInputCentered<PJ301MPort>(Vec(35.f, 350.f), module, AmazerQuadFX::AUDIO_LEFT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(72.f, 350.f), module, AmazerQuadFX::AUDIO_RIGHT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(109.f, 350.f), module, AmazerQuadFX::CHORUS_SEND_LEFT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(146.f, 350.f), module, AmazerQuadFX::CHORUS_SEND_RIGHT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(183.f, 350.f), module, AmazerQuadFX::DELAY_SEND_LEFT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(220.f, 350.f), module, AmazerQuadFX::DELAY_SEND_RIGHT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(257.f, 350.f), module, AmazerQuadFX::REVERB_SEND_LEFT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(294.f, 350.f), module, AmazerQuadFX::REVERB_SEND_RIGHT_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(331.f, 350.f), module, AmazerQuadFX::GATE_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(368.f, 350.f), module, AmazerQuadFX::CLOCK_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(405.f, 350.f), module, AmazerQuadFX::LADDER_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(442.f, 350.f), module, AmazerQuadFX::MULTI_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(479.f, 350.f), module, AmazerQuadFX::DRIVE_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(516.f, 350.f), module, AmazerQuadFX::DELAY_TIME_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(553.f, 350.f), module, AmazerQuadFX::ASSIGN1_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(590.f, 350.f), module, AmazerQuadFX::ASSIGN2_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(627.f, 350.f), module, AmazerQuadFX::ASSIGN3_CV_INPUT));
	}

	void appendContextMenu(Menu* menu) override {
		auto* m = dynamic_cast<AmazerQuadFX*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Reset modulation destinations to defaults", "", [=]() {
			withHistoryFX(m, [=]() { m->resetModulationDefaults(); });
		}));
		menu->addChild(createMenuItem("Randomize modulation", "", [=]() {
			withHistoryFX(m, [=]() { m->randomizeModulation(); });
		}));
	}
};

Model* modelAmazerQuadFX = createModel<AmazerQuadFX, AmazerQuadFXWidget>("AmazerQuadFX");
