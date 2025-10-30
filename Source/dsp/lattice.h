#pragma once

#define _USE_MATH_DEFINES
#include <math.h>

class DelayLine
{
public:
	constexpr static int MaxDelayLen = 65536;
private:
	float dat[MaxDelayLen] = { 0 };
	float out = 0;
	int time1 = 0, time2 = 0, updateTime = 0;
	float gradient = 0;
	float dt = 1.0 / 50.0;
	int pos = 0;
public:
	DelayLine()
	{
	}
	void SetGradientRate(float rate)
	{
		dt = rate;
	}
	inline void SetDelayTime(float t)
	{
		updateTime = t;
	}
	inline float Get()
	{
		return out;
	}
	inline void Set(float val)
	{
		dat[pos] = val;

		int index1 = (MaxDelayLen + pos - time1) % MaxDelayLen;
		int index2 = (MaxDelayLen + pos - time2) % MaxDelayLen;
		out = dat[index1] + (dat[index2] - dat[index1]) * gradient;
		gradient += dt;
		if (gradient >= 1.0)
		{
			gradient -= 1.0;
			time1 = time2;
			time2 = updateTime;
		}

		pos = (pos + 1) % MaxDelayLen;
	}
};


template <typename Inner>
class LatticeDelay :public DelayLine
{
private:
	Inner& inner;
	float& diff;
	float& decay;
public:
	LatticeDelay(Inner& inner, float& diff, float& decay) :inner(inner), diff(diff), decay(decay)
	{
	}
	inline float ProcessSample(float x)
	{
		float a = inner.ProcessSample(Get()) * decay;
		float b = x - a * diff;
		Set(b);
		return a + b * diff;
	}
};

class Kernel
{
public:inline float ProcessSample(float x) { return x; }
};

class LMReverbV2
{
private:
	constexpr static int NumStages = 8;

	inline float RandNormal1() { return (float)(rand() % 10000) / 10000.0; }
	inline float Limit(float x, float minv, float maxv)
	{
		if (x < minv) return minv;
		if (x > maxv) return maxv;
		return x;
	}


	Kernel kernel;
	LatticeDelay<decltype(kernel) > stage7l{ kernel, diffusions[7], decay };
	LatticeDelay<decltype(stage7l)> stage6l{ stage7l, diffusions[6], decay };
	LatticeDelay<decltype(stage6l)> stage5l{ stage6l, diffusions[5], decay };
	LatticeDelay<decltype(kernel)> stage4l{ kernel, diffusions[4], decay };
	LatticeDelay<decltype(stage4l)> stage3l{ stage4l, diffusions[3], decay };
	LatticeDelay<decltype(stage3l)> stage2l{ stage3l, diffusions[2], decay };
	LatticeDelay<decltype(stage2l)> stage1l{ stage2l, diffusions[1], decay };
	LatticeDelay<decltype(stage1l)> stage0l{ stage1l, diffusions[0], decay };

	LatticeDelay<decltype(kernel) > stage7r{ kernel, diffusions[7], decay };
	LatticeDelay<decltype(stage7r)> stage6r{ stage7r, diffusions[6], decay };
	LatticeDelay<decltype(stage6r)> stage5r{ stage6r, diffusions[5], decay };
	LatticeDelay<decltype(kernel)> stage4r{ kernel, diffusions[4], decay };
	LatticeDelay<decltype(stage4r)> stage3r{ stage4r, diffusions[3], decay };
	LatticeDelay<decltype(stage3r)> stage2r{ stage3r, diffusions[2], decay };
	LatticeDelay<decltype(stage2r)> stage1r{ stage2r, diffusions[1], decay };
	LatticeDelay<decltype(stage1r)> stage0r{ stage1r, diffusions[0], decay };

	std::vector<DelayLine*> stagesl = { &stage0l, &stage1l, &stage2l, &stage3l, &stage4l, &stage5l, &stage6l, &stage7l };
	std::vector<DelayLine*> stagesr = { &stage0r, &stage1r, &stage2r, &stage3r, &stage4r, &stage5r, &stage6r, &stage7r };

	float fbl = 0, fbr = 0;

	float modRate = 0, modDeep = 0;
	float modPhase = 0;
	void SetDelayTimes()
	{
		for (int i = 0; i < NumStages; ++i)
		{
			stagesl[i]->SetDelayTime(timesl[i] * roomSize + randTimesl[i]);
			stagesr[i]->SetDelayTime(timesr[i] * roomSize + randTimesr[i]);
		}
	}

	float GetTotalOutL() { return stage0l.Get() + stage1l.Get() + stage2l.Get() + stage3l.Get() + stage4l.Get() + stage5l.Get() + stage6l.Get() + stage7l.Get(); }
	float GetTotalOutR() { return stage0r.Get() + stage1r.Get() + stage2r.Get() + stage3r.Get() + stage4r.Get() + stage5r.Get() + stage6r.Get() + stage7r.Get(); }
	DelayLine minidelayl, minidelayr;

	float sampleRate = 48000;

	float roomSize = sampleRate / 2.0;
	float timesl[NumStages] = { 0 };
	float timesr[NumStages] = { 0 };
	float randTimesl[NumStages] = { 0 };
	float randTimesr[NumStages] = { 0 };

	float decay = 0.5f;
	float diffEarly = 0.5f, diffLate = 0.5f;
	float diffusions[NumStages] = { 0 };

public:
	LMReverbV2()
	{
		SetRoomSize(sampleRate / 2.0);
		minidelayl.SetDelayTime(476 * 6);
		minidelayr.SetDelayTime(523 * 6);

		float len = sampleRate / 8;
		srand(11111);
		for (int i = 0; i < NumStages / 4; ++i)//early reflections
		{
			timesl[i] = Limit((float)(i + 1) / NumStages / 1.0 * len, 10, DelayLine::MaxDelayLen);
			timesr[i] = Limit(timesl[i] + (1.0 + RandNormal1()) * 40, 10, DelayLine::MaxDelayLen);
		}
		for (int i = NumStages / 4; i < NumStages; ++i)//late reflections
		{
			timesl[i] = Limit((float)(i + 1) / NumStages * len, 10, DelayLine::MaxDelayLen);
			timesr[i] = Limit(timesl[i] + (1.0 + RandNormal1()) * 40, 10, DelayLine::MaxDelayLen);
		}
	}
	void SetSampleRate(float sr)
	{
		sampleRate = sr;
	}
	void SetRoomSize(float size)
	{
		roomSize = size;
	}
	void SetDecayTime(float time)
	{
		float x = (expf(-5.0f * time) - expf(-5.0)) / (1.0f - expf(-5.0));
		decay = 1.0 - x;
	}
	void SetDiffusion(float early, float late)
	{
		diffEarly = early;
		diffLate = late;
		for (int i = 0; i < NumStages / 4; ++i)
		{
			diffusions[i] = diffEarly;
		}
		for (int i = NumStages / 4; i < NumStages; ++i)
		{
			diffusions[i] = diffLate;
		}
	}
	void SetModRateDeep(float rate, float deep)
	{
		modRate = rate / sampleRate;
		modDeep = deep * 10.0;
	}
	void ProcessBlock(const float* inl, const float* inr, float* outl, float* outr, int numSamples)
	{
		SetDelayTimes();

		for (int i = 0; i < numSamples; ++i)
		{
			float vl = inl[i];
			float vr = inr[i];
			//minidelayl.Set(fbr);
			//minidelayr.Set(fbl);
			float fblv = fbl;
			float fbrv = fbr;
			float il = vl + fbrv * decay * 0.75;
			float ir = vr + fblv * decay * 0.75;
			fbl = stage0l.ProcessSample(il);
			fbr = stage0r.ProcessSample(ir);
			float v2l = fblv;
			float v2r = fbrv;

			float atvl = GetTotalOutL() / NumStages;
			float atvr = GetTotalOutR() / NumStages;

			outl[i] = v2l;
			outr[i] = v2r;
		}
	}

};